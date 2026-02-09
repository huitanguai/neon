// Copyright 2021-2022 yeqing. All Rights Reserved.

#include "RootMotion/VMM_GameplayAbility_HeroLocomotion.h"
#include "RootMotion/VMM_CharacterMovementComponent.h"
#include "RootMotion/VMM_Library.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "RootMotion/VMM_PoseSearchLibrary.h"
#include "RootMotion/VMM_CurveLibrary.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "RootMotion/VMM_Character.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "AbilitySystemComponent.h"
#include "LyraGameplayTags.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RootMotionModifier.h"
#include "MotionWarpingComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Animation/NeonAnimInstance.h"
#include "Character/LyraCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Components/SkeletalMeshComponent.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"

UE_DISABLE_OPTIMIZATION



/**
 * Handles response logic for movement direction changes, including stop, turn-in-place, circle movement,
 * start, and loop movement, based on current locomotion status and input conditions.
 * 基于当前运动状态与输入条件，处理移动方向响应逻辑，包括停步、原地转身、移动循环、起步及移动循环
 * @param InMovementComp Neon character movement component (provides input, velocity, and locomotion state). Neon角色运动组件（提供输入、速度及运动状态数据）
 */
void UVMM_GameplayAbility_HeroLocomotion::ResponseMovementDirection(UNeonCharacterMovementComponentBase* InMovementComp)
{
	// Debug assertion: Ensure movement component is valid
	// 调试断言：确保运动组件有效
	check(InMovementComp);

	// --------------------------
	// 1. Component & Condition Validation
	// --------------------------

	// 验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(InMovementComp->GetCharacterOwner());
	if (AvatarCharacter == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Validate movement component
	// 验证运动组件
	if (!InMovementComp) 
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("错误：传入的运动组件为空"));
		return;
	}
	
	// 仅本地控制器执行
	if (!AvatarCharacter->IsLocallyControlled())
	{
		return;
	}

	// Validate AbilitySystemComponent
	// 验证技能系统组件
	ULyraAbilitySystemComponent* AbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (AbilityComponent == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：技能系统组件无效"));
		return;
	}

	// Validate animation instance (required for montage playback and state checks)
	// 验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return;
	}

	// Only handle ground movement (skip air etc.)
	// 仅处理地面移动（跳过空中 等状态）
	if (!InMovementComp->IsMovingOnGround())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：角色不在地面，不处理方向响应"));
		return;
	}

	// Validate locomotion DA data (core config for direction response rules)
	// 验证运动DA数据（方向响应规则的核心配置）
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("Invalid locomotion data！"));
		return;
	}

	// --------------------------
	// 2. Get Core Locomotion Data
	// --------------------------
	
	// Get current movement data
	const FGameplayTag CurrentGait = InMovementComp->CharacterBase->GetCurrentGaitGameplayTag();				// 当前步态（走/跑）
	const EAngleDirection MoveFootDirection = GetDesiredInputDirection();										// 脚部期望方向（左/右/前）
	const ECardinalDirection MoveDirection = InMovementComp->GetAdjustMovementCardinalDirection();				// 调整后移动方向（前/后/左/右）
	const EInputDirection InputDirection = InMovementComp->InputDirection;										// 原始输入方向
	const ECardinalDirection& LastMoveDirection = InMovementComp->GetAdjustLastMovementCardinalDirection();		// 上一次移动方向（用于停步）
	const float CurrentSpeed2D = InMovementComp->Velocity.Size2D();												// 当前2D移动速度（用于原地转身判断）

	// --------------------------
	// 3. Handle Invalid Direction (theMoveDirection == MAX)
	// --------------------------

	// Invalid direction → likely stop input; handle stop logic
	// 方向无效（MAX）→ 可能是停步输入（停止当前移动动画进入待机表现）, 或者是进入原地转身
	if (MoveDirection == ECardinalDirection::MAX)
	{
		if (ACharacter* MyCharacter = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
		{
			if (AController* OwnerController = MyCharacter->GetController())
			{
				// 3.1 Stop if movement input is ignored (e.g., controlled by AI/animation)
				// 若移动输入被忽略（如AI/动画控制），直接尝试触发停步
				if (OwnerController->IsMoveInputIgnored())
				{

					NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入停步, 原因: 基础方向为MAX, 移动输入被忽略, 当前角色信息: [运动状态] %s, [旋转模式] %s,  [姿态] %s, [步态] %s, [角度方向] %s,  [输入方向] %s "),
						*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
					   *InMovementComp->CharacterBase->CurrentRotationModeGameplayTag.GetTagLeafName().ToString(),
					   *InMovementComp->CharacterBase->CurrentStanceGameplayTag.GetTagLeafName().ToString(),
					   *InMovementComp->CharacterBase->GetCurrentGaitGameplayTag().ToString(),
					   *UEnum::GetDisplayValueAsText(InMovementComp->MovementDirection).ToString(),
					   *UEnum::GetDisplayValueAsText(InMovementComp->InputDirection).ToString()
					   );


					// If response failed, we should stop locomotion montage group
					// 尝试触发停步，失败则强制停止当前状态对应的蒙太奇并设为待机
					if (!ResponseMovementStop(CurrentGait, LastMoveDirection))
					{
						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入停步失败, 停止当前状态 %s 对应的蒙太奇, 并设置运动状态为IDLEBREAKS"),
							*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString());

						// Stop the active locomotion montage
						// 停止当前激活的蒙太奇
						StopSkillMontage(GetLocomotionMontageNetworkID(GetLocomotionStatus()));
						
						// Reset locomotion status
						// 重置运动状态为待机
						SetLocomotionStatus(ELocomotionStatus::IDLEBREAKS);
					}
					return;
				}
			}
		}

		// @Todo
		bIsCircle = false;
		RecordInputs.Reset(3);
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("UVMM_GameplayAbility_Locomotion::ResponseMovementDirection, StopInput: %d"), GFrameCounter);

		// 3.2 Try turn-in-place if stop/short start/low speed (DA allows stop turn)
		// 若为停步/短起步/低速，且DA允许，尝试原地转身
		
		const double DeltaInputTime = UKismetSystemLibrary::GetGameTimeInSeconds(this) - LastResponseMovementInputTime;	// 获取两次移动输入之间的时间差
		const bool bIsShortStarting = DeltaInputTime <= LocomotionData->ResponseTurnInPlaceIntervalTimeFromStop;							// 检查是否为短起步（输入间隔短）
		const bool bIsStopping = LocomotionStatus == ELocomotionStatus::STOP || LocomotionStatus == ELocomotionStatus::MAX;					// 检查是否为停步状态
		const bool bLowSpeed = CurrentSpeed2D <= LocomotionData->ResponseTurnInPlaceSpeedFromStop;											// 检查是否为原地转身允许的低速状态
		
		// If the locomotion status is idle/short start/stop, we should try play turn in place animation
		// 判断是否满足原地转身的条件
		if (/*bIsShortStarting || */bIsStopping || bLowSpeed)
		{
			if (LocomotionData->bResponseStopTurnInPlace && ResponseTurnInPlace(CurrentGait, MoveFootDirection))
			{
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：满足原地转身条件，当前速度(%f) 小于DA中填写的ResponseTurnInPlaceSpeedFromStop(%f); 当前DA的bResponseStopTurnInPlacewe为true，允许停步时响应原地转身"),CurrentSpeed2D,
				   LocomotionData->ResponseTurnInPlaceSpeedFromStop
				   );

				return;
			}
		}

		// 3.3 Skip if already in turn-in-place (avoid re-trigger)
		// 若已在原地转身状态，跳过后续逻辑
		if (GetLocomotionStatus() == ELocomotionStatus::TURNINPLACE)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：当前已为原地转身状态，方向无效不处理"));
			return;
		}

		// 3.4 Skip if already stopping (avoid duplicate stop)
		// 若已在停步状态，跳过后续逻辑
		if (GetLocomotionStatus() == ELocomotionStatus::STOP)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：当前已为停步状态，方向无效不处理"));	
			return;
		}

		// 3.5 Handle delayed stop
		// 处理延迟停步，满足DA中的延迟停步选项
		if (LocomotionData->bResponseDelayStop)
		{
			if (GetLocomotionStatus() == ELocomotionStatus::START || GetLocomotionStatus() > ELocomotionStatus::PIVOT)
			{
				// wait for rotation curve to reach threshold
				// 等待旋转曲线 "YawRotationAlpha" 达到阈值，避免动画中断
				const float RotationCurveValue = GetRotationAlphaCuvre(GetLocomotionMontage());
				if (RotationCurveValue < LocomotionData->ResponseStopIntervalCurveAlpha)
				{
					// Check World is Valid
					if (UWorld* World = GetWorld())
					{
						// 启动0.01秒循环定时器，直到曲线达标
						TWeakObjectPtr<UVMM_GameplayAbility_HeroLocomotion> WeakThis = this;
						GetWorld()->GetTimerManager().SetTimer(AutoStopTimerHandle, [WeakThis]
						{
							if (WeakThis.IsValid())
							{
								WeakThis->OnAutoStopTimerEvent();
							}
						}, 0.01f, true);

						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("启动延迟停步定时器：旋转曲线值(%.2f) < 阈值(%.2f)"),RotationCurveValue, LocomotionData->ResponseStopIntervalCurveAlpha);

						return;
					}
				}
			}
		}

		// 3.6 Skip stop if blocked by gameplay tags
		// 若被游戏性标签阻塞（阻塞停步标签），跳过停步
		if (AbilityComponent->HasAnyMatchingGameplayTags(Anim_BlockedStopTags))
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出停步原因：存在Anim_BlockedStopTags，方向无效不触发停步 "));
			return;
		}

		// 3.7 Execute stop (final step for invalid direction)
		// 执行停步（方向无效的最终处理）
		

		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入停步, 原因: 基础方向无效（MAX）, 没有被阻塞停步; 当前角色信息: [运动状态] %s, [旋转模式] %s,  [姿态] %s, [步态] %s, [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
		   *InMovementComp->CharacterBase->CurrentRotationModeGameplayTag.GetTagLeafName().ToString(),
		   *InMovementComp->CharacterBase->CurrentStanceGameplayTag.GetTagLeafName().ToString(),
		   *InMovementComp->CharacterBase->GetCurrentGaitGameplayTag().ToString(),
		   *UEnum::GetDisplayValueAsText(InMovementComp->MovementDirection).ToString(),
		   *UEnum::GetDisplayValueAsText(InMovementComp->InputDirection).ToString()
		   );

		
		// If response failed, we should stop locomotion montage group
		// 尝试触发停步，失败则强制停止当前状态对应的蒙太奇并设为待机
		if (!ResponseMovementStop(CurrentGait, LastMoveDirection))
		{
			// Stop the active locomotion montage
			// 停止当前激活的蒙太奇
			StopSkillMontage(GetLocomotionMontageNetworkID(GetLocomotionStatus()));

			// Reset locomotion status
			// 重置运动状态为待机
			SetLocomotionStatus(ELocomotionStatus::IDLEBREAKS);
		}
	}

	// --------------------------
	// 4. Handle Valid Input (HasValidPlayerInput)
	// --------------------------

	// Valid direction + input → handle start/loop/pivot based on locomotion status
	// 有效方向+输入 → 按运动状态处理起步/循环/折返
	if (InMovementComp->HasValidPlayerInput())
	{			
		// 4.1 Basic Validation & Cleanup
		// 基础响应条件检查与清理，主要判断是否包含阻塞标签，例如Stop、Input
		if (CanResponseMovement() == false)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：CanResponseMovement返回false, 包含阻塞标签Stop或者Input, 不处理有效输入 "));
			return;
		}

		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("Direction: %s"), *StaticEnum<EInputDirection>()->GetNameStringByValue((int64)InputDirection));

		// 清理放松状态（确保运动逻辑正常）
		ClearRelaxed();

		// Stop transition montage (avoid conflict with current locomotion)
		// 停止过渡蒙太奇（避免与当前运动冲突）
		if (UVMM_MontageLibrary::GetMontageIsPlaying(AnimInstance, TransitionMontage))
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("停止过渡蒙太奇, 避免与当前运动冲突 "));
			UVMM_MontageLibrary::MontageStop(AnimInstance, TransitionMontage);
		}

		// Record current input time (for short start check)
		// 记录当前输入时间（用于短起步判断）
		LastResponseMovementInputTime = UKismetSystemLibrary::GetGameTimeInSeconds(this);

		// 阻塞标志：是否已尝试触发小角度折返
		bool bHasTriedSmallAnglePivot = false;
		
		// 4.2 检查移动弧形（连续方向变化，如绕圈）和小角度折返检测
		if (true)
		{
			// Current input angle (Yaw)
			// 当前输入角度（Yaw）
			/*const float InputAngle = InMovementComp->MovementRotation.Yaw;*/

			// 计算当前输入角度
			const FRotator DesiredRotation = GetDesiredInputRotation();
			const FRotator CurrentActorRot = AvatarCharacter->GetActorRotation();
			const FRotator DeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(DesiredRotation, CurrentActorRot);
			const float CurrentInputAngle = InMovementComp->MovementRotation.Yaw;
			const float CurrentInputTime = UKismetSystemLibrary::GetGameTimeInSeconds(this);
			const float AbsAngleDiff = FMath::Abs(DeltaRot.Yaw);

			// Input record queue: store last 3 input angles + times (avoid long queue)
			// 输入记录队列：存储最近3次输入角度与时间（避免队列过长）
			float InputTimeInterval = 0.f;
			if (RecordInputs.Num() > 0)
			{
				// 记录最近输入时间间隔
				InputTimeInterval = UKismetSystemLibrary::GetGameTimeInSeconds(this) - RecordInputs.Last().Value;

				// Reset queue if input interval > 0.3s (treat as new input sequence)
				// 输入时间间隔超过0.3秒 → 重置队列（视为新输入序列）
				if (InputTimeInterval > 0.3f)
				{
					RecordInputs.Reset(3);
						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, 
						TEXT("[连续按键检测->输入记录] 重置RecordInputs，输入间隔%.2fs > 0.3s"), 
						InputTimeInterval);
				}
			}
			else
			{
				InputTimeInterval = 0.f;
			}

			// Remove oldest record if queue has ≥3 entries (keep latest 3)
			// 队列满3条 → 移除最早一条（保持最新3条）
			if (RecordInputs.Num() >= 3)
			{
				RecordInputs.RemoveAt(0);
			}
			
			// Add new record if angle changes (avoid duplicate angles)
			// 角度变化时添加新记录（避免重复角度）
			if (RecordInputs.IsEmpty() || (RecordInputs.Num() > 0 && !FMath::IsNearlyEqual(CurrentInputAngle, RecordInputs.Last().Key)))
			{
				RecordInputs.Add({ CurrentInputAngle, CurrentInputTime });
					NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, 
					TEXT("[连续按键检测->输入记录] 添加新输入：角度=%.1f°, 时间=%.3fs, 当前队列长度=%d"), 
					CurrentInputAngle, CurrentInputTime, RecordInputs.Num());
			}

			

			// 基于角度和间隔的小角度计算
			if (RecordInputs.Num() == 3)
			{
				bool bShouldPivot = false;          // 是否触发折返
		        FString PivotReason = TEXT("");     // 触发原因（用于日志）

				// 重置缓存数据，每次重新计算时清空
				CachedSmallAnglePivotData.Reset();

		        // 条件1：大角度折返（角度>=80°）,角度和间隔开放在LocomotionData中配置
		        if (AbsAngleDiff >= LocomotionData->GetResponseContinuousInputMaxAngle())
		        {
		            bShouldPivot = true;
		            PivotReason = FString::Printf(TEXT("大角度折返：%.1f° >= %.1f°"), AbsAngleDiff, LocomotionData->GetResponseContinuousInputMaxAngle());

		        	// 标记为大角度折返
		        	CachedSmallAnglePivotData.bIsSmallAnglePivot = false;
		        	CachedSmallAnglePivotData.AngleDiff = AbsAngleDiff;
		        	CachedSmallAnglePivotData.InputTimeInterval = InputTimeInterval;
		        	CachedSmallAnglePivotData.CachedFrame = GFrameCounter;
		            
		            // 绘制大角度折返的方向箭头（红色）
		            const FVector ActorLocation = AvatarCharacter->GetActorLocation();
		            const FVector DesiredDir = DesiredRotation.Vector() * 200.f;
		            /*UKismetSystemLibrary::DrawDebugArrow(this, ActorLocation, ActorLocation + DesiredDir, 
		                100.f, FLinearColor::Red, 3.f, 5.f);*/
		            
						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, 
		                TEXT("[连续按键检测->执行大角度折返] 角度差(%.1f°) >= 阈值%.1f°, 触发正常折返(留意红色箭头)"), 
		                AbsAngleDiff, LocomotionData->GetResponseContinuousInputMaxAngle());

        			//UE_VLOG_ARROW(AvatarCharacter, LogNeonVMM,Verbose, ActorLocation, ActorLocation + DesiredDir, FColor::Red, TEXT("大角度差(%.1f)"), AbsAngleDiff);
		        }
		        // 条件2：小角度+长间隔（角度>=70° 且<135 且 间隔>=0.25s）,角度和间隔开放在LocomotionData中配置
		        else if (AbsAngleDiff >= LocomotionData->GetResponseContinuousInputMinAngle() &&
						 AbsAngleDiff < LocomotionData->GetResponseContinuousInputMaxAngle()&&
						 InputTimeInterval >= LocomotionData->GetResponseContinuousInputIntervalTime())
		        {
		            bShouldPivot = true;
		        	bHasTriedSmallAnglePivot = true; 
		            PivotReason = FString::Printf(TEXT("小角度+长间隔：%.1f° > %.1f°, 间隔%.3fs >= %.3fs"), 
		                AbsAngleDiff, LocomotionData->GetResponseContinuousInputMinAngle(), InputTimeInterval, LocomotionData->GetResponseContinuousInputIntervalTime());

		        	// 缓存小角度折返数据
		        	CachedSmallAnglePivotData.bIsSmallAnglePivot = true;
		        	CachedSmallAnglePivotData.AngleDiff = AbsAngleDiff;
		        	CachedSmallAnglePivotData.InputTimeInterval = InputTimeInterval;
		        	CachedSmallAnglePivotData.CachedFrame = GFrameCounter;
		            
		            // 绘制小角度折返的方向箭头（绿色）,角度和间隔开放在LocomotionData中配置
		            const FVector ActorLocation = AvatarCharacter->GetActorLocation();
		            const FVector DesiredDir = DesiredRotation.Vector() * 150.f;
		            /*UKismetSystemLibrary::DrawDebugArrow(this, ActorLocation, ActorLocation + DesiredDir, 
		                80.f, FLinearColor::Green, 3.f, 5.f);*/
		            
						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, 
		                TEXT("[连续按键检测->执行小角度折返] 角度差(%.1f°) > 角度阈值(%.1f°), 输入间隔(%.3fs) >= 时间阈值(%.3fs), 触发小角度折返(留意绿色箭头)"), 
		                AbsAngleDiff, LocomotionData->GetResponseContinuousInputMinAngle(), 
		                InputTimeInterval, LocomotionData->GetResponseContinuousInputIntervalTime());

        			//UE_VLOG_ARROW(AvatarCharacter, LogNeonVMM,Verbose, ActorLocation, ActorLocation + DesiredDir, FColor::Green, TEXT("小角度差(%.1f)+短间隔(%.2fs)"), AbsAngleDiff, InputTimeInterval);
		        }
		        // 条件3：小角度+短间隔（角度<80° 且 间隔<0.25s）→ 不触发折返，继续正常移动流程
		        else
		        {
		            // 绘制不触发折返的方向箭头（黄色）
		            const FVector ActorLocation = AvatarCharacter->GetActorLocation();
		            const FVector DesiredDir = DesiredRotation.Vector() * 100.f;
		            /*UKismetSystemLibrary::DrawDebugArrow(this, ActorLocation, ActorLocation + DesiredDir, 
		                50.f, FLinearColor::Yellow, 3.f, 3.f);*/

		        	// 标记为不满足折返条件
		        	CachedSmallAnglePivotData.bIsSmallAnglePivot = false;
		        	CachedSmallAnglePivotData.AngleDiff = AbsAngleDiff;
		        	CachedSmallAnglePivotData.InputTimeInterval = InputTimeInterval;
		        	CachedSmallAnglePivotData.CachedFrame = GFrameCounter;
		            
		            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, 
		                TEXT("[连续按键检测->执行正常移动] 角度差(%.1f°) %s 角度阈值(%.1f°), 输入间隔(%.3fs) < 时间阈值(%.3fs), 不触发小角度折返, 继续正常Loop流程(留意黄色箭头)"), 
		                AbsAngleDiff,
		                AbsAngleDiff< LocomotionData->GetResponseContinuousInputMinAngle() ? TEXT("<") : TEXT(">"),
		                LocomotionData->GetResponseContinuousInputMinAngle(), 
		                InputTimeInterval, LocomotionData->GetResponseContinuousInputIntervalTime());

        			// UE_VLOG_ARROW(AvatarCharacter, LogNeonVMM,Verbose, ActorLocation, ActorLocation + DesiredDir, FColor::Yellow, TEXT("小角度(%.1f°)+短间隔(%.2fs)"), AbsAngleDiff, InputTimeInterval);
		        }

		        // 如果满足折返条件，尝试触发折返
		        if (bShouldPivot)
		        {
		            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, 
		                TEXT("[连续按键检测->尝试折返触发] 原因：%s ; 角色朝向(%.1f°), 期望朝向(%.1f°), 角度差(%.1f°), 输入间隔(%.3fs)"), 
		                *PivotReason, 
		                CurrentActorRot.Yaw, DesiredRotation.Yaw, AbsAngleDiff, InputTimeInterval);

		            // 调用现有的折返更新逻辑
		            if (UpdateMovementPivot(FLT_MAX))
		            {
		                NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, 
		                    TEXT("[连续按键检测->尝试触发折返成功] UpdateMovementPivot返回true"), 
		                    GFrameCounter, __FUNCTION__);
		                return; // 折返成功，直接返回
		            }
		            else
		            {
		                NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, 
		                    TEXT("[连续按键检测->折返失败] UpdateMovementPivot返回false，继续正常移动流程"), 
		                    GFrameCounter, __FUNCTION__);

		            	// 若已尝试小角度折返但失败，直接返回，阻止后续普通折返逻辑
		            	if (bHasTriedSmallAnglePivot)
		            	{
		            		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, 
								TEXT("[连续按键检测->小角度折返互斥] 小角度折返尝试失败，阻止后续普通折返逻辑，直接返回"), 
								GFrameCounter, __FUNCTION__);
		            		return; // 阻止后续switch中的普通折返逻辑
		            	}
		            }
		        }
			}
			
			// 移动循环逻辑
			// 3 records → determine if it's circle movement
			// 3条记录 → 判断是否为移动弧形
			if (RecordInputs.Num() == 3)	// 为了小角度折返改成2次
			{
				// Calculate continuous angle differences (unwind to avoid -180/180° anomaly)
                // 计算连续角度差（解缠绕，避免-180/180度异常）
				float AngleDifference1 = FMath::UnwindDegrees(RecordInputs[1].Key - RecordInputs[0].Key);
				float AngleDifference2 = FMath::UnwindDegrees(RecordInputs[2].Key - RecordInputs[1].Key);

				// Normalize angles to [-180, 180]
				// 归一化角度到[-180, 180]
				float NormalizedAngle1 = FMath::UnwindDegrees(RecordInputs[0].Key);
				float NormalizedAngle2 = FMath::UnwindDegrees(RecordInputs[1].Key);
				float NormalizedAngle3 = FMath::UnwindDegrees(RecordInputs[2].Key);

				// All 3 angles are different → preliminary circle movement
				// 三个角度不同 → 初步判定为移动循环
				bIsCircle = NormalizedAngle1 != NormalizedAngle2 && NormalizedAngle2 != NormalizedAngle3 && NormalizedAngle1 != NormalizedAngle3;

				// Determine circle direction (right/left): based on angle difference direction and range
				// 判断循环方向（右/左）：基于角度差方向与角度范围
				if ((AngleDifference1 > 0 && AngleDifference2 > 0) ||											 // 连续右偏
					(AngleDifference1 > 0 && AngleDifference2 < 0 && NormalizedAngle3 < NormalizedAngle1) ||	 // 跨180度右偏
					(AngleDifference1 < 0 && AngleDifference2 > 0 && NormalizedAngle3 > NormalizedAngle1) ||	 // 跨-180度右偏
					(AngleDifference1 > 0 && AngleDifference2 < 0 && NormalizedAngle3 > NormalizedAngle1) ||	 // 右偏后回正
					(AngleDifference1 < 0 && AngleDifference2 > 0 && NormalizedAngle3 < NormalizedAngle2))		 // 左偏后回正
				{
					// 右向循环
					bIsRightCircle = true;
					//NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("Moving to the right"));
				}
				else if ((AngleDifference1 < 0 && AngleDifference2 < 0) ||										// 连续左偏
					(AngleDifference1 < 0 && AngleDifference2 > 0 && NormalizedAngle3 < NormalizedAngle1) ||	// 跨-180度左偏
					(AngleDifference1 > 0 && AngleDifference2 < 0 && NormalizedAngle3 < NormalizedAngle1) ||	// 跨180度左偏
					(AngleDifference1 > 0 && AngleDifference2 < 0 && NormalizedAngle3 < NormalizedAngle2))		// 右偏后回正左偏
				{
					// 左向循环
					bIsRightCircle = false;
					//NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("Moving to the left"));
				}
				else
				{
					// 方向不一致 → 非循环
					bIsCircle = false;
					//NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("No consistent direction"));
				}
			}
			else
			{
				// 记录不足3条 → 非循环
				bIsCircle = false;
			}
			
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入移动弧形, 移动方向为右向 %hhd  "),bIsRightCircle);
			
			// Trigger circle movement (return if successful)
			// 触发移动弧形（成功则返回）
			if (bIsCircle && ResponseMovementCircle(bIsRightCircle))
			{
				return;
			}
		}

		// 4.3 Handle by Locomotion Status
		// 4.3 按运动状态分支处理
		
		// STOP status: Check moving montage weight; trigger pivot if met
		// 停步状态：检查移动蒙太奇权重，满足则触发折返
		if (LocomotionStatus == ELocomotionStatus::STOP)
		{
			// If we still keep a higher weighted moving animation, we should respond to the pivot in time
			// 如果我们仍保留较高权重的移动动画，应及时响应枢轴点
			if (FAnimMontageInstance* theMovingMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, MovingMontage))
			{
				const float theMontageWeight = theMovingMontageInstance->GetWeight();
				const float theBlendTime = theMovingMontageInstance->GetBlendTime();

				// Trigger pivot if moving montage weight is sufficient OR blend time is short
				// 移动蒙太奇权重足够 或 淡入时间短 → 触发折返
				if (theMontageWeight >= LocomotionData->ResponsePivotAsMovingWeightFromStop ||
					theBlendTime <= LocomotionData->ResponsePivotAsMovingBlendTimeFromStop)
				{
					NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从移动循环->停步状态时进入折返, 调用UpdateMovementPivot, 当前状态信息: 移动循环蒙太奇权重 = %.2f / DA配置允许切换权重 %.2f, 移动循环混合时间 =%.2f / DA配置允许切换的混合时间%.2f "),
					   theMontageWeight, LocomotionData->ResponsePivotAsMovingWeightFromStop,
					   theBlendTime, LocomotionData->ResponsePivotAsMovingBlendTimeFromStop);
					// Update response movement pivot animation
					if (UpdateMovementPivot(FLT_MAX))
					{
						return;
					}
				}
			}
		}

		// 4.3 Handle by Locomotion Status
		// 4.3 按运动状态分支处理
		switch (GetLocomotionStatus())
		{
			// MAX/IDLEBREAKS/TRANSITION/TURNINPLACE: Try start; loop if failed
			// 无效/Idle/停步/过渡/原地转身状态分支：尝试起步，失败则移动循环
			case ELocomotionStatus::MAX:
			case ELocomotionStatus::IDLEBREAKS:
			case ELocomotionStatus::STOP:
			case ELocomotionStatus::TRANSITION:
			case ELocomotionStatus::TURNINPLACE:

				// Low stop montage weight → trigger pivot
				// 停步蒙太奇权重低 → 触发折返
				if (FAnimMontageInstance* StopMontageInstance = UVMM_MontageLibrary::GetActiveInstanceForMontage(AnimInstance, StopMontage))
				{
					if (StopMontageInstance->GetWeight() < 0.5f)
					{

						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从停步->移动折返逻辑, 原因：停步蒙太奇权重低, 停步动画权重 = %.2f < 0.5 "),StopMontageInstance->GetWeight());

						if (UpdateMovementPivot(FLT_MAX))
						{
							return;
						}
					}
				}

				// AI Character: Skip if montage is still blending in (avoid animation interrupt)
				// AI角色：蒙太奇仍在淡入 → 跳过（避免动画中断）
				//@TODO:吞怪物的输入无所谓，等那边notify触发正确之后再更改逻辑
				//@FZJ: avoid montage is playing but notify isn't trigger.
				if (FAnimMontageInstance* ActiveMontageInstance = UVMM_MontageLibrary::GetActiveInstanceForMontage(AnimInstance, GetLocomotionMontage()))
				{
					if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetAvatarActorFromActorInfo()))
					{
						if (ActiveMontageInstance->GetBlend().GetBlendTimeRemaining() != 0.f)
						{
							return;
						}
					}
					
				}
				
				// We always try play start animation
				// 尝试触发起步

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入移动起步， [当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				   *CurrentGait.GetTagLeafName().ToString(),
				   *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );

				if (ResponseMovementStart(CurrentGait, MoveFootDirection, MoveDirection))
				{
					break;
				}

				// We always try play default moving animation
				// 尝试触发移动循环

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入移动循环， [当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				   *CurrentGait.GetTagLeafName().ToString(),
				   *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );

				ResponseMovementLoop(CurrentGait, MoveDirection);
				break;

			// START status: Restart if input direction changes (low weight); else pivot/loop
			// 起步状态分支：输入方向变化且权重低则重起步，否则折返或循环
			case ELocomotionStatus::START:
			
				// Pivotal rotation + input direction change → restart if weight is low
				// 轴向旋转模式+输入方向变化 → 权重低则重新起步
				if ((AvatarCharacter->IsPivotalRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection))
				{
					if (FAnimMontageInstance* StartMontageInstance = UVMM_MontageLibrary::GetActiveInstanceForMontage(AnimInstance, StartMontage))
					{
						if (StartMontageInstance->GetWeight() < 0.67f)
						{

							NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从起步->重新起步, 原因：处于轴向旋转模式, 输入方向变化, 蒙太奇权重 = %.2f < 0.67 ; 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),StartMontageInstance->GetWeight(),
							   *UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
							   *CurrentGait.GetTagLeafName().ToString(),
							   *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
							   );

							if (ResponseMovementStart(CurrentGait, MoveFootDirection, MoveDirection))
							{
								break;
							}
						}
					}
				}

				// Trigger pivot (return if successful)
				// 触发折返（成功则返回）

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从起步->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
			   *CurrentGait.GetTagLeafName().ToString(),
			   *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			   );

				if (UpdateMovementPivot(FLT_MAX))
				{
	
					return;
				}

				// Input direction change → trigger loop movement
				// 输入方向变化 → 触发移动循环
				if ((AvatarCharacter->IsPivotalRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection)
					|| (AvatarCharacter->IsTargetedRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection))
				{

						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从起步->移动循环, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
					   *CurrentGait.GetTagLeafName().ToString(),
					   *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
					   );

					ResponseMovementLoop(CurrentGait, MoveDirection);
				}
				break;

			// MOVING/CIRCLE status: Trigger pivot; loop if failed
			// 移动/循环状态：触发折返，失败则移动循环
			case ELocomotionStatus::MOVING:
			case ELocomotionStatus::CIRCLE:
				// Update response movement pivot animation
				// 尝试从移动循环/移动弧形->移动折返

					NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从移动循环/移动弧形->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				 *CurrentGait.GetTagLeafName().ToString(),
				 *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );


				// 必须得未触发小折返和连续方向循环才能进入折返更新状态
				if (!bHasTriedSmallAnglePivot && !bIsCircle)
				{
					if (UpdateMovementPivot(FLT_MAX))
					{
						return;
					}
				}
				

				// Always Response Movement Loop
				// 永远尝试从移动循环/移动弧形->移动循环

					NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("永远尝试从移动循环/移动弧形->移动循环, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				   *CurrentGait.GetTagLeafName().ToString(),
				   *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );

				ResponseMovementLoop(CurrentGait, MoveDirection);
				break;

			// PIVOT status: Only trigger pivot (avoid other logic interference)
			// 折返状态：仅触发折返（避免其他逻辑干扰）
			case ELocomotionStatus::PIVOT:
				// Update response movement pivot animation
				// 尝试从移动折返->移动折返

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从移动折返->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				 *CurrentGait.GetTagLeafName().ToString(),
				 *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );

				if (UpdateMovementPivot(FLT_MAX))
				{
					return;
				}
				
				break;

			// GAITTRANSITION status: Trigger pivot; handle by rotation mode if failed
			// 步态切换状态：触发折返，否则按旋转模式处理
			case ELocomotionStatus::GAITTRANSITION:
				// Update response movement pivot animation
				// 尝试从步态切换->移动折返

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从步态切换->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				 *CurrentGait.GetTagLeafName().ToString(),
				 *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );

				if (UpdateMovementPivot(FLT_MAX))
				{
					return;
				}

				// Pivotal rotation mode → skip (wait for transition completion)
				// 轴向旋转模式 → 跳过（等待切换混合完成）
				if (AvatarCharacter->IsPivotalRotationMode4GameplayTag())
				{
					return;
				}

				// Input direction change → trigger loop movement
				// 输入方向变化 → 触发移动循环
				if ((AvatarCharacter->IsPivotalRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection)
					|| (AvatarCharacter->IsTargetedRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection))
				{

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从步态切换->移动循环, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
					 *CurrentGait.GetTagLeafName().ToString(),
					 *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
					   );
	
					ResponseMovementLoop(CurrentGait, MoveDirection);
				}
				break;

			// JUMPLAND status: Trigger pivot; start/force stop if failed
			// 跳跃着陆状态：触发折返，失败则起步或强制停止
			case ELocomotionStatus::JUMPLAND:
			{
				// 尝试从跳跃着陆->移动折返

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从跳跃着陆->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				 *CurrentGait.GetTagLeafName().ToString(),
				 *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );
	
				if (UpdateMovementPivot(FLT_MAX))
				{
					return;
				}

				// 尝试从跳跃着陆->移动起步

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从跳跃着陆->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				 *CurrentGait.GetTagLeafName().ToString(),
				 *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );

				if (ResponseMovementStart(CurrentGait, MoveFootDirection, MoveDirection))
				{
					break;
				}

				// force stop JUMPLAND montage if failed
				// 起步失败则强制停止跳跃着陆蒙太奇
				StopSkillMontage(GetLocomotionMontageNetworkID(ELocomotionStatus::JUMPLAND));
				break;
			}

			// JUMPMOBILELAND status: Trigger pivot; handle by rotation mode if failed
			// 移动跳跃着陆状态：触发折返，否则按旋转模式处理
			case ELocomotionStatus::JUMPMOBILELAND:
			{
				// 尝试从移动跳跃着陆->移动折返

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从移动跳跃着陆->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				 *CurrentGait.GetTagLeafName().ToString(),
				 *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );

				if (UpdateMovementPivot(FLT_MAX))
				{
					return;
				}

				// Pivotal rotation mode → skip
				// 轴向旋转模式 → 跳过
				if (AvatarCharacter->IsPivotalRotationMode4GameplayTag())
				{
					return;
				}

				// Targeted rotation + same input direction → skip
				// 靶向旋转模式+输入方向不变 → 跳过
				if (AvatarCharacter->IsTargetedRotationMode4GameplayTag() && ActivatedInputDirection == InputDirection)
				{
					return;
				}

				// 尝试从移动跳跃着陆->移动循环

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从移动跳跃着陆->移动循环, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
				 *CurrentGait.GetTagLeafName().ToString(),
				 *UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				   );

				ResponseMovementLoop(CurrentGait, MoveDirection);
				break;
			}
		}
	}
}

#pragma region Chooser

FChooserFilterParameters UVMM_GameplayAbility_HeroLocomotion::GetChooserFilterParameters(
    ELocomotionStatus InLocomotionStatus, FChooserFootPositionSelection InFootPositionSelection)
{
    	// Define the default Chooser Filter Parameters
	FChooserFilterParameters OutChooserFilterParameters = FChooserFilterParameters();

	// Check the animation instance is valid
	auto* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (AnimInstance == nullptr)
	{
		return OutChooserFilterParameters;
	}

	// Check Character Is Valid
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		return OutChooserFilterParameters;
	}

	// Check Movement Component Is Valid
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!MovementComp)
	{
		return OutChooserFilterParameters;
	}

	// Get current movement data
	ELandingType LandingType = ELandingType::MAX;
	{
		switch (InLocomotionStatus)
		{
		case ELocomotionStatus::JUMPSTART:
			break;

		case ELocomotionStatus::JUMPMOBILELAND:
			LandingType = MovementComp->DetermineLandingType();
			break;

		case ELocomotionStatus::JUMPLAND:
			LandingType = MovementComp->DetermineLandingType();
			break;
			
		default:
			break;
		}
	}
	
	// Get Foot Index
	int32 FootIndex = 0;
	if (InFootPositionSelection.bIsAssignPostion)
	{
		FootIndex = InFootPositionSelection.FootIndex;
	}
	else
	{
		switch (InLocomotionStatus)
		{
		case ELocomotionStatus::START:
			FootIndex = GetStartMontageFootIndex();
			break;
		
		default:
			FootIndex = GetFootPosition();
			break;
		}
	}

	FGameplayTag CurrentGait = MovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	{
		switch (InLocomotionStatus)
		{
		case ELocomotionStatus::IDLEBREAKS:
			CurrentGait = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle();
			break;

		case ELocomotionStatus::TURNINPLACE:
			CurrentGait = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle();
			break;

		case ELocomotionStatus::GAITTRANSITION:
			CurrentGait = MovementComp->CharacterBase->GetLastGaitGameplayTag();
			break;

		case ELocomotionStatus::JUMPSTART:
			{
				if (MovementComp->HasPlayerInput())
				{
					JumpStartGait = CurrentGait;
					break;
				}
				else
				{
					CurrentGait = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle();
					JumpStartGait = CurrentGait;
					break;
				}
			}
		case ELocomotionStatus::JUMPFALLING:
			if (JumpStartGait == FGameplayTag::EmptyTag)
			{
				// 直接从平地进的Falling
				if (MovementComp->HasPlayerInput())
				{
					JumpStartGait = CurrentGait;
					break;
				}
				else
				{
					CurrentGait = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle();
					JumpStartGait = CurrentGait;
					break;
				}
			}
			else
			{
				// JumpStart进的Falling
				CurrentGait = JumpStartGait;
				break;
			}


		case ELocomotionStatus::JUMPLAND:
			{
				CurrentGait = JumpStartGait;
				break;
			}

		case ELocomotionStatus::JUMPMOBILELAND:
			{
				CurrentGait = JumpStartGait;
				break;
			}

		case ELocomotionStatus::STOP:
			{
				// 当上一次运动状态等于跳跃落地，并且疾跑落地后进停步
				if (LocomotionStatus ==ELocomotionStatus::JUMPLAND &&  JumpLandGait != FGameplayTag::EmptyTag)
				{
					CurrentGait = JumpLandGait;
				}
				break;
			}

			

		default:
			CurrentGait = MovementComp->CharacterBase->GetCurrentGaitGameplayTag();
			break;
		}
	}


	// Get Angle Direction
	EAngleDirection AngleDirection = EAngleDirection::MAX;
	{
		switch (InLocomotionStatus)
		{
		case ELocomotionStatus::TRANSITION:
			{
				// For：Transition
				FRotator TargetRotation = AvatarCharacter->IsTargetedRotationMode4GameplayTag() ? AvatarCharacter->GetControlRotation() : GetDesiredInputRotation();
				TargetRotation.Roll = 0.f;
				TargetRotation.Pitch = 0.f;
				const FRotator EyeRotation = UKismetMathLibrary::NormalizedDeltaRotator(TargetRotation, AvatarCharacter->GetActorRotation());
				AngleDirection = UVMM_Library::GetAngleDirectionType(EyeRotation.Yaw);
				break;
			}
		case ELocomotionStatus::START:
			{
				// For Start
				AngleDirection = GetDesiredInputDirection();
				// When the target is the forward direction, we intelligently select the starting direction according to the position of the foot
				if (FootIndex != 0 && MovementComp->GetAdjustMovementCardinalDirection() == ECardinalDirection::Forward && GetDesiredInputDirection() <= EAngleDirection::ForwardRF)
				{
					AngleDirection = FootIndex < 0 ? EAngleDirection::ForwardLF : EAngleDirection::ForwardRF;
				}

				// If the move direction is not forward, we should always reset angle direction

				// 注释开始 - 这里注释的原因是，怪物在战斗状态下，需要用转身动画作为起步动画，而转身动画的判断条件是基于AngleDirection，故AngleDirection不能内部修正为MAX	
				/*if (MovementComp->GetAdjustMovementCardinalDirection() != ECardinalDirection::Forward)
				{
					AngleDirection = EAngleDirection::MAX;
				}

				if (AvatarCharacter->IsTargetedRotationMode())
				{
					AngleDirection = EAngleDirection::MAX;
				}*/
				// 注释结束	
				break;
			}
		default:
			{
				// For: TurnInplace, Pivot
				AngleDirection = GetDesiredInputDirection();
				break;
			}
		}
	}

	// Get Input Direction
	// @muchen：作为在CHT内的过滤条件，InputDirection和AngleDirection并非互斥关系，所以注释掉下面的几个case
	EInputDirection InputDirection = MovementComp->InputDirection;
	EInputDirection theAdjustInputDirection = EInputDirection::MAX;
	bool bIsAimToRlx = false;
	{
		switch (InLocomotionStatus)
		{
			/*case ELocomotionStatus::START:
				InputDirection = AvatarCharacter->IsTargetedRotationMode4GameplayTag() ? MovementComp->InputDirection : EInputDirection::MAX;
				break; */

			case ELocomotionStatus::STOP:
				InputDirection = MovementComp->LastInputDirection;
				break;

			case ELocomotionStatus::GAITTRANSITION:
				theAdjustInputDirection = MovementComp->CharacterBase->IsPivotalRotationMode4GameplayTag() ? EInputDirection::Forward : MovementComp->InputDirection;
				bIsAimToRlx = bGaitChangedFromDataChanged && AvatarCharacter->UpdateCharacterRotationModeFrame == GFrameCounter && AvatarCharacter->GetLastRotationModeGameplayTag() ==
					UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted();
				InputDirection = bIsAimToRlx ? InputDirection : theAdjustInputDirection;
				break;

			default:
				//InputDirection = AvatarCharacter->IsTargetedRotationMode4GameplayTag() ? MovementComp->InputDirection : EInputDirection::MAX;
				break;
		}
	}

	// Get Stop Section
	ELocomotionStopSection StopSection = ELocomotionStopSection::Normal;
	{
		if (LocomotionStatus == ELocomotionStatus::START)
		{
			if (FAnimMontageInstance* ActivatedMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, GetLocomotionMontage()))
			{
				if (!FAnimWeight::IsFullWeight(ActivatedMontageInstance->GetWeight()) || ActivatedMontageInstance->GetPosition() <= 0.3f)
				{
					StopSection = ELocomotionStopSection::Immediate;
				}
			}
		}
	}

	// Get Gait Transition
	// 目标步态转换
	FGameplayTag TargetGaitTransition = AvatarCharacter->GetCurrentGaitGameplayTag();

	// Get Player Input
	bool theHasMovementInput = MovementComp->HasPlayerInput();

	// Get Is Right Foot
	bool IsRightFoot = FootIndex > 0;

	// GetRotation Mode
	const FGameplayTag RotationModeTag = AvatarCharacter->GetCurrentRotationModeGameplayTag();


	// Stance Tag
	// 姿态标签
	const FGameplayTag StanceTag = AvatarCharacter->GetCurrentStanceGameplayTag();

	FGameplayTag PivotSectionTag;
	if (InLocomotionStatus == ELocomotionStatus::PIVOT)
	{
		PivotSectionTag = GetPivotIntervalTypeTag(CurrentGait);
	}

	FGameplayTagContainer InjuredSeveredLimbTags;
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(AvatarCharacter))
	{
		InjuredSeveredLimbTags = AICharacter->GetInjuredSeveredLimbTags();
	}

	// Custom animated direction
	if (AvatarCharacter->IsPlayerControlled())
	{
		if (AvatarCharacter->GetLastRotationModeGameplayTag() != AvatarCharacter->DefaultPivotalGameplayTag
				|| AvatarCharacter->IsTargetedRotationMode4GameplayTag())
		{
			const uint64 DeltaFrame = GFrameCounter - AvatarCharacter->UpdateCharacterRotationModeFrame;
			if (DeltaFrame <= 2 || AvatarCharacter->IsTargetedRotationMode4GameplayTag())
			{
				AngleDirection = UVMM_Library::ConvertToAngleDirection(InputDirection, MovementComp->GetLastMovementRotation());
				OutChooserFilterParameters.AnimatedDirection = AnimInstance->AnimatedDirection;
			}
		}
	}

	// 计算角色与目标点的角度
	FRotator TargetRotation = AvatarCharacter->GetControlRotation();
	TargetRotation.Roll = 0.f;
	TargetRotation.Pitch = 0.f;
	const FRotator FocalRotation = UKismetMathLibrary::NormalizedDeltaRotator(TargetRotation, AvatarCharacter->GetActorRotation());
	float FocalAngle = FMath::Abs(FocalRotation.Yaw);

	// 获取起跳和落地的角度差
	float JumpLandAngleDifference = MovementComp->GetJumpLandAngleDifference();
	NEON_UE_LOG(AvatarCharacter, LogNeonHeroVmmJump, Verbose, 
		TEXT("[角度差获取] 跳跃状态=%s | 落地角度差=%.2f | 缓存数据有效性=%d | 起跳位置=%s | 落地位置=%s"),
		*UEnum::GetDisplayValueAsText(InLocomotionStatus).ToString(),
		JumpLandAngleDifference,
		MovementComp->GetJumpLandingMotionData().bIsValid,
		*MovementComp->GetJumpLandingMotionData().JumpStartLocation.ToString(),
		*MovementComp->GetJumpLandingMotionData().JumpLandLocation.ToString());
	
	// Set Input Filter Parameters
	OutChooserFilterParameters.OwnerTags = AvatarCharacter->GetLocomotionTags();
	OutChooserFilterParameters.Gait.AddTag(CurrentGait);
	OutChooserFilterParameters.LocomotionStatus = InLocomotionStatus;
	OutChooserFilterParameters.AngleDirection = AngleDirection;
	OutChooserFilterParameters.InputDirection = InputDirection;
	OutChooserFilterParameters.StopSection = StopSection;
	OutChooserFilterParameters.GaitTransition.AddTag(TargetGaitTransition);
	OutChooserFilterParameters.bHasMovementInput = theHasMovementInput;
	OutChooserFilterParameters.bIsRightFoot = IsRightFoot;
	OutChooserFilterParameters.bIsBreak = false;
	OutChooserFilterParameters.RotationMode.AddTag(RotationModeTag);
	OutChooserFilterParameters.Stance.AddTag(StanceTag);
	OutChooserFilterParameters.PivotSection.AddTag(PivotSectionTag);
	OutChooserFilterParameters.InjuredSeveredLimb = InjuredSeveredLimbTags;
	OutChooserFilterParameters.Owner = AvatarCharacter;
	OutChooserFilterParameters.LandingType = LandingType;
	OutChooserFilterParameters.FocalAngle = FocalAngle;
	OutChooserFilterParameters.JumpLandAngleDifference = JumpLandAngleDifference;
	
	// return Result
	return OutChooserFilterParameters;
}




#pragma endregion


#pragma region Pivot

// @Muchen：主角单独使用的折返功能
FGameplayTag UVMM_GameplayAbility_HeroLocomotion::GetPivotIntervalTypeTag(const FGameplayTag& InGait) const
{
	 FGameplayTag PivotTypeTag;

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return PivotTypeTag;
	}
	
	// Get animation instance to retrieve sprint duration
	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (!AnimInstance)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("Failed to get valid AnimInstance"));
		return PivotTypeTag;
	}

    // Early exit if no pivot sections are configured
    const TArray<FLocomotionPivotSection>& PivotSections = LocomotionData->GetResponsePivotIntervalSections();
    if (PivotSections.IsEmpty())
    {
        if (CVarVMM_EnableDebugDraw.GetValueOnAnyThread())
        {
            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("No PivotIntervalSections configured in LocomotionData"));
        }
        return PivotTypeTag;
    }

    // Get current gait tag for section filtering
    const FGameplayTag CurrentGaitTag = InGait;
    if (!CurrentGaitTag.IsValid())
    {
        NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("Invalid current GaitTag"));
        return PivotTypeTag;
    }

    // Get accumulated sprint duration (time since entering sprint state)
    const float MovingDuration = AnimInstance->GetMovingAccumulateTime();

    // Filter sections by current gait first (preprocessing)
    TArray<FLocomotionPivotSection> ValidGaitSections;
    for (const auto& Section : PivotSections)
    {
        if (Section.GaitTag.IsValid() && Section.GaitTag.MatchesTag(CurrentGaitTag))
        {
            ValidGaitSections.Add(Section);
        }
    }

    // Early exit if no sections match current gait
    if (ValidGaitSections.IsEmpty())
    {
        if (CVarVMM_EnableDebugDraw.GetValueOnAnyThread())
        {
            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("No PivotSections match current GaitTag: %s"), *CurrentGaitTag.ToString());
        }
        return PivotTypeTag;
    }

    // Sort valid sections by time (ascending) to ensure correct interval matching
    ValidGaitSections.Sort([](const FLocomotionPivotSection& A, const FLocomotionPivotSection& B) 
    { 
        return A.PivotSectionTime < B.PivotSectionTime; 
    });

    // Variables for interval matching
    float BestMatchTime = -1.0f;
    bool bFoundMatch = false;

    // Find the largest interval that is <= moving duration (matches [previous, current) logic)
    for (const FLocomotionPivotSection& Section : ValidGaitSections)
    {
        const float SectionTime = Section.PivotSectionTime;
        
        // Match condition: section time is within current moving duration
        if (SectionTime <= MovingDuration)
        {
            // Track the largest valid interval
            if (SectionTime > BestMatchTime)
            {
                BestMatchTime = SectionTime;
                PivotTypeTag = Section.PivotSectionTag;
                bFoundMatch = true;
            }
        }
    }

    // If no match found (moving duration < all section times), use the smallest interval
    if (!bFoundMatch)
    {
        const FLocomotionPivotSection& SmallestSection = ValidGaitSections[0];
        PivotTypeTag = SmallestSection.PivotSectionTag;
        BestMatchTime = SmallestSection.PivotSectionTime;
    }

    // Debug logging with detailed interval info
    if (CVarVMM_EnableDebugDraw.GetValueOnAnyThread())
    {
        NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("Moving Duration: %.2fs | Matched Interval: %.2fs | Pivot Tag: %s"),
            MovingDuration, BestMatchTime, *PivotTypeTag.ToString());
    }

    return PivotTypeTag;
}

/**
 * Updates movement pivot (direction reversal) state, validates trigger conditions, calculates rotation differences, and triggers pivot logic if conditions are met.
 * 更新移动折返（方向反转）状态，验证触发条件，计算旋转差值，满足条件则触发折返逻辑
 * @param InDeltaSeconds Frame interval time (in seconds) for time-based checks. 用于时间相关检查的帧间隔时间（秒）
 * @param InLastDirection Output parameter to store the last movement direction (updated in specific logic). 输出参数，用于存储上一次移动方向（在特定逻辑中更新）
 * @return True if movement pivot is successfully triggered; false otherwise. 若成功触发移动折返则返回true；否则返回false
 */
bool UVMM_GameplayAbility_HeroLocomotion::UpdateMovementPivot(const float InDeltaSeconds,
	ECardinalDirection* InLastDirection)
{
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// If current trajectory status is already pivot, no need to recheck
	// 若当前轨迹状态已为折返（PIVOT），无需重复检查
	if (TrajectoryLocomotionStatus.IsSet() && TrajectoryLocomotionStatus.GetValue() == ELocomotionStatus::PIVOT)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：当前轨迹状态已为折返，无需重复检查"));
		return false;
	}

	// Get and validate character movement component
	// 获取并验证角色运动组件
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：角色运动组件无效"));
		return false;
	}

	// Validate player movement input (pivot requires valid input)
	// 验证玩家移动输入（折返需有效输入触发）
	if (!theMovementComp->HasValidPlayerInput())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：无有效玩家移动输入"));
		return false;
	}

	// Get and validate avatar character (only locally controlled characters trigger pivot)
	// 获取并验证角色实例（仅本地控制角色可触发折返）
	if (AvatarCharacter == nullptr || !AvatarCharacter->IsLocallyControlled())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：角色实例无效或非本地控制角色"));
		return false;
	}

	// Get and validate animation instance
	// 获取并验证动画实例
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (theAnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：动画实例无效"));
		return false;
	}

	// Validate locomotion DA data (core config for pivot trigger rules)
	// 验证运动DA数据（折返触发规则的核心配置）
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动DA数据无效"));
		return false;
	}

	// Check if DA config allows pivot response
	// 检查DA配置是否允许停步时响应折返
	if (!LocomotionData->CanResponsePivotStop())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：DA配置禁用停步时响应折返，bResponsePivotStop为false"));
		return false;
	}
	
	// Check pivot speed if enabled in DA config
	// 若DA中启用折返速度检查，则验证当前速度是否达标
	if (LocomotionData->bCheckPivotSpeed)
	{
		const float Speed2D = theMovementComp->Velocity.Size2D(); // 当前2D移动速度（忽略Z轴）
		const float SpeedAlpha = Speed2D / theMovementComp->GetMaxSpeed(); // 速度占比（当前速度/最大速度）

		// 速度占比低于DA配置阈值时，不触发折返
		if (SpeedAlpha < LocomotionData->ResponsePivotAsSpeedAlpha)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：速度占比(%.2f)低于DA的ResponsePivotAsSpeedAlpha阈值(%.2f)，不触发折返"), SpeedAlpha, LocomotionData->ResponsePivotAsSpeedAlpha);
			return false;
		}
	}

	// Check pivot state if enabled in DA config
	// 若DA中启用折返状态检查，则仅允许MOVING状态触发
	if (LocomotionData->bCheckPivotState)
	{
		if (LocomotionStatus != ELocomotionStatus::MOVING)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：当前运动状态(%s)非移动，不触发折返"), *UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());
			return false;
		}
	}


	// @TODO: Old pivot montage playback check (temporarily disabled)
	// 旧版折返蒙太奇播放状态检查（暂不启用）
#if 0
	// Check the montage play condition
	if (UVMM_MontageLibrary::GetMontageIsPlaying(theAnimInstance, PivotMontage))
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：折返蒙太奇已在播放"));
		return false;
	}
#endif

#if 1 // Waiting task
	
	// Get pivot wait time from DA config (controls trigger interval)
	// 从DA配置获取折返等待时间（控制触发间隔）
	const float& NeededWaitTime = LocomotionData->GetResponsePivotIntervalTime();
	
	// Pivot wait logic: trigger only after accumulated time reaches DA config
	// 折返等待逻辑：累计时间达到DA配置后才允许触发（当前启用累计时间版本）
	if (UVMM_Library::WaitTime(InDeltaSeconds, ResponsePivotAccumulateTime, NeededWaitTime))
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("通过原因：折返需要等待时长是 %.2f , 当前累计帧时间是%.2f"),
		   NeededWaitTime,
		   ResponsePivotAccumulateTime
		   );
		ResponsePivotAccumulateTime = 0.f; // 重置累计时间
	}
	else
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("当前累计帧时间(%.2f)未达DA设定的折返需要等待时长阈值(%.2f)，不触发折返"),
		   NeededWaitTime,
		   ResponsePivotAccumulateTime
		   );
		return false;
	}
	
#else
	
	// Alternative: Fixed 0.4s interval (temporarily disabled)
	// 备选逻辑：固定0.4秒间隔（暂不启用）
	const double theDeltaInputTime = FPlatformTime::Seconds() - ResponsePivotTime;
	if (theDeltaInputTime < 0.4f)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：输入间隔(%.2f)未达0.4秒，不触发折返")theDeltaInputTime);
		return false;
	}
#endif

	// Get desired input direction and rotation (for pivot angle calculation)
	// 获取输入期望方向与旋转（用于折返角度判断）
	EAngleDirection theMoveFootDirection = GetDesiredInputDirection(); // 脚部期望方向（左/右/前等）
	const FRotator theDesiredRotation = GetDesiredInputRotation(); // 整体期望旋转（角色朝向）

	// 归一化旋转差值（范围[-180°, 180°]）
	FRotator DeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(theDesiredRotation, AvatarCharacter->GetActorRotation()); // 期望旋转 - 角色当前旋转

	/*if (InDeltaSeconds == FLT_MAX && AvatarCharacter->IsPivotalRotationMode())
	{
		const FRotator theLastDesiredRotation = GetLastDesiredInputRotation();

		DeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(theDesiredRotation, theLastDesiredRotation);
	}*/

// 	if (FAnimMontageInstance* PivotMontageInstance = UVMM_MontageLibrary::GetActiveInstanceForMontage(theAnimInstance, PivotMontage))
// 	{
// 		if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
// 		{
// 			if (const FMotionWarpingTarget* WarpingTarget = WarpingComponent->FindWarpTarget("Locomotion"))
// 			{
// 				DeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(theDesiredRotation, WarpingTarget->GetTargetTrasform().Rotator());
// 			}
// 		}
// 	}

	// @TODO: Debug visualization (temporarily commented out)
	// 调试可视化：绘制期望旋转方向箭头（暂注释）
	//const FVector ActorLocation = AvatarCharacter->GetActorLocation();
	//UKismetSystemLibrary::DrawDebugArrow(this, ActorLocation, ActorLocation + theDesiredRotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 5.f, 2.f);

	// Get current movement state data (gait, direction)
	// 获取当前运动状态数据（步态、方向）
	const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag(); // 当前步态标签（走/跑等）
	ECardinalDirection theMoveDirection = theMovementComp->GetAdjustMovementCardinalDirection();  // 当前调整后移动方向
	ECardinalDirection theLastMoveDirection = theMovementComp->GetLastMovementCardinalDirection(); // 上一次移动方向
	EInputDirection theInputDirection = theMovementComp->InputDirection; // 当前输入方向

	// @TODO: Fast pivot path (temporarily disabled, set to false)
	// 快速折返路径（暂不启用，强制为false）
	if (/*LocomotionStatus == ELocomotionStatus::MOVING || LocomotionStatus == ELocomotionStatus::CIRCLE || LocomotionStatus == ELocomotionStatus::STOP*/false)
	{
		// Trigger pivot only in pivotal rotation mode or forward direction
		// 仅在轴向旋转模式或向前方向时触发折返
		if (AvatarCharacter->IsPivotalRotationMode4GameplayTag() || theMoveDirection == ECardinalDirection::Forward)
		{
			// Check the response angle is valid
			const float theResponseAngle = LocomotionData->GetResponsePivotAngle(); // DA配置的折返触发角度
			const bool bResponsePivot = FMath::Abs(DeltaRot.Yaw) >= theResponseAngle; // 旋转角度是否达标

			// If rotation mode is pivotal but angle is insufficient, return
			// 轴向旋转模式下角度不达标则返回
			if (!bResponsePivot && AvatarCharacter->IsPivotalRotationMode4GameplayTag())
			{
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：旋转角度(%.1f°)未达DA阈值(%.1f°)，不触发折返"), FMath::Abs(DeltaRot.Yaw), theResponseAngle);
				return false;
			}

			// @TODO: Circle mode pivot delay check (wait for input stabilization)
			// 移动循环模式下折返延迟检查（等待输入稳定）
			if (LocomotionStatus == ELocomotionStatus::CIRCLE)
			{
				if (RecordInputs.Num() > 0)
				{
					const float PressedInputTime = UKismetSystemLibrary::GetGameTimeInSeconds(this) - RecordInputs.Last().Value;
					if (PressedInputTime < LocomotionData->ResponsePivotAsCircleTime)
					{
						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：循环模式输入时间(%.2f)未达DA阈值(%.2f)，不触发折返"), PressedInputTime, LocomotionData->ResponsePivotAsCircleTime);
						return false;
					}
				}
			}

			// Trigger pivot if angle condition is met
			// 角度达标则触发折返
			if (bResponsePivot)
			{
				return ResponseMovementPivot(CurrentGait, theMoveFootDirection,theMoveDirection);
			}
		}
		
		// Handle look-at rotation mode (non-pivotal)
		// 处理目标朝向旋转模式（非枢轴旋转）
		if (AvatarCharacter->IsPivotalRotationMode4GameplayTag() == false)
		{
			// Calculate movement rotation delta (check for reverse input)
			// 计算移动旋转差值（判断是否反向输入）
			const FRotator theMovementRotation = theMovementComp->GetMovementRotation();
			const FRotator theLastMovementRotation = theMovementComp->GetLastMovementRotation();
			FRotator theDeltaMovementRotation = theMovementRotation - theLastMovementRotation;
			theDeltaMovementRotation.Normalize();

			// Reverse input requires rotation delta ≥ 180°
			// 反向输入需旋转差值≥180°
			if (theDeltaMovementRotation.Yaw < 180.f)
			{
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：目标朝向模式下旋转差值(%.1f°)不足180°，不触发折返"), theDeltaMovementRotation.Yaw);
				return false;
			}

			// Update last movement direction via output parameter
			// 通过输出参数更新上一次移动方向
			if (InLastDirection != nullptr)
			{
				theLastMoveDirection = *InLastDirection;
			}

			// Validate direction change (avoid invalid/duplicate directions)
			// 验证方向切换（避免无效/重复方向）
			if (theMoveDirection == theLastMoveDirection
				|| theMoveDirection == ECardinalDirection::MAX
				|| theLastMoveDirection == ECardinalDirection::MAX)
			{
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：移动方向无效或未变化，不触发折返"));
				return false;
			}
			else
			{
				theMoveDirection = theLastMoveDirection;
				theMoveFootDirection = EAngleDirection::MAX;
			}
		}

		// Trigger pivot after direction validation
		// 方向验证通过后触发折返
		return ResponseMovementPivot(CurrentGait, theMoveFootDirection,theMoveDirection);
	}
	// Handle pivot for multiple locomotion statuses (START/MOVING/PIVOT etc.)
	// 处理多运动状态下的折返（起步/移动/折返/循环等）
	else if (LocomotionStatus == ELocomotionStatus::START
		|| LocomotionStatus == ELocomotionStatus::MOVING
		|| LocomotionStatus == ELocomotionStatus::PIVOT
		|| LocomotionStatus == ELocomotionStatus::CIRCLE
		|| LocomotionStatus == ELocomotionStatus::GAITTRANSITION
		|| LocomotionStatus == ELocomotionStatus::STOP
		|| LocomotionStatus == ELocomotionStatus::JUMPFALLING
		|| LocomotionStatus == ELocomotionStatus::JUMPLAND
		|| LocomotionStatus == ELocomotionStatus::JUMPMOBILELAND)// Check the rotation input is finished
	{
		// @TODO: Old rotation mode check (temporarily disabled)
		// 旧版旋转模式检查（暂不启用）
#if 0
		// Response velocity rotation mode only
		if (!AvatarCharacter->IsPivotalRotationMode())
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：非轴向旋转模式，不触发折返"));
			return false;
		}
#endif
		
		// Rotation curve name (matches curve in animation blueprint)
		// 旋转曲线名称（需与动画资产中的曲线一致）
		const FName theRotationCurveName = "YawRotationAlpha";

		// Get last played locomotion montage (for curve validation)
		// 获取上一次播放的运动蒙太奇（用于曲线验证）
		UAnimMontage* theLastMontage = GetLocomotionMontage();
		if (theLastMontage == nullptr)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：上一次运动蒙太奇为空"));
			return false;
		}

		// Get and validate last montage instance (curve data comes from instance)
		// 获取并验证上一次蒙太奇实例（曲线数据来源于实例）
		FAnimMontageInstance* theLastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, theLastMontage);
		if (theLastMontageInstance == nullptr)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：上一次蒙太奇实例无效"));
			return false;
		}

		// @TODO: Montage weight/position check (temporarily disabled)
		// 蒙太奇权重/位置检查（暂不启用）
#if 0
		// Simple check the play weight
		// 检查蒙太奇播放权重
		if (!theLastMontageInstance->IsStopped() && theLastMontageInstance->GetWeight() != theLastMontageInstance->GetDesiredWeight())
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：蒙太奇权重未稳定"));
			return false;
		}

		// Simple check the play position
		// 检查蒙太奇播放时间
		if (theLastMontageInstance->GetPosition() < (theLastMontage->BlendIn.GetBlendTime() + InDeltaSeconds))
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：蒙太奇播放时间未过淡入期"));
			return false;
	}
#endif
		// Check rotation curve value if enabled in DA config
		// 若DA中启用旋转曲线检查，则验证曲线值是否达标
		if (LocomotionData->bCheckPivotRotationAlpha)
		{
			// Search the curve data
			// 从蒙太奇中获取当前播放位置的曲线值
			bool bHasCurveData = false;
			const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(theLastMontage, theRotationCurveName, theLastMontageInstance->GetPosition(), bHasCurveData);

			// Only check curve value if curve exists
			// 仅当曲线数据存在时，验证曲线值是否达标
			if (bHasCurveData && theCurveValue < LocomotionData->ResponsePivotRotationAlpha)
			{
				UE_VLOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("通过原因：旋转曲线值(%.2f)低于DA阈值(%.2f)，不触发折返"),
				   theCurveValue,
				   LocomotionData->ResponsePivotRotationAlpha
				   );
				return false;
			}
		}

		// Trigger pivot only in pivotal rotation mode
		// 仅在轴向旋转模式下处理折返
		if (AvatarCharacter->IsPivotalRotationMode4GameplayTag()/* || theMoveDirection == ECardinalDirection::Forward*/)
		{
			// 动态选择角度阈值,优先使用DA数据
		    float theResponseAngle = LocomotionData->GetResponsePivotAngle(); 

		    // 计算当前角度差的绝对值
		    const float AbsAngleDiff = FMath::Abs(DeltaRot.Yaw);

		    // 优先使用小角度缓存数据
		    if (CachedSmallAnglePivotData.IsValid())
		    {
		        // 缓存有效且为小角度折返 → 使用小角度阈值
		        if (CachedSmallAnglePivotData.bIsSmallAnglePivot)
		        {
		            theResponseAngle = LocomotionData->GetResponseContinuousInputMinAngle();


		            UE_VLOG(AvatarCharacter, LogNeonVMM, Verbose, 
		                TEXT("[连续按键检测->小角度折返数据及条件有效] 使用缓存的小角度折返数据, 角度差=%.1f°, 小角度阈值=%.1f°, 输入间隔=%.3fs"), 
		                CachedSmallAnglePivotData.AngleDiff, theResponseAngle, 
		                CachedSmallAnglePivotData.InputTimeInterval);

		            // 绘制小角度折返箭头（绿色）
		            const FVector ActorLocation = AvatarCharacter->GetActorLocation();
		            const FVector DesiredDir = theDesiredRotation.Vector() * 150.f;
		            /*UKismetSystemLibrary::DrawDebugArrow(this, ActorLocation, ActorLocation + DesiredDir, 
		                80.f, FLinearColor::Green, 3.f, 5.f);*/
		        }
		        // 缓存有效但不是小角度折返 → 使用大角度阈值
		        else
		        {
		            UE_VLOG(AvatarCharacter, LogNeonVMM, Verbose, 
		                TEXT("[连续按键检测->小角度折返条件不通过] 直接退出, 角度差=%.1f°, 大角度阈值=%.1f°"), 
		                CachedSmallAnglePivotData.AngleDiff, theResponseAngle);
		        	return false;
		        }
		    }
		    // 缓存无效时，执行实时计算（属于兜底逻辑，正常不会执行）
		    else
		    {
		        UE_VLOG(AvatarCharacter, LogNeonVMM, Verbose, 
		            TEXT("[连续按键检测->小角度折返数据无效] 缓存无效, 继续以下流程, 角度差=%.1f°, 大角度阈值=%.1f°"), 
		            AbsAngleDiff, theResponseAngle);
		    }

		    // 使用动态选择的阈值进行角度判断
		    bool bResponsePivot = AbsAngleDiff >= theResponseAngle;

			// Check the response angle is valid
			/*const float theResponseAngle = LocomotionData->GetResponsePivotAngle(); // DA配置的折返触发角度
			bool bResponsePivot = FMath::Abs(DeltaRot.Yaw) >= theResponseAngle; // 初始角度判断*/

			// Adjust pivot condition if start montage is playing
			// 若起步蒙太奇正在播放，修正折返条件（对比期望旋转与起步目标旋转）
			if (bResponsePivot && UVMM_MontageLibrary::GetMontageIsPlaying(theAnimInstance, StartMontage))
			{
				// Calculate normalized yaw difference between desired rotation and start phase's target rotation
				// 计算期望旋转与起步阶段目标旋转的归一化Yaw差值 （范围[-180°, 180°]，确保角度比较的准确性）
				const float DeltaAngle = UKismetMathLibrary::NormalizedDeltaRotator(theDesiredRotation, TargetStartRotation).Yaw;

				// Disable pivot if the absolute angle difference is less than the response threshold. This prevents unnecessary pivots when the rotation change is too small during start animation
				// 若角度差的绝对值小于折返响应阈值，则禁用折返. 避免在起步动画播放时，因旋转变化过小而触发不必要的折返
				if (FMath::Abs(DeltaAngle) < theResponseAngle)
				{
					bResponsePivot = false;
				}
			}

			// Adjust pivot condition if pivot montage is already playing
			// 若折返蒙太奇正在播放，需结合当前蒙太奇状态修正折返触发条件
			if (bResponsePivot)
			{
				// Get active instance of pivot montage (to check playback state)
				// 获取当前激活的折返蒙太奇实例（用于检查播放状态与曲线数据）
				if (FAnimMontageInstance* PivotMontageInst = UVMM_MontageLibrary::GetActiveInstanceForMontage(theAnimInstance, PivotMontage))
				{
					// Get current value of rotation curve at the montage's playback position
					// 在当前播放位置获取旋转曲线（YawRotationAlpha）的数值
					bool bHasCurveData = false;
					const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(PivotMontage, theRotationCurveName, PivotMontageInst->GetPosition(), bHasCurveData);

					// Calculate normalized rotation difference between desired rotation and pivot target rotation
					// 计算期望旋转与折返目标旋转的归一化差值（范围[-180°, 180°]）
					const float DeltaAngle = UKismetMathLibrary::NormalizedDeltaRotator(theDesiredRotation, TargetPivotRotation).Yaw;

					// Disable pivot if: angle difference is insufficient, curve data exists, and curve is not at full weight
					// 以下情况禁用折返：角度差值未达阈值、曲线数据存在且未达满权重（避免中途打断）
					if (FMath::Abs(DeltaAngle) < theResponseAngle && bHasCurveData && !FAnimWeight::IsFullWeight(theCurveValue))
					{
						bResponsePivot = false;

						// Allow pivot if: montage weight is low (<=50%) and input direction has changed
						// 以下情况允许折返：蒙太奇权重较低（<=50%）且输入方向已变化（支持快速方向切换）
						if (PivotMontageInst->GetWeight() <= 0.5f && ActivatedInputDirection != theInputDirection)
						{
							bResponsePivot = true;
						}
					}
				}
			}

			// Adjust pivot condition if gait transition montage is playing
			// 若步态切换蒙太奇正在播放，需结合切换状态修正折返触发条件
			if (bResponsePivot)
			{
				// Get active instance of gait transition montage (e.g., walk -> run)
				// 获取当前激活的步态切换蒙太奇实例（如AimWalk→AlrRun的过渡动画）
				if (FAnimMontageInstance* MontageInst = UVMM_MontageLibrary::GetActiveInstanceForMontage(theAnimInstance, GaitTransitionMontage))
				{
					// Calculate normalized rotation difference between desired rotation and gait transition target rotation
					// 计算期望旋转与步态切换目标旋转的归一化差值（范围[-180°, 180°]）
					const float DeltaAngle = UKismetMathLibrary::NormalizedDeltaRotator(theDesiredRotation, TargetGaitTransitionRotation).Yaw;

					// Disable pivot if angle difference is insufficient (avoid interrupting transition)
					// 角度差值未达阈值时禁用折返（避免打断步态切换过程）
					if (FMath::Abs(DeltaAngle) < theResponseAngle)
					{
						bResponsePivot = false;

						// Allow pivot if: montage weight is low (<=50%) and input direction has changed
						// 以下情况允许折返：蒙太奇权重较低（<=50%）且输入方向已变化（支持过渡中切换方向）
						if (MontageInst->GetWeight() <= 0.5f && ActivatedInputDirection != theInputDirection)
						{
							bResponsePivot = true;
						}
					}
				}
			}
			// Check the condition
// 			if (!bResponsePivot && AvatarCharacter->IsPivotalRotationMode())
// 			{
// 				const bool bIsAllowState1 = LocomotionStatus == ELocomotionStatus::PIVOT;
// 				const bool bIsAllowState2 = LocomotionData->bResponsePivotStartStep && LocomotionStatus == ELocomotionStatus::START;
// 
// 				if (!bIsAllowState1 && !bIsAllowState2)
// 				{
// 					return false;
// 				}
// 
// // 				if (bIsAllowState1)
// // 				{
// // 					return ResponseMovementStart(theGaitAxisRange, theMoveFootDirection, theMoveDirection);
// // 				}
// 			}

			// Return early if pivot condition is not met after all adjustments
			// 经过所有条件修正后，若折返条件仍不满足则提前返回
			if (!bResponsePivot)
			{
				UE_VLOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("通过原因：修正后旋转角度未达阈值，不触发折返"));
				return false;
			}
		}

		// @TODO: Target rotation mode handling (functionality not implemented yet, returns false temporarily)
		// 靶向旋转模式处理（功能暂未实现，临时返回false）
		if (AvatarCharacter->IsTargetedRotationMode4GameplayTag())
		{
			// @TODO
			if (true)
			{
				return false;
			}

			// The following is unimplemented logic (direction change validation for target rotation mode)
			// 以下为待实现逻辑（目标朝向模式下的方向切换验证）
			
			// Calculate rotation difference between current and last movement direction
			// 计算当前与上一次移动方向的旋转差值
			const FRotator theMovementRotation = theMovementComp->GetMovementRotation();
			const FRotator theLastMovementRotation = theMovementComp->GetLastMovementRotation();
			FRotator theDeltaMovementRotation = theMovementRotation - theLastMovementRotation;
			theDeltaMovementRotation.Normalize();

			// Require rotation difference ≥ 180° for reverse input (pivot trigger)
			// 反向输入（触发折返）需旋转差值≥180°
			if (theDeltaMovementRotation.Yaw < 180.f)
			{
				return false;
			}

			// Prevent pivot if directions are the same or invalid (MAX = uninitialized)
			// 方向相同或无效（MAX表示未初始化）时不触发折返
			if (theMoveDirection == theLastMoveDirection
				|| theMoveDirection == ECardinalDirection::MAX
				|| theLastMoveDirection == ECardinalDirection::MAX)
			{
				return false;
			}
			else
			{
				theMoveDirection = theLastMoveDirection; // 使用上一次方向作为折返逻辑的基准
				theMoveFootDirection = EAngleDirection::MAX; // 重置脚部方向（此模式下不适用）
			}
		}

		//if (theMoveFootDirection <= EAngleDirection::Left)
		//{
		//	check(0);
		//}
		
		UE_VLOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("通过原因：所有验证通过，尝试进入移动折返逻辑"));
		
		UE_VLOG(AvatarCharacter, LogNeonVMM, Verbose, 
			TEXT("[UpdateMovementPivot] 准备调用ResponseMovementPivot | 角度差=%.1f°, 当前步态=%s"), 
			FMath::Abs(DeltaRot.Yaw), 
			*CurrentGait.GetTagName().ToString());
		
		// Trigger movement pivot after all validations are passed
		// 所有验证通过后，触发移动折返逻辑
		return ResponseMovementPivot(CurrentGait, theMoveFootDirection,theMoveDirection);
	}

	// Return the result
	return false;
}

// @muchen 重写是为了用Hero的GetChooserFilterParameters函数
const FLocomotionParams* UVMM_GameplayAbility_HeroLocomotion::GetJumpParams(const ELocomotionStatus InStatus,
	float& InStartPosition)
{
	// 获取ANeonCharacterBase
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：角色转换为ANeonCharacterBase失败"));
		return nullptr;
	}

	// 获取并验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：动画实例无效"));
		return nullptr;
	}

	// 检查LocomotionData
	if (!LocomotionData)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：LocomotionData 为 nullptr"));
		return nullptr;
	}
	
	// 验证动画选择器有效性
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：AnimationChooser无效"));
		return nullptr;
	}

	NEON_UE_LOG(AvatarCharacter, LogNeonHeroVmmJump, Verbose, TEXT("获取跳跃数据"));
	
	const FLocomotionParams* theJumpParams = nullptr;

	// 基础跳跃参数（不指定特定脚部）
	FChooserFilterParameters ChooserFilterParams_Jump = GetChooserFilterParameters(InStatus, FChooserFootPositionSelection());
	theJumpParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Jump);

	CurrentChooserFileterParam = ChooserFilterParams_Jump;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();
	
	// 最优姿势匹配的播放位置,仅限于用自身Asset时使用（由ComparePose输出）
	float theSearchPosition = 0.f;
	
	FChooserFilterParameters JumpChooserFilterParams_LFoot = GetChooserFilterParameters(InStatus, FChooserFootPositionSelection(true, 0));
	FChooserFilterParameters JumpChooserFilterParams_RFoot = GetChooserFilterParameters(InStatus, FChooserFootPositionSelection(true, 1));

	const FLocomotionParams* JumpParams_LFoot = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, JumpChooserFilterParams_LFoot);
	const FLocomotionParams* JumpParams_RFoot = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, JumpChooserFilterParams_RFoot);

	// 检查是否已经播放了任一候选动画（避免重复触发）
	if (JumpParams_LFoot && JumpParams_LFoot->Asset)
	{
		FAnimMontageInstance* ActiveMontageInstance1 = UVMM_MontageLibrary::GetMontageInstance(
			AnimInstance,
			JumpParams_LFoot->Asset,
			true
		);
		if (ActiveMontageInstance1 != nullptr && InStatus != ELocomotionStatus::JUMPSTART)
		{
			return nullptr;
		}
	}

	if (JumpParams_RFoot && JumpParams_RFoot->Asset)
	{
		FAnimMontageInstance* ActiveMontageInstance2 = UVMM_MontageLibrary::GetMontageInstance(
			AnimInstance,
			JumpParams_RFoot->Asset,
			true
		);
		if (ActiveMontageInstance2 != nullptr && InStatus != ELocomotionStatus::JUMPSTART)
		{
			return nullptr;
		}
	}

	// 同时存在两个候选时，并且查询范围不为空，尝试用姿势比较选择最佳参数
	if ((JumpParams_LFoot && JumpParams_LFoot->SearchRanges.Num() > 0) || (JumpParams_RFoot && JumpParams_RFoot->SearchRanges.Num() > 0))
	{
		// 先检查 ComparePose 返回值是否非空，避免空指针解引用
		if (auto ComparedParams = ComparePose({JumpParams_LFoot, JumpParams_RFoot}, theSearchPosition))
		{
			theJumpParams = ComparedParams;
			// 检查一下如果是使用借助的SearchAsset，那么不用使用他查询的BestPose作为StartPosition
			InStartPosition = (theJumpParams && theJumpParams->GetSearchAsset() == theJumpParams->SearchAsset)
							? theJumpParams->StartPosition
							: theSearchPosition;
		}
		else
		{
			// 严格判空后访问 Asset，优先级不变（有 Asset 优先，均有选1）
			theJumpParams = (JumpParams_LFoot && JumpParams_LFoot->Asset) ? JumpParams_LFoot
						  : (JumpParams_RFoot && JumpParams_RFoot->Asset) ? JumpParams_RFoot
						  : nullptr;
			
			// 最终赋值前再判空，避免解引用空指针
			if (theJumpParams)
			{
				InStartPosition = theJumpParams->StartPosition;
			}
		}
	}

	if (theJumpParams)
	{
		FChooserFilterParameters DebugFilterParameters = theJumpParams == JumpParams_LFoot ? JumpChooserFilterParams_LFoot : JumpChooserFilterParams_RFoot;
		FString DebugJumpStatusString = *UEnum::GetDisplayValueAsText(InStatus).ToString();
		FString DebugJumpFootString = DebugFilterParameters.bIsRightFoot ? TEXT("右脚") : TEXT("左脚");
		
		NEON_UE_LOG(AvatarCharacter, LogNeonHeroVmmJump, Verbose, TEXT("获取 [%s] 的筛选参数,  [脚步为] %s,  [角度方向] %s,  [输入方向] %s, [落地类型] %s , [落地角度差] %f"),
		   *DebugJumpStatusString,
		   *DebugJumpFootString,
		   *UEnum::GetDisplayValueAsText(DebugFilterParameters.AngleDirection).ToString(),
		   *UEnum::GetDisplayValueAsText(DebugFilterParameters.InputDirection).ToString(),
		   *UEnum::GetDisplayValueAsText(DebugFilterParameters.LandingType).ToString(),
		   DebugFilterParameters.JumpLandAngleDifference
		   );

		NEON_UE_LOG(AvatarCharacter, LogNeonHeroVmmJump, Verbose, TEXT("获取 [%s] 的结果参数,  [索引] %d,  [资产] %s,  [开始位置] %f,  [运动状态] %s "),
		   *DebugJumpStatusString,
		   theJumpParams->Index,
		   *theJumpParams->Asset.GetName(),
		   theJumpParams->StartPosition,
		   *UEnum::GetDisplayValueAsText(theJumpParams->LocomotionStatus).ToString()
		   );
	}
	
	return theJumpParams;
}

#pragma endregion

