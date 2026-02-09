#include "RootMotion/AI/VMM_GameplayAbility_AI_Locomotion_Start.h"
#include "RootMotion/VMM_Library.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "RootMotion/VMM_PoseSearchLibrary.h"
#include "RootMotion/VMM_CurveLibrary.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Controller.h"
#include "AIController.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "AI/Component/NeonAIPathFollowingComponent.h"
#include "MotionWarpingComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Components/SkeletalMeshComponent.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Chooser.h"
#include "VMM_GameplayAbility_AI_Locomotion_Moving.h"
#include "VMM_GameplayAbility_AI_Locomotion_Stop.h"
#include "TimerManager.h"

UVMM_GameplayAbility_AI_Locomotion_Start::UVMM_GameplayAbility_AI_Locomotion_Start(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	LocomotionStatus = ELocomotionStatus::START;
	bRetriggerInstancedAbility = true;//只要方向改变，Start可以反复激活
}

void UVMM_GameplayAbility_AI_Locomotion_Start::OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted)
{
	/*if (InMontage != GetAbilityLocomotionMontage())
	{
		return;
	}*/
	// 保持与其他实现一致的 blending 标志
	bIsBlendingOut = true;
	ON_SCOPE_EXIT
	{
		bIsBlendingOut = false;
	};

	// 获取核心对象
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		// 无角色则安全结束能力
		EndStateAbilityFailed();
		return;
	}

	UNeonAICharacterMovementComponent* theMovementComp = GetAICharacterMovementCompSafe();
	if (!theMovementComp)
	{
		EndStateAbilityFailed();
		return;
	}

	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo_Safe();
	if (!theAnimInstance)
	{
		EndStateAbilityFailed();
		return;
	}

#if ENABLE_VISUAL_LOG
	UE_VLOG(AvatarCharacter, LogVMM_START, Verbose, TEXT("%d, %hs, 起步blendout,是否打断：%d,是否有输入:%d"),
		GFrameCounter, __FUNCTION__, bInterrupted, theMovementComp->HasValidPlayerInput());
#endif

	OnMontageBlendOutTransition(InMontage, bInterrupted);
	// 不管打不打断，start都会结束 — 延迟一帧触发以避免与动画回调/当前帧流程冲突
	//if (AvatarCharacter->GetWorld())
	//{
	//	FTimerDelegate TimerDel = FTimerDelegate::CreateUObject(this, &ThisClass::OnMontageBlendOutTransition, InMontage, bInterrupted);
	//	// 使用 0.0f 延迟，将任务安排到下一次 TimerManager 更新（通常为下一帧）
	//	AvatarCharacter->GetWorld()->GetTimerManager().SetTimerForNextTick(TimerDel);
	//}
	//else
	//{
	//	EndStateAbilityFailed();
	//}

}
void UVMM_GameplayAbility_AI_Locomotion_Start::OnMontageBlendOutTransition(UAnimMontage* InMontage, bool bInterrupted)
{

	UNeonAICharacterMovementComponent* theMovementComp = GetAICharacterMovementCompSafe();
	if (!theMovementComp)
	{
		EndStateAbilityFailed();
		return;
	}
	EndStateAbilitySuccessfully();
	// 不打断自动进loop，否则走打断逻辑
	if (!bInterrupted)
	{
		// 若存在有效输入，尝试进入 Loop（移动）状态
		if (theMovementComp->HasValidPlayerInput())
		{
			// 尝试激活 Loop 能力（使用 ASC 直接按能力类激活）
			if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo_Safe())
			{
				if (ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Moving_Tag())))
				{

				}
			}
		}
		else
		{
			if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo_Safe())
			{
				if (ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Stop_Tag())))
				{

				}
				//ASC->TryActivateAbilityByClass(UVMM_GameplayAbility_AI_Locomotion_Stop::StaticClass());
			}
		}

		// Start 能力在处理完过渡后应结束自身（保留原行为：Start 是一个短期能力）
	}
	else
	{
		//被打断的处理
	}
}
void UVMM_GameplayAbility_AI_Locomotion_Start::OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus)
{
	//Super::OnAnimSkillMontageBlendOutEvent(InMontage, bInterrupted, InStaus);
	//OnMontageBlendOut(InMontage,bInterrupted);
}

void UVMM_GameplayAbility_AI_Locomotion_Start::ActivateAbility(const FGameplayAbilitySpecHandle InHandle,
	const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo,
	const FGameplayEventData* InTriggerEventData)
{
	Super::ActivateAbility(InHandle, InActorInfo, InActivationInfo, InTriggerEventData);

	UVMM_AnimInstance* AnimInstance = GetAnimInstanceFromActorInfo_Safe();;
	if (!AnimInstance)
	{
		EndStateAbilityFailed();
		return;
	}

	const UVMM_LocomotionData* LocomotionData = AnimInstance->GetLocomotionData();
	if (!LocomotionData || !LocomotionData->CanUseChooserTableLocomotionData())
	{
		EndStateAbilityFailed();
		return;
	}

	UNeonCharacterMovementComponentBase* MovementComp = GetAICharacterMovementCompSafe();
	if (!MovementComp)
	{
		EndStateAbilityFailed();
		return;
	}

	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		EndStateAbilityFailed();
		return;
	}
	FChooserFilterParameters ChooserFilterParams = GetChooserFilterParameters(FChooserFootPositionSelection());
	if (LocomotionData->bEnableSplineMove)
	{
		//如果是spline move 强行使用向前的动画
		ChooserFilterParams.AngleDirection = EAngleDirection::ForwardLF;
		ChooserFilterParams.FocalAngle = 0.f;
	}
	// Evaluate params via chooser
	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams);
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{
		EndStateAbilityFailed();
		return;
	}

	// Determine start position via pose search against last montage if possible
	float theStartPosition = theLocomotionParams->StartPosition;	// 从DA配置获取的起始位置
	const UAnimSequence* FollowAnimSequence = Cast<UAnimSequence>(theLocomotionParams->GetAsset());
	FAnimMontageInstance* LeaderMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, GetLastLocomotionMontage());
	if (LeaderMontageInstance)
	{
		const UAnimSequence* LeaderAnimSequence = nullptr;
		float theLeaderMontagePosition = LeaderMontageInstance->GetPosition();
		{
			const int32 theMontageSectionIndex = LeaderMontageInstance->Montage->GetSectionIndexFromPosition(theLeaderMontagePosition);
			if (theMontageSectionIndex == INDEX_NONE)
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG(AvatarCharacter, LogVMM_START, Verbose, TEXT("%d, %hs, 退出原因：当前Montage没有Section？"),
					GFrameCounter, __FUNCTION__);
#endif
				EndStateAbilityFailed();
				return;
			}

			FCompositeSection& theCompositeSection = LeaderMontageInstance->Montage->GetAnimCompositeSection(theMontageSectionIndex);
			LeaderAnimSequence = Cast<UAnimSequence>(theCompositeSection.GetLinkedSequence());
			//@FZJ:要乘以源动画的rate scale，否则时长不对。
			theLeaderMontagePosition *= LeaderAnimSequence->RateScale;
		}

		TArray<FFloatRange> EmptySearchRanges;
		theStartPosition = UVMM_PoseSearchLibrary::ComparePosesAsAnimSequence(LeaderAnimSequence, theLeaderMontagePosition, FollowAnimSequence, EmptySearchRanges, LocomotionData->PoseSearchBones, LocomotionData->bUseComponentPoseSearchBones);
	}
	// --------------------------
	// Prepare montage playback
	// --------------------------

	// Create skill parameter group (associate locomotion data with params index)
	// 创建技能参数组（关联运动数据与参数索引）
	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, theLocomotionParams->Index);

	// Get playback settings from locomotion params
	// 从运动参数获取播放设置
	float thePlayRate = theLocomotionParams->PlayRate;				// 从DA配置获取的播放速率

	// --------------------------
	// Optional: Adjust start position (commented out, reserved for future use)
	// 可选：调整起始位置（已注释，为未来使用预留）
	// --------------------------
#if 0
	// Adjust start position for continuous forward input (avoid animation repetition)
	// 为连续向前输入调整起始位置（避免动画重复）
	if (theMovementComp->InputDirection == EInputDirection::Forward && ActivatedInputDirection == EInputDirection::Forward)
	{
		// Match previous start direction (forward-left/right) to avoid foot conflict
		// 匹配上一次起步方向（前左/前右）以避免脚部冲突
		if (InFaceDirection == StartMontageDirection && (InFaceDirection == EAngleDirection::ForwardLF || InFaceDirection == EAngleDirection::ForwardRF))
		{
			// If last montage is still early (<0.4s), offset start position to avoid overlap
			// 若上一次蒙太奇仍处于早期（<0.4秒），偏移起始位置以避免重叠
			if (LastMontageInstance && LastMontageInstance->GetPosition() < 0.4f)
			{
				theStartPosition = FMath::Max(theStartPosition, LastMontageInstance->GetPosition() + 0.2f);
			}
		}
	}
#endif

	// Note: Forced to true (original condition: LocomotionStatus == START)
	// 注：当前强制清理（原始条件为“当前运动状态是起步”）
	//if (true/*LocomotionStatus == ELocomotionStatus::START*/)
	//{
	//	// Clear existing bind events for start montage (prevent duplicate callbacks)
	//	// 清理起步蒙太奇已有的绑定事件（防止重复回调）
	//	UVMM_MontageLibrary::ClearMontageBindEvent(AnimInstance, GetLocomotionMontage());//@TODO:先注释掉，为什么要清除回调？
	//}

	//UE_LOG(LogVMM_START, Verbose, TEXT("UVMM_GameplayAbility_Locomotion::ResponseMovementStart-Begin: %d"), GFrameCounter);



	// Add motion warping target to ensure start animation aligns with desired direction
	// 添加运动扭曲目标，确保起步动画与期望方向对齐
	if (!LocomotionData->bEnableSplineMove)
	{
		if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
		{
			FMotionWarpingTarget WarpingTarget;
			WarpingTarget.Name = LOCOMOTION_WARPTARGET_NAME;								// 必须与动画通知中的目标名一致
			WarpingTarget.Location = AvatarCharacter->GetActorLocation();	// 使用角色当前位置
			WarpingTarget.Rotation = GetDesiredInputRotation();
			if (LocomotionData->bCalcRootmotionOnStartMotionWarping && ChooserFilterParams.FocalAngle > 112.5f)
			{
				if (AAIController* AIController = Cast<AAIController>(AvatarCharacter->GetController()))
				{
					//小于一定距离不大角度轴向起步，而是使用原地转身
					if (FVector::DistSquared2D(AIController->GetFocalPoint(), AvatarCharacter->GetActorLocation()) < FMath::Square(LocomotionData->BigAngleRunStartMinDistance))
					{
						EndStateAbilityFailed();
						return;
					}

					if (const FAnimNotifyEvent* AnimEvent = UVMM_Library::FindFirstWarpingWindowForWarpTarget(FollowAnimSequence, LOCOMOTION_WARPTARGET_NAME))
					{
						const FTransform MotionTransform = UMotionWarpingUtilities::ExtractRootMotionFromAnimation(FollowAnimSequence, theStartPosition, AnimEvent->GetEndTriggerTime());	// 动画中提取根运动（起始位置到动画结束）
						// 2. 将本地根运动转换为世界空间变换
						FTransform WorldRootMotion = AvatarCharacter->GetMesh()->ConvertLocalRootMotionToWorld(MotionTransform);
						FTransform CurrentTransform = AvatarCharacter->GetMesh()->GetComponentTransform();
						//FTransform FinalTransform = ;MotionTransform * CurrentTransform;
						/*FVector WorldDelta =
							CurrentTransform.TransformVector(
								MotionTransform.GetTranslation()
							);*/
							//FTransform AnimTransform = UMotionWarpingUtilities::CalculateRootTransformRelativeToWarpPointAtTime(*AvatarCharacter, theLocomotionParams->GetAsset(), theLocomotionParams->GetAsset()->GetPlayLength(),TEXT("root"));
						FVector PredictLocation = AvatarCharacter->GetActorLocation() + WorldRootMotion.GetLocation();//FinalTransform.GetLocation();//AvatarCharacter->GetActorLocation() + WorldDelta;//CurrentTransform.TransformPosition(MotionTransform.GetLocation());
						const FVector DesPathDestination = AIController->GetPathFollowingComponent()->GetPathDestination();
						FRotator DesiredRotation = (DesPathDestination - PredictLocation).Rotation();
						WarpingTarget.Rotation.Yaw = DesiredRotation.Yaw;				// 扭曲至期望输入旋转

#if ENABLE_VISUAL_LOG
						UE_VLOG_ARROW(AnimInstance, LogVMM_START,
							Verbose,
							PredictLocation,
							DesPathDestination,
							FColor::Red, TEXT("PredictLocation:WorldDelta:%s,Rotation:%s"),
							*WorldRootMotion.ToString(),
							*WarpingTarget.Rotation.ToString());
#endif
					}
				}
			}
			/*else
			{
				WarpingTarget.Rotation = GetDesiredInputRotation();
			}*/

			TargetStartRotation = WarpingTarget.Rotation;					// 缓存目标旋转供后续验证

			//UKismetSystemLibrary::DrawDebugArrow(this, WarpingTarget.Location, WarpingTarget.Location + WarpingTarget.Rotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 5.f, 2.f);
#if ENABLE_VISUAL_LOG
			UE_VLOG_ARROW(AnimInstance, LogVMM_START,
				Verbose,
				AvatarCharacter->GetActorLocation(),
				AvatarCharacter->GetActorLocation() + WarpingTarget.Rotation.Vector() * 1000.f,
				FColor::Yellow, TEXT("MoveStartDirection"));
#endif
			WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);			// 更新运动扭曲目标
		}
	}



	// Play the skill params
// 创建起步蒙太奇
	UAnimMontage* PlayMontage = nullptr;
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::START, theSkillParamsGroup, PlayMontage, thePlayRate, theStartPosition);

	// If montage play fails, reset trajectory status and return
	// 若蒙太奇播放失败，重置轨迹状态并返回
	if (MontageLocalID == INDEX_NONE)
	{
#if ENABLE_VISUAL_LOG
		UE_VLOG(AvatarCharacter, LogVMM_START, Verbose, TEXT("%d, %hs, 退出原因：播放起步蒙太奇失败，本地ID %d无效"),
			GFrameCounter, __FUNCTION__, MontageLocalID);
#endif
		// Reset invalid trajectory state to avoid residual effects
		EndStateAbilityFailed();
		// 重置无效的轨迹状态以避免残留影响
		return;
	}
	// Cache start related fields (mimic original behavior)
	StartFootIndex = StartFootIndex; // keep previous or default
	StartMontageDirection = ChooserFilterParams.AngleDirection;
	ActivatedInputDirection = MovementComp->InputDirection;
	StartMontageTime = UGameplayStatics::GetTimeSeconds(this);
	StartSkillParamsGroup = theSkillParamsGroup;
	SetLocomotionMontage(PlayMontage, MontageLocalID);
	// Set locomotion status in anim instance
#if ENABLE_VISUAL_LOG
	UE_VLOG(AvatarCharacter, LogVMM_START, Verbose, TEXT("%llu,  %s->%hs, 响应并播放起步动画成功, [上个状态] %s, [CHT]: %s, [播放蒙太奇] %s,  [起步位置] %f,  [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s  "),
		GFrameCounter,
		*UVMM_Library::PrintDirectCaller(),
		__FUNCTION__,
		*UEnum::GetDisplayValueAsText(GetOwnerLocomotionStatus()).ToString(),
		*LocomotionData->AnimationChooser->GetName(),
		*GetNameSafe(PlayMontage),
		theStartPosition,
		*ChooserFilterParams.RotationMode.ToString(),
		*ChooserFilterParams.Stance.ToString(),
		*UEnum::GetDisplayValueAsText(ChooserFilterParams.AngleDirection).ToString(),
		*UEnum::GetDisplayValueAsText(ChooserFilterParams.InputDirection).ToString()
	);
#endif
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("起步播放动画成功"));
	SetOwnerLocomotionStatus();
	// Optionally lock rotation input if theLocomotionParams has animation rotation (preserve original commented code)
	//if (theLocomotionParams->HasRotation())
	//{
	//	if (theMovementComp)
	//	{
	//		theMovementComp->SetIgnoreRotationInput(true);
	//	}
	//}

	// Keep ability active until blend-out triggers EndStateAbilitySuccessfully via base callbacks
	// (Start ability won't call EndStateAbilitySuccessfully here)
}