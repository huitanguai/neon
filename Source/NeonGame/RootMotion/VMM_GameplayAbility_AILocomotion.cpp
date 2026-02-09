// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_GameplayAbility_AILocomotion.h"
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
#include "GenericPlatform/GenericPlatformStackWalk.h"
#include "AI/Component/NeonAIPathFollowingComponent.h"
#include "Tools/NeonLogSetting.h"
#include "NeonMonster_AnimInstance.h"
#include "AI/VMM_GameplayAbility_AI_Locomotion_Start.h"
#include "AI/VMM_GameplayAbility_AI_Locomotion_Moving.h"
#include "AI/VMM_GameplayAbility_AI_Locomotion_Stop.h"


UE_DISABLE_OPTIMIZATION



void UVMM_GameplayAbility_AILocomotion::ActivateAbility(const FGameplayAbilitySpecHandle InHandle, const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo, const FGameplayEventData* InTriggerEventData)
{
	Super::ActivateAbility(InHandle,InActorInfo,InActivationInfo,InTriggerEventData);

	if (UAbilitySystemComponent* AbilityComponent = InActorInfo->AbilitySystemComponent.Get())
	{
		UNeonCharacterMovementComponentBase* theMovementComp = Cast<UNeonCharacterMovementComponentBase>(InActorInfo->MovementComponent.Get());
		RegisterBlockInputModeChangedEvent(AbilityComponent, theMovementComp);
		AbilityComponent->OnAbilityEnded.AddUObject(this, &ThisClass::OnAbilitySystemTriggerEnded);
	}
}



void UVMM_GameplayAbility_AILocomotion::EndAbility(const FGameplayAbilitySpecHandle InHandle, const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(InHandle, InActorInfo, InActivationInfo, bReplicateEndAbility, bWasCancelled);
	if (UAbilitySystemComponent* AbilityComponent = InActorInfo->AbilitySystemComponent.Get())
	{
		UNeonCharacterMovementComponentBase* theMovementComp = Cast<UNeonCharacterMovementComponentBase>(InActorInfo->MovementComponent.Get());
		UnRegisterBlockInputModeChangedEvent(AbilityComponent, theMovementComp);
		AbilityComponent->OnAbilityEnded.RemoveAll(this);
	}
}

const ELocomotionStatus UVMM_GameplayAbility_AILocomotion::GetLocomotionStatus() const
{
	if (const UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo()))
	{
		return AnimInstance->GetLocomotionStatus();
	}
	
	return LocomotionStatus;
}



void UVMM_GameplayAbility_AILocomotion::ResponseMovementDirection(UNeonCharacterMovementComponentBase* InMovementComp)

{
	// Debug assertion: Ensure movement component is valid
	// 调试断言：确保运动组件有效
	check(InMovementComp);
	// Validate movement component
// 验证运动组件
	//if (!InMovementComp)
	//{
	//	UE_LOG(LogVMM_CoreLogic, Error, TEXT("%d, %hs, 错误：传入的运动组件为空"),
	//		GFrameCounter, __FUNCTION__);
	//	return;
	//}

	// Validate Neon character instance
	// 验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(InMovementComp->GetCharacterOwner());
	if (AvatarCharacter == nullptr)
	{
		UE_LOG(LogVMM_CoreLogic, Error, TEXT("%d, %hs, 退出原因：角色实例无效（转换为ANeonCharacterBase失败）"),
			GFrameCounter, __FUNCTION__);
		return;
	}
	bool bSuccess = false;

	// --------------------------
	// 1. Component & Condition Validation
	// --------------------------

	ON_SCOPE_EXIT
	{
		if (!bSuccess)
		{

#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_CoreLogic, Verbose, TEXT("%llu,  %hs: 响应失败,当前角色信息: [运动状态] %s, [旋转模式] %s,  [姿态] %s, [步态] %s,[期望输入] %s, [角度方向] %s,  [输入方向] %s "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*InMovementComp->CharacterBase->CurrentRotationModeGameplayTag.GetTagLeafName().ToString(),
				*InMovementComp->CharacterBase->CurrentStanceGameplayTag.GetTagLeafName().ToString(),
				*InMovementComp->CharacterBase->GetCurrentGaitGameplayTag().ToString(),
				*UEnum::GetDisplayValueAsText(InMovementComp->GetAdjustMovementCardinalDirection()).ToString(),
				*UEnum::GetDisplayValueAsText(InMovementComp->MovementDirection).ToString(),
				*UEnum::GetDisplayValueAsText(InMovementComp->InputDirection).ToString()
			);
#endif
			InMovementComp->RevertMovementInput();
		}

	};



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
		UE_LOG(LogVMM_CoreLogic, Error, TEXT("%d, %hs, 退出原因：技能系统组件无效"),
			GFrameCounter, __FUNCTION__);
		return;
	}

	// Validate animation instance (required for montage playback and state checks)
	// 验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		UE_LOG(LogVMM_CoreLogic, Error, TEXT("%d, %hs, 退出原因：动画实例无效"),
			GFrameCounter, __FUNCTION__);
		return;
	}

	// Validate locomotion DA data (core config for direction response rules)
	// 验证运动DA数据（方向响应规则的核心配置）
	if (LocomotionData == nullptr)
	{
		UE_LOG(LogVMM_CoreLogic, Verbose, TEXT("%d, %hs, Invalid locomotion data！"), GFrameCounter, __FUNCTION__);
		return;
	}

	// Only handle ground movement (skip air etc.)
	// 仅处理地面移动（跳过空中 等状态）
	if (!InMovementComp->IsMovingOnGround() && !LocomotionData->bResponseDirectionNotOnGround)
	{
		UE_LOG(LogVMM_CoreLogic, Verbose, TEXT("%d, %hs, 退出原因：角色不在地面，不处理方向响应"),
			GFrameCounter, __FUNCTION__);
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
#if ENABLE_VISUAL_LOG
					UE_VLOG_UELOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%llu,  %hs:  尝试进入停步, 原因: 基础方向为MAX, 移动输入被忽略, 当前角色信息: [运动状态] %s, [旋转模式] %s,  [姿态] %s, [步态] %s, [角度方向] %s,  [输入方向] %s "),
						GFrameCounter,
						__FUNCTION__,
						*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
						*InMovementComp->CharacterBase->CurrentRotationModeGameplayTag.GetTagLeafName().ToString(),
						*InMovementComp->CharacterBase->CurrentStanceGameplayTag.GetTagLeafName().ToString(),
						*InMovementComp->CharacterBase->GetCurrentGaitGameplayTag().ToString(),
						*UEnum::GetDisplayValueAsText(InMovementComp->MovementDirection).ToString(),
						*UEnum::GetDisplayValueAsText(InMovementComp->InputDirection).ToString()
					);
#endif

					// If response failed, we should stop locomotion montage group
					// 尝试触发停步，失败则强制停止当前状态对应的蒙太奇并设为待机
					if (!ResponseMovementStop(CurrentGait, LastMoveDirection))
					{
#if ENABLE_VISUAL_LOG
						UE_VLOG_UELOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%llu,  %hs:  尝试进入停步失败, 停止当前状态 %s 对应的蒙太奇, 并设置运动状态为IDLEBREAKS"),
							GFrameCounter,
							__FUNCTION__,
							*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString());
#endif
						// Stop the active locomotion montage
						// 停止当前激活的蒙太奇
						StopSkillMontage(GetLocomotionMontageNetworkID(GetLocomotionStatus()));

						// Reset locomotion status
						// 重置运动状态为待机
						SetLocomotionStatus(ELocomotionStatus::IDLEBREAKS);
						bSuccess = false;
						return;
					}
					bSuccess = true;
					return;
				}
			}
		}

		// @Todo
		bIsCircle = false;
		RecordInputs.Reset(3);
#if ENABLE_VISUAL_LOG
		UE_VLOG_UELOG(AvatarCharacter,LogVMM_CoreLogic, Verbose, TEXT("%llu,UVMM_GameplayAbility_Locomotion::ResponseMovementDirection, StopInput"), GFrameCounter);
#endif

		// 3.2 Try turn-in-place if stop/short start/low speed (DA allows stop turn)
		// 若为停步/短起步/低速，且DA允许，尝试原地转身

		const double DeltaInputTime = UKismetSystemLibrary::GetGameTimeInSeconds(this) - LastResponseMovementInputTime;	// 获取两次移动输入之间的时间差
		const bool bIsShortStarting = DeltaInputTime <= LocomotionData->ResponseTurnInPlaceIntervalTimeFromStop;							// 检查是否为短起步（输入间隔短）
		const bool bIsStopping = GetLocomotionStatus() == ELocomotionStatus::STOP || GetLocomotionStatus() == ELocomotionStatus::MAX;					// 检查是否为停步状态
		const bool bLowSpeed = CurrentSpeed2D <= LocomotionData->ResponseTurnInPlaceSpeedFromStop;											// 检查是否为原地转身允许的低速状态

		// If the locomotion status is idle/short start/stop, we should try play turn in place animation
		// 判断是否满足原地转身的条件
//		if (/*bIsShortStarting || */bIsStopping || bLowSpeed)
//		{
//			if (LocomotionData->bResponseStopTurnInPlace && ResponseTurnInPlace(CurrentGait, MoveFootDirection))
//			{
//#if ENABLE_VISUAL_LOG
//				UE_VLOG_UELOG(AvatarCharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%llu,  %hs, 退出原因：满足原地转身条件，当前速度(%f) 小于DA中填写的ResponseTurnInPlaceSpeedFromStop(%f); 当前DA的bResponseStopTurnInPlacewe为true，允许停步时响应原地转身"),
//					GFrameCounter,
//					__FUNCTION__,
//					CurrentSpeed2D,
//					LocomotionData->ResponseTurnInPlaceSpeedFromStop
//				);
//#endif
//				return;
//			}
//		}

		// 若已在原地状态，跳过后续逻辑
		if (GetLocomotionStatus() == ELocomotionStatus::IDLEBREAKS || 
			GetLocomotionStatus() == ELocomotionStatus::TRANSITION)
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_TURNINPLACE, Verbose, TEXT("%llu,  %hs, 退出原因：当前状态:%s，方向无效不处理"),
				GFrameCounter, __FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString()
			);
#endif
			bSuccess = false;
			return;
		}

		// 3.4 Skip if already stopping (avoid duplicate stop)
		// 若已在停步状态，跳过后续逻辑
		if (GetLocomotionStatus() == ELocomotionStatus::STOP)
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%llu,  %hs, 退出原因：当前已为停步状态，方向无效不处理"),
				GFrameCounter, __FUNCTION__);
#endif
			bSuccess = false;
			return;
		}

		// 3.5 Handle delayed stop
		// 处理延迟停步，满足DA中的延迟停步选项
//		if (LocomotionData->bResponseDelayStop)
//		{
//			if (GetLocomotionStatus() == ELocomotionStatus::START || GetLocomotionStatus() > ELocomotionStatus::PIVOT)
//			{
//				// wait for rotation curve to reach threshold
//				// 等待旋转曲线 "YawRotationAlpha" 达到阈值，避免动画中断
//				const float RotationCurveValue = GetRotationAlphaCuvre(GetLocomotionMontage());
//				if (RotationCurveValue < LocomotionData->ResponseStopIntervalCurveAlpha)
//				{
//					// Check World is Valid
//					if (UWorld* World = GetWorld())
//					{
//						// 启动0.01秒循环定时器，直到曲线达标
//						TWeakObjectPtr<UVMM_GameplayAbility_Locomotion> WeakThis = this;
//						GetWorld()->GetTimerManager().SetTimer(AutoStopTimerHandle, [WeakThis]
//						{
//							if (WeakThis.IsValid())
//							{
//								WeakThis->OnAutoStopTimerEvent();
//							}
//						}, 0.01f, true);
//#if ENABLE_VISUAL_LOG
//						UE_VLOG_UELOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%llu,  %hs, 启动延迟停步定时器：旋转曲线值(%.2f) < 阈值(%.2f)"),
//							GFrameCounter, __FUNCTION__, RotationCurveValue, LocomotionData->ResponseStopIntervalCurveAlpha);
//#endif
//						return;
//					}
//				}
//			}
//		}

		// 3.6 Skip stop if blocked by gameplay tags
		// 若被游戏性标签阻塞（阻塞停步标签），跳过停步
		if (AbilityComponent->HasAnyMatchingGameplayTags(Anim_BlockedStopTags))
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%llu,  %hs, 退出停步原因：存在Anim_BlockedStopTags，方向无效不触发停步 "),
				GFrameCounter, __FUNCTION__);
#endif
			bSuccess = false;
			return;
		}

		// 3.7 Execute stop (final step for invalid direction)
		// 执行停步（方向无效的最终处理）

#if ENABLE_VISUAL_LOG
		UE_VLOG_UELOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%llu,  %hs:  尝试进入停步, 原因: 基础方向无效（MAX）, 没有被阻塞停步; 当前角色信息: [运动状态] %s, [旋转模式] %s,  [姿态] %s, [步态] %s, [角度方向] %s,  [输入方向] %s "),
			GFrameCounter,
			__FUNCTION__,
			*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
			*InMovementComp->CharacterBase->CurrentRotationModeGameplayTag.GetTagLeafName().ToString(),
			*InMovementComp->CharacterBase->CurrentStanceGameplayTag.GetTagLeafName().ToString(),
			*InMovementComp->CharacterBase->GetCurrentGaitGameplayTag().ToString(),
			*UEnum::GetDisplayValueAsText(InMovementComp->MovementDirection).ToString(),
			*UEnum::GetDisplayValueAsText(InMovementComp->InputDirection).ToString()
		);
#endif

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
			bSuccess = false;
		}
		else
		{
			bSuccess = true;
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
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_CoreLogic, Verbose, TEXT("%llu,  %hs, 退出原因：CanResponseMovement返回false, 包含阻塞标签Stop或者Input, 不处理有效输入 "),
				GFrameCounter, __FUNCTION__);
#endif
			bSuccess = false;
			return;
		}

		// @Todo
		UE_LOG(LogVMM_CoreLogic, Verbose, TEXT("%d, %hs, Direction: %s"), GFrameCounter, __FUNCTION__
			, *StaticEnum<EInputDirection>()->GetNameStringByValue((int64)InputDirection));

		// Stop transition montage (avoid conflict with current locomotion) @FZJ:不需要停止，播放下一个就会打断当前蒙太奇
		// 停止过渡蒙太奇（避免与当前运动冲突）
//		if (UVMM_MontageLibrary::GetMontageIsPlaying(AnimInstance, TransitionMontage))
//		{
//#if ENABLE_VISUAL_LOG
//			UE_VLOG_UELOG(AvatarCharacter, LogVMM_TRANSITION, Verbose, TEXT("%llu,  %hs, 停止过渡蒙太奇, 避免与当前运动冲突 "),
//				GFrameCounter, __FUNCTION__);
//#endif
//			UVMM_MontageLibrary::MontageStop(AnimInstance, TransitionMontage);
//		}

		// Record current input time (for short start check)
		// 记录当前输入时间（用于短起步判断）
		LastResponseMovementInputTime = UKismetSystemLibrary::GetGameTimeInSeconds(this);

		// 4.2 Check for Circle Movement (Continuous Direction Change)
		// 4.2 检查移动弧形（连续方向变化，如绕圈）
		if (true)
		{
			// Current input angle (Yaw)
			// 当前输入角度（Yaw）
			const float InputAngle = InMovementComp->MovementRotation.Yaw;

			// Input record queue: store last 3 input angles + times (avoid long queue)
			// 输入记录队列：存储最近3次输入角度与时间（避免队列过长）
			if (RecordInputs.Num() > 0)
			{
				// 记录最近输入时间间隔
				const float PressedInputTime = UKismetSystemLibrary::GetGameTimeInSeconds(this) - RecordInputs.Last().Value;

				// Reset queue if input interval > 0.3s (treat as new input sequence)
				// 输入时间间隔超过0.3秒 → 重置队列（视为新输入序列）
				if (PressedInputTime > 0.3f)
				{
					RecordInputs.Reset(3);
				}
			}

			// Remove oldest record if queue has ≥3 entries (keep latest 3)
			// 队列满3条 → 移除最早一条（保持最新3条）
			if (RecordInputs.Num() >= 3)
			{
				RecordInputs.RemoveAt(0);
			}

			// Add new record if angle changes (avoid duplicate angles)
			// 角度变化时添加新记录（避免重复角度）
			if (RecordInputs.IsEmpty() || (RecordInputs.Num() > 0 && !FMath::IsNearlyEqual(InputAngle, RecordInputs.Last().Key)))
			{
				RecordInputs.Add({ InputAngle, LastResponseMovementInputTime });
			}

			// 3 records → determine if it's circle movement
			// 3条记录 → 判断是否为移动弧形
			if (RecordInputs.Num() == 3)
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
					//NEON_UE_LOG(this, LogNeonVMM, Error, TEXT("Moving to the right"));
				}
				else if ((AngleDifference1 < 0 && AngleDifference2 < 0) ||										// 连续左偏
					(AngleDifference1 < 0 && AngleDifference2 > 0 && NormalizedAngle3 < NormalizedAngle1) ||	// 跨-180度左偏
					(AngleDifference1 > 0 && AngleDifference2 < 0 && NormalizedAngle3 < NormalizedAngle1) ||	// 跨180度左偏
					(AngleDifference1 > 0 && AngleDifference2 < 0 && NormalizedAngle3 < NormalizedAngle2))		// 右偏后回正左偏
				{
					// 左向循环
					bIsRightCircle = false;
					//NEON_UE_LOG(this, LogNeonVMM, Error, TEXT("Moving to the left"));
				}
				else
				{
					// 方向不一致 → 非循环
					bIsCircle = false;
					//NEON_UE_LOG(this, LogNeonVMM, Error, TEXT("No consistent direction"));
				}
			}
			else
			{
				// 记录不足3条 → 非循环
				bIsCircle = false;
			}

#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_CIRCLE, Verbose, TEXT("%llu,  %hs, 尝试进入移动弧形, 移动方向为右向 %hhd  "),
				GFrameCounter, __FUNCTION__, bIsRightCircle);
#endif

			// Trigger circle movement (return if successful)
			// 触发移动弧形（成功则返回）
			if (bIsCircle && ResponseMovementCircle(bIsRightCircle))
			{
				bSuccess = true;
				return;
			}
		}

		// 4.3 Handle by Locomotion Status
		// 4.3 按运动状态分支处理

		// STOP status: Check moving montage weight; trigger pivot if met
		// 停步状态：检查移动蒙太奇权重，满足则触发折返
		if (GetLocomotionStatus() == ELocomotionStatus::STOP)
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
#if ENABLE_VISUAL_LOG
					UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从移动循环->停步状态时进入折返, 调用UpdateMovementPivot, 当前状态信息: 移动循环蒙太奇权重 = %.2f / DA配置允许切换权重 %.2f, 移动循环混合时间 =%.2f / DA配置允许切换的混合时间%.2f "),
						GFrameCounter, __FUNCTION__,
						theMontageWeight, LocomotionData->ResponsePivotAsMovingWeightFromStop,
						theBlendTime, LocomotionData->ResponsePivotAsMovingBlendTimeFromStop);
#endif
					// Update response movement pivot animation
					if (UpdateMovementPivot(FLT_MAX))
					{
						bSuccess = true;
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
#if ENABLE_VISUAL_LOG
					UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从停步->移动折返逻辑, 原因：停步蒙太奇权重低, 停步动画权重 = %.2f < 0.5 "),
						GFrameCounter, __FUNCTION__, StopMontageInstance->GetWeight());
#endif
					if (UpdateMovementPivot(FLT_MAX))
					{
						bSuccess = true;
						return;
					}
				}
			}

			// AI Character: Skip if montage is still blending in (avoid animation interrupt)
			// AI角色：蒙太奇仍在淡入 → 跳过（避免动画中断）
			//@TODO:吞怪物的输入无所谓，等那边notify触发正确之后再更改逻辑
			//@FZJ: avoid montage is playing but notify isn't trigger.
		/*	if (FAnimMontageInstance* ActiveMontageInstance = UVMM_MontageLibrary::GetActiveInstanceForMontage(AnimInstance, GetLocomotionMontage()))
			{
				if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetAvatarActorFromActorInfo()))
				{
					if (ActiveMontageInstance->GetBlend().GetBlendTimeRemaining() != 0.f)
					{
						return;
					}
				}

			}*/

			// We always try play start animation
			// 尝试触发起步
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_START, Verbose, TEXT("%llu,  %hs, 尝试进入移动起步， [当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*CurrentGait.GetTagLeafName().ToString(),
				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			);
#endif
			if (ResponseMovementStart(CurrentGait, MoveFootDirection, MoveDirection))
			{
				bSuccess = true;
				break;
			}

			// We always try play default moving animation
			// 尝试触发移动循环
//#if ENABLE_VISUAL_LOG
//			UE_VLOG_UELOG(AvatarCharacter, LogVMM_START, Verbose, TEXT("%llu,  %hs, 尝试进入移动循环， [当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),
//				GFrameCounter,
//				__FUNCTION__,
//				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
//				*CurrentGait.GetTagLeafName().ToString(),
//				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
//			);
//#endif
//			ResponseMovementLoop(CurrentGait, MoveDirection);
			break;

			// START status: Restart if input direction changes (low weight); else pivot/loop
			// 起步状态分支：输入方向变化且权重低则重起步，否则折返或循环
		case ELocomotionStatus::START:
		case ELocomotionStatus::JUMPSTART:
			// Pivotal rotation + input direction change → restart if weight is low
			// 轴向旋转模式+输入方向变化 → 权重低则重新起步
			if ((AvatarCharacter->IsPivotalRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection))
			{
				if (FAnimMontageInstance* StartMontageInstance = UVMM_MontageLibrary::GetActiveInstanceForMontage(AnimInstance, StartMontage))
				{
					if (StartMontageInstance->GetWeight() < 0.67f)
					{
#if ENABLE_VISUAL_LOG
						UE_VLOG_UELOG(AvatarCharacter, LogVMM_START, Verbose, TEXT("%llu,  %hs, 尝试从起步->重新起步, 原因：处于轴向旋转模式, 输入方向变化, 蒙太奇权重 = %.2f < 0.67 ; 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),
							GFrameCounter,
							__FUNCTION__,
							StartMontageInstance->GetWeight(),
							*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
							*CurrentGait.GetTagLeafName().ToString(),
							*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
						);
#endif
						if (ResponseMovementStart(CurrentGait, MoveFootDirection, MoveDirection))
						{
							bSuccess = true;
							break; 
						}
					}
				}
			}

			// Trigger pivot (return if successful)
			// 触发折返（成功则返回）
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从起步->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*CurrentGait.GetTagLeafName().ToString(),
				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			);
#endif
			if (UpdateMovementPivot(FLT_MAX))
			{
				bSuccess = true;
				return;
			}

			// Input direction change → trigger loop movement
			// 输入方向变化 → 触发移动循环 @FZJ:注释原因，怪物的起步和跳跃起步可以允许通过配置GA_Locomotion来打断后摇。不管方向变不变，都执行loop
			/*if ((AvatarCharacter->IsPivotalRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection)
				|| (AvatarCharacter->IsTargetedRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection))*/
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从起步->移动循环, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),
					GFrameCounter,
					__FUNCTION__,
					*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
					*CurrentGait.GetTagLeafName().ToString(),
					*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				);
#endif
				bSuccess = ResponseMovementLoop(CurrentGait, MoveDirection);
			}
			break;

			// MOVING/CIRCLE status: Trigger pivot; loop if failed
			// 移动/循环状态：触发折返，失败则移动循环
		case ELocomotionStatus::MOVING:
		case ELocomotionStatus::CIRCLE:
			// Update response movement pivot animation
			// 尝试从移动循环/移动弧形->移动折返
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从移动循环/移动弧形->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*CurrentGait.GetTagLeafName().ToString(),
				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			);
#endif
			if (UpdateMovementPivot(FLT_MAX))
			{
				bSuccess = true;
				return;
			}

			// Always Response Movement Loop
			// 永远尝试从移动循环/移动弧形->移动循环
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 永远尝试从移动循环/移动弧形->移动循环, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*CurrentGait.GetTagLeafName().ToString(),
				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			);
#endif
			bSuccess = ResponseMovementLoop(CurrentGait, MoveDirection);
			break;

			// PIVOT status: Only trigger pivot (avoid other logic interference)
			// 折返状态：仅触发折返（避免其他逻辑干扰）
		case ELocomotionStatus::PIVOT:
			// Update response movement pivot animation
			// 尝试从移动折返->移动折返
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从移动折返->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*CurrentGait.GetTagLeafName().ToString(),
				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			);
#endif
			if (UpdateMovementPivot(FLT_MAX))
			{
				bSuccess = true;
				return;
			}
			break;

			// GAITTRANSITION status: Trigger pivot; handle by rotation mode if failed
			// 步态切换状态：触发折返，否则按旋转模式处理
		case ELocomotionStatus::GAITTRANSITION:
			// Update response movement pivot animation
			// 尝试从步态切换->移动折返
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从步态切换->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*CurrentGait.GetTagLeafName().ToString(),
				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			);
#endif
			if (UpdateMovementPivot(FLT_MAX))
			{
				bSuccess = true;
				return;
			}

			// Pivotal rotation mode → skip (wait for transition completion)
			// 轴向旋转模式 → 跳过（等待切换混合完成）
			if (AvatarCharacter->IsPivotalRotationMode4GameplayTag())
			{
				bSuccess = false;
				return;
			}

			// Input direction change → trigger loop movement
			// 输入方向变化 → 触发移动循环
			if ((AvatarCharacter->IsPivotalRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection)
				|| (AvatarCharacter->IsTargetedRotationMode4GameplayTag() && ActivatedInputDirection != InputDirection))
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从步态切换->移动循环, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),
					GFrameCounter,
					__FUNCTION__,
					*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
					*CurrentGait.GetTagLeafName().ToString(),
					*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				);
#endif	
				bSuccess = ResponseMovementLoop(CurrentGait, MoveDirection);
			}
			break;

			// JUMPLAND status: Trigger pivot; start/force stop if failed
			// 跳跃着陆状态：触发折返，失败则起步或强制停止
		case ELocomotionStatus::JUMPLAND:
		{
			// 尝试从跳跃着陆->移动折返
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从跳跃着陆->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*CurrentGait.GetTagLeafName().ToString(),
				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			);
#endif	
			if (UpdateMovementPivot(FLT_MAX))
			{
				bSuccess = true;
				return;
			}

			// 尝试从跳跃着陆->移动起步
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从跳跃着陆->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*CurrentGait.GetTagLeafName().ToString(),
				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			);
#endif
			if (ResponseMovementStart(CurrentGait, MoveFootDirection, MoveDirection))
			{
				bSuccess = true;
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
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从移动跳跃着陆->移动折返, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*CurrentGait.GetTagLeafName().ToString(),
				*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
			);
#endif
			if (UpdateMovementPivot(FLT_MAX))
			{
				bSuccess = true;
				return;
			}
			//@FZJ：注释原因是允许怪物前打断后摇进入looping
			// Pivotal rotation mode → skip
			// 轴向旋转模式 → 跳过
			//if (AvatarCharacter->IsPivotalRotationMode4GameplayTag())
			//{
			//	return;
			//}

			//// Targeted rotation + same input direction → skip
			//// 靶向旋转模式+输入方向不变 → 跳过
			//if (AvatarCharacter->IsTargetedRotationMode4GameplayTag() && ActivatedInputDirection == InputDirection)
			//{
			//	return;
			//}
			if (InMovementComp->HasPlayerInput())
			{
				// 尝试从移动跳跃着陆->移动循环
#if ENABLE_VISUAL_LOG
				UE_VLOG_UELOG(AvatarCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs, 尝试从移动跳跃着陆->移动循环, 其他状态信息：[当前运动状态] %s,  [当前步态] %s,  [当前角度方向] %s  "),
					GFrameCounter,
					__FUNCTION__,
					*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
					*CurrentGait.GetTagLeafName().ToString(),
					*UEnum::GetDisplayValueAsText(MoveFootDirection).ToString()
				);
#endif
				bSuccess = ResponseMovementLoop(CurrentGait, MoveDirection);
			}

			break;
		}
		}
	}
}

void UVMM_GameplayAbility_AILocomotion::OnCharacterRotationModeChanged(const ECharacterRotationMode InCharacterRotationMode, const ECharacterRotationMode InLastCharacterRotationMode)
{
	//这个地方貌似是主角处理折返跑的地方，之后再给怪物处理，防止被stop

}


FRotator UVMM_GameplayAbility_AILocomotion::GetDesiredInputRotation() const
{
	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return FRotator::ZeroRotator;
	}

	// Check the avatar actor is valid
	ANeonCharacterBase* theAvatarCharacter = Cast<ANeonCharacterBase>(theAbilityComponent->GetAvatarActor());
	if (theAvatarCharacter == nullptr)
	{
		return FRotator::ZeroRotator;
	}

	// Get actor view rotation data
	FVector theEyeLoc; FRotator theEyeRot;
	theAvatarCharacter->GetActorEyesViewPoint(theEyeLoc, theEyeRot);

	// Get the avatar rotation
	const FRotator theAvatarRotation = theAvatarCharacter->GetActorRotation();

	// Calculate the local view rotation
	FRotator theLocalViewRotation = theEyeRot;

	// Get the input rotation
	//FRotator theInputRotation = FRotator::ZeroRotator;
	/*if (theAvatarCharacter && theAvatarCharacter->IsPivotalRotationMode4GameplayTag())
	{
		if (auto* theMovementComp = CastChecked<UNeonCharacterMovementComponentBase>(theAvatarCharacter->GetMovementComponent()))
		{
			theInputRotation = theMovementComp->GetAdjustMovementRotation();
		}
	}
	else*/
	{
		//theLocalViewRotation = UKismetMathLibrary::NormalizedDeltaRotator(theEyeRot, theAvatarRotation);
	}

	theLocalViewRotation.Pitch = 0.f;
	theLocalViewRotation.Roll = 0.f;
	//theLocalViewRotation.Normalize();

	return theLocalViewRotation;
}

void UVMM_GameplayAbility_AILocomotion::OnAbilitySystemTriggerEnded(const FAbilityEndedData& AbilityThatEnded)
{
	if (AbilityThatEnded.AbilityThatEnded &&
		!AbilityThatEnded.AbilityThatEnded->AbilityTags.IsEmpty() && 
		AbilityThatEnded.AbilityThatEnded->AbilityTags.HasAnyExact(ActivationBlockedTags)
		)
	{
		ResetSameLocomotionStatus(GetLocomotionStatus());
	}
}

void UVMM_GameplayAbility_AILocomotion::SetLocomotionData(const UVMM_LocomotionData* InData)
{
	// UE_LOG(LogVMM_CoreLogic, Error, TEXT("%d, %hs."), GFrameCounter, __FUNCTION__);

	// Local function
	auto OnFailed = [&]()
	{
		// Revert the before animation layer weight
// 		if (UVMM_AnimInstance* theCustomAnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo()))
// 		{
// 			theCustomAnimInstance->RevertBeforeLayerWeight();
// 		}
	};

	ON_SCOPE_EXIT
	{
		bSendFutureData = false;
	};

	// Check the new data asset is valid
	if (InData == nullptr)
	{
		OnFailed();
		return;
	}

	// Cache current locomotion data
	LastLocomotionData = LocomotionData;

	// Response new locomotion data changed
	LocomotionData = InData;

	// Check the animation instance is valid
	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (AnimInstance == nullptr)
	{
		return;
	}

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		OnFailed();
		UE_LOG(LogVMM_CoreLogic, Error, TEXT("UVMM_GameplayAbility_Locomotion::SetLocomotionData, Invalid movement component"));
		return;
	}

	// Check the character owner is valid
	ANeonCharacterBase* theCharacter = Cast<ANeonCharacterBase>(theMovementComp->GetCharacterOwner());
	if (theCharacter == nullptr || !theCharacter->IsLocallyControlled())
	{
		OnFailed();
		return;
	}

	// Get current movement data
	FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	const EAngleDirection theMoveFootDirection = GetDesiredInputDirection();
	const ECardinalDirection theMoveDirection = theMovementComp->GetAdjustMovementCardinalDirection();

	// Allow Response Gait Change ,Default Is True
	bool bAllowOnGaitChanged = true;

	// Check Locomotion Data Changed Type
	if (AnimInstance->DataChangedType == ELocomotionDataChangedType::FromWeaponChanged)
	{
		bAllowOnGaitChanged = false;
	}

	/*
	 *	@muchen
	 * 在SetLocomotionData的时候，调用OnGaitChanged会有4种情况：
	 * 1. 主角初始化时，OnGaitChanged因为AnimData为空直接跳出；
	 * 2. 主角ADS移动的时候，会正常走完OnGaitChanged，并且还会走内部根据bGaitChangedFromDataChanged作为分支的部分逻辑；
	 * 3. 主角只跑步态切换时，不会经过这里，而是从SetGait到OnGaitChanged，而且不会走内部根据bGaitChangedFromDataChanged作为分支的部分逻辑；
	 * 4. 主角ADS不移动的时候，会经过这里走OnGaitChanged的逻辑，但内部会做HasValidPlayerInput判断跳出。
	 */
	if (bAllowOnGaitChanged)
	{
#if ENABLE_VISUAL_LOG
		UE_VLOG_UELOG(theCharacter, LogVMM_GAITTRANSITION, Verbose, TEXT("%llu,  %hs， 进入OnGaitChanged函数, 当前角色信息: [当前数据]%s, [上一个数据]%s, [运动状态] %s, [当前旋转模式] %s, [上一个旋转模式] %s, [当前步态] %s, [上一个步态] %s, "),
			GFrameCounter,
			__FUNCTION__,
			*LocomotionData.GetName(),
			*LastLocomotionData.GetName(),
			*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
			*theCharacter->CurrentRotationModeGameplayTag.GetTagLeafName().ToString(),
			*theCharacter->LastRotationModeGameplayTag.GetTagLeafName().ToString(),
			*theCharacter->GetCurrentGaitGameplayTag().GetTagLeafName().ToString(),
			*theCharacter->GetLastGaitGameplayTag().GetTagLeafName().ToString()
		);
#endif

		bGaitChangedFromDataChanged = true;
		OnGaitChanged(theCharacter);
		bGaitChangedFromDataChanged = false;
	}

	// AI only now
	if (LastLocomotionData && LastLocomotionData->bForceDataTransition)
	{
		ResponseDataTransition();
		return;
	}

	// Check the movement input is valid
	if (theMovementComp->HasPlayerInput())
	{
		// Refresh current movement data
		CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();

		// Response movement state again
		switch (GetLocomotionStatus())
		{
		case ELocomotionStatus::START:
#if 1
			ResponseMovementLoop(CurrentGait, theMoveDirection);
#else
			ResponseMovementStart(theGaitAxisRange, theMoveFootDirection, theMoveDirection);
#endif
			return;

		case ELocomotionStatus::MOVING:
		case ELocomotionStatus::CIRCLE:
		//case ELocomotionStatus::PIVOT:
			/*if (!bAllowOnGaitChanged)
			{
				ResponseMovementStart(CurrentGait, EAngleDirection::ForwardLF, theMoveDirection);
				return;
			}*/
			ResponseMovementLoop(CurrentGait, theMoveDirection);
			return;

		case ELocomotionStatus::GAITTRANSITION:
			// 			if (theCharacter->IsTargetedRotationMode())
			// 			{
			// 				StopSkillMontage(GetLocomotionMontageNetworkID(ELocomotionStatus::GAITTRANSITION));
			// 			}
			if (!bAllowOnGaitChanged)
			{
				ResponseMovementLoop(CurrentGait, theMoveDirection);
			}
			return;

		case ELocomotionStatus::JUMPSTART:
		case ELocomotionStatus::JUMPFALLING:
			// ResponseMovementJump(theMovementComp, ELocomotionStatus::JUMPFALLING);
			return;

		case ELocomotionStatus::JUMPMOBILELAND:

//			// Update response movement pivot animation
//			if (UpdateMovementPivot(FLT_MAX))
//			{
//#if ENABLE_VISUAL_LOG
//				UE_VLOG_UELOG(theCharacter, LogVMM_PIVOT, Verbose, TEXT("%llu,  %hs: ,尝试进入移动折返逻辑，满足条件有：基于运动状态%s , 当前包含玩家输入 "),
//					GFrameCounter,
//					__FUNCTION__,
//					*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString()
//				);
//#endif
//				return;
//			}

			if (UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo())
			{
				if (FAnimMontageInstance* ActiveMontageInstance = UVMM_MontageLibrary::GetActiveInstanceForMontage(theAnimInstance, JumpMontage))
				{
					if (ActiveMontageInstance->GetPosition() < 0.12f)
					{
						if (ResponseMovementJump(theMovementComp, ELocomotionStatus::JUMPMOBILELAND))
						{
							break;
						}
					}
				}
			}

			ResponseMovementLoop(CurrentGait, theMoveDirection);
			return;
		}
	}
	else if (theCharacter->IsTargetedRotationMode4GameplayTag())
	{
		// @TODO
		if (theCharacter->GetNeonCharacterState().bDive)
		{
			return;
		}
		StopSkillMontage(GetLocomotionMontageNetworkID(GetLocomotionStatus()));

		//在ADS期间持续进行AO时，清除待机动画
		ClearRelaxed();
		///return;  
	}

	if (ResponseTransitionFrame == GFrameCounter)
	{
		return;
	}

	// Response moving on ground now
	if (!theMovementComp->IsMovingOnGround())
	{
		return;
	}

	// Response data transition animation
	ResponseDataTransition();


}
void UVMM_GameplayAbility_AILocomotion::ResetSameLocomotionStatus(const ELocomotionStatus& InStatus)
{
//	// Get and validate character movement component
//		// 获取并验证角色运动组件
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!theMovementComp)
	{
		UE_LOG(LogVMM_CoreLogic, Verbose, TEXT("%d, %hs, 退出原因：角色运动组件无效"),
			GFrameCounter, __FUNCTION__);
		return;
	}

	// Get and validate avatar character 
	// 获取并验证角色实例
	ANeonCharacterBase* theAvatarCharacter = Cast<ANeonCharacterBase>(theMovementComp->GetCharacterOwner());
	if (!theAvatarCharacter)
	{
		UE_LOG(LogVMM_CoreLogic, Verbose, TEXT("%d, %hs, 退出原因：角色实例无效"),
			GFrameCounter, __FUNCTION__);
		return;
	}

	// Check the new status is valid
	if (GetLocomotionStatus() != InStatus)
	{
		return;
	}

	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (AnimInstance == nullptr)
	{
		return;
	}


	//停止当前的动画，重置为Idle
	UVMM_MontageLibrary::ClearMontageBindEvent(AnimInstance, GetLocomotionMontage());
	StopSkillMontage(GetLocomotionMontageNetworkID(GetLocomotionStatus()));
	/*if (FAnimMontageInstance* ActivateMontageIns = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, GetLocomotionMontage()))*/
	theMovementComp->StopMovement();
	{
	}
	LastLocomotionStatus = GetLocomotionStatus();
	LocomotionStatus = ELocomotionStatus::IDLEBREAKS;

	// 
	
	// Set Locomotion Status For AnimInstance
	AnimInstance->SetLocomotionStatus(ELocomotionStatus::IDLEBREAKS);
	AnimInstance->SetAllowCaculateMovingTime(false);
	AnimInstance->SetMovingAccumulateTime(0.f);

#if ENABLE_VISUAL_LOG
	UE_VLOG_UELOG(theAvatarCharacter, LogVMM_CoreLogic, Verbose, TEXT("%llu,  %hs, 重置运动状态为 %s"),
		GFrameCounter, __FUNCTION__, *GetNameSafe(GetLocomotionMontage())
	);
#endif
//	//怪物变成idle后，重置输入
	theMovementComp->SetMovementInput(false);
}

void UVMM_GameplayAbility_AILocomotion::OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus)
{

	// Add motion warping target
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_GameplayAbility_AILocomotion::OnAnimSkillMontageBlendOutEvent, Invalid movement component"));
		return;
	}

	//如果禁止相应输入，就不执行blendout，直接进idle break
//	if (false == CanResponseMovement())
//	{
//		ResetSameLocomotionStatus(LocomotionStatus);
//#if ENABLE_VISUAL_LOG
//		UE_VLOG_UELOG(AvatarCharacter, LogVMM_CoreLogic, Verbose,
//			TEXT("%llu,  %hs,Cant response movement,go to idlebreak. Montage: %s,bInterrupted:%d,InStatus:%s"),
//			GFrameCounter, __FUNCTION__, *GetNameSafe(InMontage), bInterrupted,
//			*UEnum::GetDisplayValueAsText(InStaus).ToString()
//		);
//#endif
//		return;
//	}

	bIsBlendingOut = true;
	ON_SCOPE_EXIT
	{
		bIsBlendingOut = false;
	};

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		UE_LOG(LogVirtualMotionMatching, Error, TEXT("UVMM_GameplayAbility_AILocomotion::OnAnimSkillMontageBlendOutEvent, Invalid movement component"));
		return;
	}



	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (!theAnimInstance)
	{
		return;
	}

#if ENABLE_VISUAL_LOG
	UE_VLOG_UELOG(AvatarCharacter, LogVMM_CoreLogic, Verbose,
		TEXT("%llu,  %hs, Montage: %s,bInterrupted:%d,InStatus:%s"),
		GFrameCounter, __FUNCTION__, *GetNameSafe(InMontage), bInterrupted,
		*UEnum::GetDisplayValueAsText(InStaus).ToString()
	);
#endif
	if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
	{
		WarpingComponent->RemoveWarpTarget(LOCOMOTION_WARPTARGET_NAME);
	}

	// Always unlock cached rotation input
	/*if (bLockRotationInput)
	{
		bLockRotationInput = false;
		theMovementComp->SetIgnoreRotationInput(false);
	}*/
	theMovementComp->SetIgnoreRotationInput(false);

	// TODO：这里是为了在混出时开启跳跃的根运动混合，这里暂时不起作用，因为ResponseMovementDirection里面清除了绑定
	if (FAnimMontageInstance* MontageIns = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, JumpMontage))
	{
		MontageIns->SetEnableMotionWeightBlend(true);
	}
	// Get last locomotion status(@FZJ:打断的时候用上一个状态，不打断自然混出用当前状态)
	const ELocomotionStatus theLocomotionStatus = bInterrupted ? InStaus : GetLocomotionStatus();

	// Preview handle cached locomotion status
	switch (theLocomotionStatus)
	{
	case ELocomotionStatus::TRANSITION:
		// Revert the after animation layer weight
// 		if (UVMM_AnimInstance* theCustomAnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo()))
// 		{
// 			theCustomAnimInstance->RevertAfterLayerWeight();
// 		}
		break;

		// case ELocomotionStatus::JUMPSTART:
		// 	StopSmoothJumpRotation();
		// 	ResponseMovementJump(theMovementComp, ELocomotionStatus::JUMPFALLING);
		// 	break;

	case ELocomotionStatus::JUMPLAND:
	case ELocomotionStatus::JUMPMOBILELAND:
		// 		// Try unlock the movement input
		// 		if (ACharacter* theChracter = theMovementComp->GetCharacterOwner())
		// 		{
		// 			if (AController* theOwnerController = theChracter->GetController())
		// 			{
		// 				theOwnerController->SetIgnoreMoveInput(false);
		// 			}
		// 		}
		break;
	}

	// Check the response condition
	//if (bInterrupted)
	//{
	//	if (CanResponseMovement() == false || !theMovementComp->IsMovingOnGround())
	//	{
	//		// @Todo
	//		// Always reset the same status
	//		ResetSameLocomotionStatus(GetLocomotionStatus());
	//		return;
	//	}
	//}

	// Get current movement data
	/*const FIntPoint theGaitAxisRange = theMovementComp->GetGaitAxisRange();*/
	const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	const EAngleDirection theMoveFootDirection = GetDesiredInputDirection();
	const ECardinalDirection theMoveDirection = theMovementComp->GetAdjustMovementCardinalDirection();
	const ECardinalDirection theLastMoveDirection = theMovementComp->GetAdjustLastMovementCardinalDirection();

	// Response cached locomotion status
	switch (theLocomotionStatus)
	{
	case ELocomotionStatus::MOVING:
		// 		// Since the engine cannot be modified, we can only try to modify the hybrid mode in a stand-alone situation
		// 		if (UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo())
		// 		{
		// 			if (AActor* thePawnOwner = theAnimInstance->TryGetPawnOwner())
		// 			{
		// 				if (thePawnOwner->IsNetMode(NM_Standalone) || true)
		// 				{
		// 					theAnimInstance->SetRootMotionMode(ERootMotionMode::RootMotionFromMontagesOnly);
		// 				}
		// 			}
		// 		}
		//情绪动画loop后接普通loop使用，目前只给怪物加，之后主角有需要也可以加
		if (!bInterrupted)
		{
			{
				ResponseMovementLoop(CurrentGait, theMoveDirection);
			}
		}else
		{
			ResponseMovementStop(CurrentGait, theMoveDirection);

    
		}
		break;

	case ELocomotionStatus::START:
	case ELocomotionStatus::PIVOT:
	case ELocomotionStatus::CIRCLE:
	case ELocomotionStatus::GAITTRANSITION:
		//if (theMovementComp->HasValidPlayerInput())
		//{
		//	// Check the trajectory status is valid
		//	if (TrajectoryLocomotionStatus.IsSet())
		//	{
		//		if (TrajectoryLocomotionStatus.GetValue() != theLocomotionStatus)
		//		{
		//			return;
		//		}
		//		else
		//		{
		//			TrajectoryLocomotionStatus.Reset();
		//		}
		//	}

		//	// Always response movement loop
		//	/*ResponseMovementLoop(theGaitAxisRange, theMoveDirection);*/
		//	ResponseMovementLoop(CurrentGait, theMoveDirection);
		//}
		break;

	case ELocomotionStatus::STOP:
	case ELocomotionStatus::TRANSITION:
		// Check the trajectory status is valid
		if (TrajectoryLocomotionStatus.IsSet())
		{
			if (TrajectoryLocomotionStatus.GetValue() != theLocomotionStatus)
			{
				return;
			}
			else
			{
				TrajectoryLocomotionStatus.Reset();
			}
		}

		if (theMovementComp->HasValidPlayerInput())
		{
			ResponseMovementDirection(theMovementComp);
		}
		else
		{
			ResetSameLocomotionStatus(theLocomotionStatus);
		}

		break;

	case ELocomotionStatus::JUMPLAND:
		// Check the trajectory status is valid
		if (TrajectoryLocomotionStatus.IsSet())
		{
			if (TrajectoryLocomotionStatus.GetValue() != theLocomotionStatus)
			{
				ResetSameLocomotionStatus(theLocomotionStatus);
				return;
			}
			else
			{
				TrajectoryLocomotionStatus.Reset();
			}
		}

		// Response cached movement input
		if (theMovementComp->HasPlayerInput())
		{
			ResponseMovementDirection(theMovementComp);
		}
		else
		{
			ResetSameLocomotionStatus(theLocomotionStatus);
		}
		break;

	case ELocomotionStatus::JUMPMOBILELAND:
		// Check the trajectory status is valid
		if (TrajectoryLocomotionStatus.IsSet())
		{
			if (TrajectoryLocomotionStatus.GetValue() != theLocomotionStatus)
			{
				ResetSameLocomotionStatus(theLocomotionStatus);
				return;
			}
			else
			{
				TrajectoryLocomotionStatus.Reset();
			}
		}

		// Response cached movement input
		if (theMovementComp->HasValidPlayerInput())
		{
			if (UpdateMovementPivot(FLT_MAX))
			{
				return;
			}

			// Always response movement loop
			/*ResponseMovementLoop(theGaitAxisRange, theMoveDirection);*/
			ResponseMovementLoop(CurrentGait, theMoveDirection);
			//ResponseMovementDirection(theMovementComp);
		}
		else
		{
			ResetSameLocomotionStatus(theLocomotionStatus);
		}
		break;

	case ELocomotionStatus::IDLEBREAKS:
		TryEnterRelaxed();
		break;
	}
}

bool UVMM_GameplayAbility_AILocomotion::ResponseMovementStart(const FGameplayTag& InGait, const EAngleDirection& InFaceDirection, const ECardinalDirection& InDirection)
{
	if (ULyraAbilitySystemComponent* AbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured()))
	{
		if (AbilityComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Start_Tag())))
		{
			if (UNeonMonster_AnimInstance* NeonMonsterAnimInst = Cast<UNeonMonster_AnimInstance>(GetAnimInstanceFromActorInfo()))
			{
				LocomotionMontages.Add(ELocomotionStatus::START, NeonMonsterAnimInst->GetLocomotionMontagePair(ELocomotionStatus::START));	
				SetLocomotionStatus(ELocomotionStatus::START);	
				return true;
			}
		}
	}
	
	return false;
}


bool UVMM_GameplayAbility_AILocomotion::ResponseMovementLoop(const FGameplayTag& InGait, const ECardinalDirection& InDirection)
{
	if (ULyraAbilitySystemComponent* AbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured()))
	{
		if (AbilityComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Moving_Tag())))
		{
			if (UNeonMonster_AnimInstance* NeonMonsterAnimInst = Cast<UNeonMonster_AnimInstance>(GetAnimInstanceFromActorInfo()))
			{
				LocomotionMontages.Add(ELocomotionStatus::MOVING, NeonMonsterAnimInst->GetLocomotionMontagePair(ELocomotionStatus::MOVING));	
				SetLocomotionStatus(ELocomotionStatus::MOVING);	
				return true;
			}
		}
	}

	return false;
}

bool UVMM_GameplayAbility_AILocomotion::ResponseMovementStop(const FGameplayTag& InGait, const ECardinalDirection& InDirection)
{
	if (ULyraAbilitySystemComponent* AbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured()))
	{
		if (AbilityComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Stop_Tag())))
		{
			if (UNeonMonster_AnimInstance* NeonMonsterAnimInst = Cast<UNeonMonster_AnimInstance>(GetAnimInstanceFromActorInfo()))
			{
				LocomotionMontages.Add(ELocomotionStatus::STOP, NeonMonsterAnimInst->GetLocomotionMontagePair(ELocomotionStatus::STOP));
				SetLocomotionStatus(ELocomotionStatus::STOP);
				return true;
			}
		}
	}

	return false;
}

void UVMM_GameplayAbility_AILocomotion::OnFaceRotation(const float InDeltaSeconds, const FRotator InControlRotation)
{

}

bool UVMM_GameplayAbility_AILocomotion::UpdateTurnInPlace(const float InDeltaSeconds)
{

	return false;
}

bool UVMM_GameplayAbility_AILocomotion::ResponseTurnInPlace(const FGameplayTag& InGait, const EAngleDirection& InDirection)
{

	return false;
}

void UVMM_GameplayAbility_AILocomotion::OnMovementModeChange(ACharacter* InCharacter, EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	check(InCharacter);

	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return;
	}

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = Cast<UNeonCharacterMovementComponentBase>(InCharacter->GetMovementComponent());
	if (theMovementComp == nullptr)
	{
		return;
	}
	ANeonCharacterBase* theAvatarCharacter = Cast<ANeonCharacterBase>(theMovementComp->GetCharacterOwner());
	if (theAvatarCharacter == nullptr || !theAvatarCharacter->IsLocallyControlled())
	{
		return;
	}
	const EMovementMode& theMovementMode = theMovementComp->MovementMode;

	// Remove the last movement mode tag
	if (const FGameplayTag* theMovementModeTag = MovementModeTags.Find(PrevMovementMode))
	{
		if (theMovementModeTag->IsValid())
		{
			theAbilityComponent->RemoveLooseGameplayTag(*theMovementModeTag);
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("UVMM_GameplayAbility_Locomotion::OnMovementModeChange, Invalid last movement mode tag: %d")
			, int32(PrevMovementMode));
	}

	 NEON_UE_LOG(this, LogNeonVMM, Log, TEXT("ZLF->UVMM_GameplayAbility_Locomotion::OnMovementModeChange, Character:%s, Role:%d, RemoteRole:%d, PrevMovementMode:%d, theMovementMode:%d, GFrameCounter:%lld"),
		*InCharacter->GetName(), InCharacter->GetLocalRole(), InCharacter->GetRemoteRole(), PrevMovementMode, theMovementMode, GFrameCounter);

	// Add the movement mode tag
	if (const FGameplayTag* theMovementModeTag = MovementModeTags.Find(theMovementMode))
	{
		if (theMovementModeTag->IsValid())
		{
			theAbilityComponent->AddLooseGameplayTag(*theMovementModeTag);
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("UVMM_GameplayAbility_Locomotion::OnMovementModeChange, Invalid movement mode tag: %d")
			, int32(theMovementMode));
	}

	// Response falling mode
	if (theMovementMode == EMovementMode::MOVE_Falling)
	{
		ResponseMovementJump(theMovementComp, ELocomotionStatus::JUMPFALLING);
	}
	else if (theMovementComp->IsMovingOnGround() && PrevMovementMode!=EMovementMode::MOVE_Walking)
	{
		ResponseMovementJump(theMovementComp, theMovementComp->HasPlayerInput() ? ELocomotionStatus::JUMPMOBILELAND : ELocomotionStatus::JUMPLAND);
	}
	else if (PrevMovementMode == MOVE_Flying && theMovementMode == MOVE_Walking)
	{
		ResponseMovementJump(theMovementComp, theMovementComp->HasPlayerInput() ? ELocomotionStatus::JUMPMOBILELAND : ELocomotionStatus::JUMPLAND);
	}
}


const FLocomotionParams* UVMM_GameplayAbility_AILocomotion::GetJumpParams(const ELocomotionStatus InStatus, float& InStartPosition)
{
	// 获取ANeonCharacterBase
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		UE_LOG(LogVMM_JUMP, Warning, TEXT("%d, %hs, 退出原因：角色转换为ANeonCharacterBase失败"),
			GFrameCounter, __FUNCTION__);
		return nullptr;
	}

	// 获取并验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		UE_LOG(LogVMM_PIVOT, Verbose, TEXT("%d, %hs, 退出原因：动画实例无效"),
			GFrameCounter, __FUNCTION__);
		return nullptr;
	}

	// 检查LocomotionData
	if (!LocomotionData)
	{
		UE_LOG(LogVMM_JUMP, Warning, TEXT("%d, %hs, 退出原因：LocomotionData 为 nullptr"),
			GFrameCounter, __FUNCTION__);
		return nullptr;
	}

	const FLocomotionParams* theJumpParams = nullptr;

	if (LocomotionData->CanUseChooserTableLocomotionData())
	{
		// 最优姿势匹配的播放位置,仅限于用自身Asset时使用（由ComparePose输出）
		float theSearchPosition = 0.f;

		FChooserFilterParameters ChooserFilterParams_JumpParams1 = GetChooserFilterParameters(InStatus, FChooserFootPositionSelection());
		//FChooserFilterParameters ChooserFilterParams_JumpParams2 = GetChooserFilterParameters(InStatus, FChooserFootPositionSelection(true, 1));

		const FLocomotionParams* JumpParams1 = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_JumpParams1);
		//const FLocomotionParams* JumpParams2 = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_JumpParams2);
		if (JumpParams1 && JumpParams1->Asset)
		{
			InStartPosition = JumpParams1->StartPosition;
				FAnimMontageInstance* ActiveMontageInstance1 = UVMM_MontageLibrary::GetMontageInstance(
				AnimInstance,
				JumpParams1->Asset,
				true
			);
			if (ActiveMontageInstance1 != nullptr && InStatus != ELocomotionStatus::JUMPSTART)
			{
				return JumpParams1;
			}
		}

		/*if (JumpParams2 && JumpParams2->Asset)
		{
			InStartPosition = JumpParams2->StartPosition;
			FAnimMontageInstance* ActiveMontageInstance2 = UVMM_MontageLibrary::GetMontageInstance(
				AnimInstance,
				JumpParams2->Asset,
				true
			);
			if (ActiveMontageInstance2 != nullptr && InStatus != ELocomotionStatus::JUMPSTART)
			{
				return JumpParams2;
			}
		}*/

		// 同时存在两个候选时，尝试用姿势比较选择最佳参数
		if (JumpParams1 /*&& JumpParams2*/)
		{
			// 先检查 ComparePose 返回值是否非空，避免空指针解引用
			if (auto ComparedParams = ComparePose({ JumpParams1/*, JumpParams2*/ }, theSearchPosition))
			{
				theJumpParams = ComparedParams;
				// 检查一下如果是使用借助的SearchAsset，那么不用使用他查询的BestPose作为StartPosition
				InStartPosition = FMath::Max(theJumpParams->StartPosition,theSearchPosition);/*(theJumpParams && theJumpParams->GetSearchAsset() == theJumpParams->SearchAsset)
					? theJumpParams->StartPosition
					: theSearchPosition;*/
			}
			//else
			//{
			//	// 严格判空后访问 Asset，优先级不变（有 Asset 优先，均有选1）
			//	theJumpParams = (JumpParams1 && JumpParams1->Asset) ? JumpParams1
			//		: (JumpParams2 && JumpParams2->Asset) ? JumpParams2
			//		: nullptr;

			//	// 最终赋值前再判空，避免解引用空指针
			//	if (theJumpParams)
			//	{
			//		InStartPosition = theJumpParams->StartPosition;
			//	}
			//}
		}
		//else
		//{
		//	// 只有一个候选或都为 nullptr，统一处理
		//	theJumpParams = JumpParams1 ? JumpParams1 : JumpParams2;
		//	if (theJumpParams)
		//	{
		//		InStartPosition = theJumpParams->StartPosition;
		//	}
		//}

#if ENABLE_VISUAL_LOG

		if (theJumpParams)
		{
			FChooserFilterParameters DebugFilterParameters = ChooserFilterParams_JumpParams1;// theJumpParams == JumpParams1 ? ChooserFilterParams_JumpParams1 : ChooserFilterParams_JumpParams2;
			FString DebugJumpStatusString = *UEnum::GetDisplayValueAsText(InStatus).ToString();
			FString DebugJumpFootString = DebugFilterParameters.bIsRightFoot ? TEXT("右脚") : TEXT("左脚");

			UE_VLOG_UELOG(AvatarCharacter, LogVMM_JUMP, Verbose, TEXT("%llu,  %hs, 获取 [%s] 的筛选参数,  [脚步为] %s,  [角度方向] %s,  [输入方向] %s, [落地类型] %s "),
				GFrameCounter,
				__FUNCTION__,
				*DebugJumpStatusString,
				*DebugJumpFootString,
				*UEnum::GetDisplayValueAsText(DebugFilterParameters.AngleDirection).ToString(),
				*UEnum::GetDisplayValueAsText(DebugFilterParameters.InputDirection).ToString(),
				*UEnum::GetDisplayValueAsText(DebugFilterParameters.LandingType).ToString()
			);

			UE_VLOG_UELOG(AvatarCharacter, LogVMM_JUMP, Verbose, TEXT("%llu,  %hs, 获取 [%s] 的结果参数,  [索引] %d,  [资产] %s,  [开始位置] %f,  [运动状态] %s "),
				GFrameCounter,
				__FUNCTION__,
				*DebugJumpStatusString,
				theJumpParams->Index,
				*theJumpParams->Asset.GetName(),
				theJumpParams->StartPosition,
				*UEnum::GetDisplayValueAsText(theJumpParams->LocomotionStatus).ToString()
			);
		}
#endif
	}

	return theJumpParams;
}

bool UVMM_GameplayAbility_AILocomotion::ResponseMovementJump(UNeonCharacterMovementComponentBase* InMovementComp, const ELocomotionStatus InStatus)
{
	if (!ValidateJumpPreconditions(InMovementComp))
	{
		return false;
	}

	// @muchen
	// 这个阶段还是JumpStart，会在进入Pivot判断时跳出，应当放在实际进入MobileJumpLand之后再进行折返检测
	/*if (HandlePivotAnimation(InMovementComp, InStatus))
	{
		return false;
	}*/
	// 获取并验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		UE_LOG(LogVMM_JUMP, Verbose, TEXT("%d, %hs, 退出原因：动画实例无效"),
			GFrameCounter, __FUNCTION__);
		return false;
	}
	// Get movement parameters
	FGameplayTag CurrentGait;
	EAngleDirection theMoveFootDirection;
	ECardinalDirection theMoveDirection;
	EInputDirection theInputDirection;
	GetMovementParameters(InMovementComp, InStatus, CurrentGait,
		theMoveFootDirection, theMoveDirection, theInputDirection);

	// Get jump params
	float StartPosition = 0.f;
	const FLocomotionParams* theJumpParams = GetJumpParams(InStatus, StartPosition);

	if (theJumpParams)
	{
		//怪物有些跳跃落地动画都是一个，只切换状态，不切换动画，还能减少compare pose的消耗
		if (FAnimMontageInstance* ActiveMontageInstance1 = UVMM_MontageLibrary::GetMontageInstance(
			AnimInstance,
			theJumpParams->Asset,
			true
		))
		{
			ActivatedInputDirection = theInputDirection;
			SetLocomotionStatus(InStatus);
			return true;
		}
	}

	// Handle special jump status transitions
	/*if (HandleSpecialJumpTransitions(InMovementComp, InStatus))
	{
		return true;
	}*/

	// Setup and play montage
	const bool bSuccess = SetupAndPlayJumpMontage(InStatus, theJumpParams, theInputDirection, StartPosition);

#if ENABLE_VISUAL_LOG
	UE_VLOG_UELOG(InMovementComp->GetCharacterOwner(), LogVMM_JUMP, Verbose, TEXT("%llu, %s -> %hs, [运动状态] %s,  [播放蒙太奇] %s,  [角度方向] %s,  [输入方向] %s ,[移动模式] %s"),
		GFrameCounter,
		*UVMM_Library::PrintDirectCaller(),
		__FUNCTION__,
		*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
		*GetNameSafe(JumpMontage),
		*UEnum::GetDisplayValueAsText(theMoveDirection).ToString(),
		*UEnum::GetDisplayValueAsText(theInputDirection).ToString(),
		*UEnum::GetDisplayValueAsText(InMovementComp->MovementMode).ToString()

	);
#endif
	if (bSuccess)
	{
		HandleJumpStatusEffects(InMovementComp, InStatus);

		// @muchen
		// 放到这里
		if (HandlePivotAnimation(InMovementComp, GetLocomotionStatus()))
		{
			return false;
		}
	}
	else
	{
		JumpMontage = nullptr;
		if (InStatus == ELocomotionStatus::JUMPLAND || InStatus == ELocomotionStatus::JUMPMOBILELAND)
		{
			SetLocomotionStatus(ELocomotionStatus::IDLEBREAKS);
		}
	}


	return bSuccess;
}

FChooserFilterParameters UVMM_GameplayAbility_AILocomotion::GetChooserFilterParameters(ELocomotionStatus InLocomotionStatus, FChooserFootPositionSelection InFootPositionSelection)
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
	// Get Foot Index
	int32 FootIndex = 0;
	if (InFootPositionSelection.bIsAssignPostion)
	{
		FootIndex = InFootPositionSelection.FootIndex;
	}
	else
	{
		FootIndex = GetFootPosition();
	}

	{
		switch (InLocomotionStatus)
		{
		case ELocomotionStatus::START:
			FootIndex = GetStartMontageFootIndex();
			break;

		case ELocomotionStatus::PIVOT:
			break;

		case ELocomotionStatus::STOP:
			break;

		case ELocomotionStatus::GAITTRANSITION:
			break;

		case ELocomotionStatus::JUMPSTART:
			break;

		case ELocomotionStatus::JUMPMOBILELAND:
			LandingType = MovementComp->DetermineLandingType();
			break;

		case ELocomotionStatus::JUMPLAND:
		{
			LandingType = MovementComp->DetermineLandingType();
			break;
		}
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
			if (GetLocomotionStatus() == ELocomotionStatus::JUMPLAND && JumpLandGait != FGameplayTag::EmptyTag)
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
			// For: Stop
			AngleDirection = MovementComp->LastMovementDirection;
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
		if (GetLocomotionStatus() == ELocomotionStatus::START)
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
	OutChooserFilterParameters.InjuredSeveredLimb = InjuredSeveredLimbTags;
	OutChooserFilterParameters.Owner = AvatarCharacter;
	OutChooserFilterParameters.LandingType = LandingType;
	OutChooserFilterParameters.FocalAngle = FocalAngle;
	// return Result
	return OutChooserFilterParameters;
}

void UVMM_GameplayAbility_AILocomotion::OnBlockInputModeChangedEventCallback(const FGameplayTag InTag, int32 InTagCount)
{
	if (UNeonCharacterMovementComponentBase* theMovementComp = Cast<UNeonCharacterMovementComponentBase>(GetCurrentActorInfo()->MovementComponent.Get()))
	{
		theMovementComp->MovementDirection = EAngleDirection::MAX;
	}

}

void UVMM_GameplayAbility_AILocomotion::RegisterBlockInputModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC)
{
	if (!InAbilityComponent || !InCMC)
	{
		return;
	}

	// Cache Character
	ANeonCharacterBase* CharacterBase = InCMC->CharacterBase;
	if (!CharacterBase)
	{
		return;
	}

	// Get Rotation Tags
	const TArray<FGameplayTag>& BlockInputTags = ActivationBlockedTags.GetGameplayTagArray();
	if (ActivationBlockedTags.IsEmpty())
	{
		return;
	}

	// Check And Remove
	for (const auto& TagHandlePair : RegisteredGameplayTagsEventHandles)
	{
		if (BlockInputTags.Contains(TagHandlePair.Key))
		{
			InAbilityComponent->RegisterGameplayTagEvent(TagHandlePair.Key).Remove(TagHandlePair.Value);
		}
	}

	// Register New Delegate
	for (const FGameplayTag& BlockInputTag : BlockInputTags)
	{
		// check is valid
		if (!BlockInputTag.IsValid())
		{
			continue;
		}

		// Bidn Delegate
		FOnGameplayEffectTagCountChanged::FDelegate BlockInputDelegate;
		BlockInputDelegate.BindUObject(this, &ThisClass::OnBlockInputModeChangedEventCallback);
		// Register And Add Delegate Handle
		FDelegateHandle BlockInputDelegateHandle = InAbilityComponent->RegisterGameplayTagEvent(BlockInputTag).Add(BlockInputDelegate);

		// 检查句柄有效性
		if (BlockInputDelegateHandle.IsValid())
		{
			RegisteredGameplayTagsEventHandles.Add(BlockInputTag, BlockInputDelegateHandle);
		}
	}
}

void UVMM_GameplayAbility_AILocomotion::UnRegisterBlockInputModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC)
{
	// Check
	if (!InAbilityComponent || !InCMC)
	{
		UE_LOG(LogVMM_MOVING, Error, TEXT("UVMM_GameplayAbility_Locomotion::UnRegisterBlockInputModeChangedEvent: InAbilityComponent或InCMC为空"));
		return;
	}

	// Get Rotation Tags
	const TArray<FGameplayTag>& BlockInputTags = ActivationBlockedTags.GetGameplayTagArray();

	// UnRegister Delegate
	for (const FGameplayTag& BlockInputTag : BlockInputTags)
	{
		// Check 
		if (!BlockInputTag.IsValid())
		{
			NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("UVMM_GameplayAbility_Locomotion::UnRegisterBlockInputChangedEvent: 无效的情绪标签"));
			continue;
		}

		// Fidn Hanlde
		FDelegateHandle* HandlePtr = RegisteredGameplayTagsEventHandles.Find(BlockInputTag);
		if (!HandlePtr || !HandlePtr->IsValid())
		{
			NEON_UE_LOG(this, LogNeonVMM, Warning, TEXT("UVMM_GameplayAbility_Locomotion::UnRegisterBlockInputChangedEvent: 标签 %s 没有有效句柄"), *BlockInputTag.ToString());
			continue;
		}

		// Ex Unregister
		InAbilityComponent->UnregisterGameplayTagEvent(*HandlePtr, BlockInputTag, EGameplayTagEventType::NewOrRemoved);

		// Remove Handle
		RegisteredGameplayTagsEventHandles.Remove(BlockInputTag);
	}
}

float UVMM_GameplayAbility_AILocomotion::GetAcceptableRadius(bool bIsMaxDist)

{
	// --------------------------
	// 1. 核心组件与数据校验
	// --------------------------

	// Get and validate animation instance 
	// 获取并验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (AnimInstance == nullptr)
	{
		UE_LOG(LogVMM_STOP, Verbose, TEXT("%d, %hs, 警告：动画实例无效，无法触发停止"),
			GFrameCounter, __FUNCTION__);
		return -1.f;
	}

	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		UE_LOG(LogVMM_STOP, Verbose, TEXT("%d, %hs, 退出原因：角色实例无效（转换为ANeonCharacterBase失败）"),
			GFrameCounter, __FUNCTION__);
		return false;
	}

	// Get and validate Neon movement component (provides input/playback state)
	// 获取并验证Neon运动组件
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!MovementComp)
	{
		UE_LOG(LogVMM_STOP, Verbose, TEXT("%d, %hs, 退出原因：Neon角色运动组件无效"),
			GFrameCounter, __FUNCTION__);
		return false;
	}

	// Validate locomotion DA data (core config for stop parameters)
	// 验证运动DA数据
	if (LocomotionData == nullptr)
	{
		UE_LOG(LogVMM_STOP, Verbose, TEXT("%d, %hs, 退出原因：运动数据（LocomotionData）无效"),
			GFrameCounter, __FUNCTION__);
		return -1.f;
	}

	// Check if DA config allows stop step (configurable in DA)
	// 检查DA配置是否允许停止动作（在DA中配置）
	if (!LocomotionData->CanResponseStopStep())
	{
		UE_LOG(LogVMM_STOP, Verbose, TEXT("%d, %hs, 退出原因：DA配置不允许停止（CanResponseStopStep返回false）"),
			GFrameCounter, __FUNCTION__);
		return -1.f;
	}

	// --------------------------
	// 2. 停步参数计算和验证
	// --------------------------

	// Base stop parameters (no specific foot selection)
	// 基础停止参数（不指定特定脚部）


		FChooserFilterParameters ChooserFilterParams_Stop = GetChooserFilterParameters(ELocomotionStatus::STOP, FChooserFootPositionSelection());
		ChooserFilterParams_Stop.InputDirection = MovementComp->InputDirection;//没辙，这个是有可能每帧获取的，需要使用当前的输入方向，而非上次的
		ChooserFilterParams_Stop.AngleDirection = MovementComp->MovementDirection;
		const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Stop);

		// Optimal playback position obtained from pose comparison (initialized to 0.f)
		// 从姿态对比中获取的最优播放位置（初始化为0.f
		// Validate final stop parameters (must have valid animation asset)
		// 验证最终停止参数（必须包含有效的动画资源）
		if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG_UELOG(AvatarCharacter, LogVMM_STOP, Verbose, TEXT("%llu,  %hs, 警告：停步参数无效, [运动状态] %s, [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "),
				GFrameCounter,
				__FUNCTION__,
				*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
				*ChooserFilterParams_Stop.RotationMode.ToString(),
				*ChooserFilterParams_Stop.Stance.ToString(),
				*UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.AngleDirection).ToString(),
				*UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.InputDirection).ToString()
			);
#endif
			return 0.f;
		}
		float theSearchPosition = 0.f;
		const UAnimSequence* FollowAnimSequence = Cast<UAnimSequence>(theLocomotionParams->GetAsset());
		FAnimMontageInstance* LeaderMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, GetLocomotionMontage());
		if (LeaderMontageInstance && !bIsMaxDist)
		{
			// --------------------------
			// 5. 可接受半径计算
			// --------------------------
			const UAnimSequence* LeaderAnimSequence = nullptr;
			float theLeaderMontagePosition = LeaderMontageInstance->GetPosition();
			{
				const int32 theMontageSectionIndex = LeaderMontageInstance->Montage->GetSectionIndexFromPosition(theLeaderMontagePosition);
				if (theMontageSectionIndex == INDEX_NONE)
				{
					return 0.f;
				}

				FCompositeSection& theCompositeSection = LeaderMontageInstance->Montage->GetAnimCompositeSection(theMontageSectionIndex);
				LeaderAnimSequence = Cast<UAnimSequence>(theCompositeSection.GetLinkedSequence());
				//@FZJ:要乘以源动画的rate scale，否则时长不对。
				theLeaderMontagePosition *= LeaderAnimSequence->RateScale;
			}

			TArray<FFloatRange> SearchRange;
			SearchRange.Add(FFloatRange(0.f, LeaderAnimSequence->GetPlayLength()));
			theSearchPosition = UVMM_PoseSearchLibrary::ComparePosesAsAnimSequence(LeaderAnimSequence, theLeaderMontagePosition, FollowAnimSequence, SearchRange,LocomotionData->PoseSearchBones ,LocomotionData->bUseComponentPoseSearchBones);
		}
		FAnimExtractContext ExtractContext;
		ExtractContext.CurrentTime = FollowAnimSequence->GetPlayLength();
		ExtractContext.bExtractRootMotion = false;
		float MaxDist = FollowAnimSequence->EvaluateCurveData(TEXT("ForwardMovement"), ExtractContext);
		const float theStartPosition = FMath::Max(theLocomotionParams->StartPosition, theSearchPosition);		// 计算最终起始位置：取默认起始位置与最优搜索位置的最大值
		float NowDist = 0;
		if (!bIsMaxDist)
		{
			ExtractContext.CurrentTime = theStartPosition;
			NowDist = FollowAnimSequence->EvaluateCurveData(TEXT("ForwardMovement"), ExtractContext);
		}
		float StopDistRes = MaxDist - NowDist;
		//const FTransform MotionTransform = UMotionWarpingUtilities::ExtractRootMotionFromAnimation(FollowAnimSequence, theStartPosition, FollowAnimSequence->GetPlayLength());	// 从停步动画中提取根运动（起始位置到动画结束）
		//const float MotionDist = MotionTransform.GetTranslation().Size();	// 计算根运动平移大小（根运动的移动距离）
		////const float BlendingVelocitySize= MovementComp->Velocity.Size() * theLocomotionParams->BlendIn.GetBlendTime();	// 计算混合运动大小（速度 × 混入时间 = 混合期间的移动距离）
		//float StopDistRes = MotionDist;// @FZJ:因为感觉不需要加速度的时间，所以注释了。本来：可接受半径 = 根运动大小 + 混合运动大小（停步总移动距离）
#if ENABLE_VISUAL_LOG
		UE_VLOG_UELOG(AvatarCharacter, LogVMM_STOP, VeryVerbose, TEXT("%llu,  %hs,StopAsset:%s,StartPosition：%f,MaxDist:%f,NowDist:%f,AcceptableRadius:%f"),
			GFrameCounter,
			__FUNCTION__,
			*FollowAnimSequence->GetName(),
			theStartPosition,
			MaxDist,
			NowDist,
			StopDistRes
		);
#endif
		return StopDistRes;		
}

void UVMM_GameplayAbility_AILocomotion::TryEnterRelaxed()
{

}
