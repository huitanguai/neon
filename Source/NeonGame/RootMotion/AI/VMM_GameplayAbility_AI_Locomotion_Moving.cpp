#include "RootMotion/AI/VMM_GameplayAbility_AI_Locomotion_Moving.h"
#include "RootMotion/VMM_Library.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "RootMotion/VMM_PoseSearchLibrary.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "MotionWarpingComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Components/SkeletalMeshComponent.h"
#include "VisualLogger/VisualLogger.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "RootMotion/VMM_CharacterMovementComponent.h"
#include "RootMotion/VMM_CurveLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "RootMotion/VMM_Character.h"
#include "AbilitySystemComponent.h"
#include "LyraGameplayTags.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RootMotionModifier.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Animation/NeonAnimInstance.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonLogSetting.h"
#include "VMM_GameplayAbility_AI_Locomotion_Stop.h"

UVMM_GameplayAbility_AI_Locomotion_Moving::UVMM_GameplayAbility_AI_Locomotion_Moving(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	LocomotionStatus = ELocomotionStatus::MOVING;
	bRetriggerInstancedAbility = true;//只要方向改变，moving可以反复激活
}

bool UVMM_GameplayAbility_AI_Locomotion_Moving::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle,ActorInfo,SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	/*if (!CanResponseChangeMoving())
	{
		return false;
	}*/

	return true;
}



void UVMM_GameplayAbility_AI_Locomotion_Moving::ActivateAbility(const FGameplayAbilitySpecHandle InHandle,
	const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo,
	const FGameplayEventData* InTriggerEventData)
{
	Super::ActivateAbility(InHandle, InActorInfo, InActivationInfo, InTriggerEventData);
	//if (UAbilitySystemComponent* AbilityComponent = InActorInfo->AbilitySystemComponent.Get())
	//{
	//	UNeonCharacterMovementComponentBase* theMovementComp = Cast<UNeonCharacterMovementComponentBase>(InActorInfo->MovementComponent.Get());
	//	//RegisterEmotionChangedEvent(AbilityComponent, theMovementComp);
	//}

	ResponseMovementLoop();
}

void UVMM_GameplayAbility_AI_Locomotion_Moving::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	
	/*if (UAbilitySystemComponent* AbilityComponent = ActorInfo->AbilitySystemComponent.Get())
	{
		UNeonCharacterMovementComponentBase* theMovementComp = Cast<UNeonCharacterMovementComponentBase>(ActorInfo->MovementComponent.Get());
		UnRegisterEmotionChangedEvent(AbilityComponent, theMovementComp);
	}*/
}


void UVMM_GameplayAbility_AI_Locomotion_Moving::ResponseMovementLoop()
{
	// Basic validation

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

	UNeonAICharacterMovementComponent* MovementComp = GetAICharacterMovementCompSafe();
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
	// --------------------------
	// 2. Locomotion Parameters Calculation
	// --------------------------
//#if ENABLE_VISUAL_LOG
//	UE_VLOG(AvatarCharacter, LogVMM_MOVING, Verbose, TEXT("%d, %hs, MOVING开始"),
//		GFrameCounter, __FUNCTION__);
//#endif
	// 获取当前步态与方向，替代原函数参数
	const FGameplayTag CurrentGait = MovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	const ECardinalDirection MoveDirection = MovementComp->GetAdjustMovementCardinalDirection();

	// Create filter parameters for MOVING status (empty foot position selection by default)
	FChooserFilterParameters ChooserFilterParams = GetChooserFilterParameters(FChooserFootPositionSelection());
	// Evaluate final locomotion parameters via AnimationChooser
	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams);

	// Validate evaluated locomotion parameters (checks required curves/settings)
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{
#if ENABLE_VISUAL_LOG
		UE_VLOG(AvatarCharacter, LogVMM_MOVING, Verbose, TEXT("%d, %hs, 退出原因：移动参数无效！步态：%s，方向：%s "),
			GFrameCounter, __FUNCTION__,
			*CurrentGait.GetTagName().ToString(),
			*UVMM_Library::GetCardinalDirectionString(MoveDirection));
#endif
		EndStateAbilityFailed();
		return;
	}

//	// Check if movement state change is allowed (e.g., cooldown, transition rules)
//	if (!CanResponseChangeMoving(LocomotionData, theLocomotionParams))
//	{
//#if ENABLE_VISUAL_LOG
//		UE_VLOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("%d, %hs, 退出原因：不满足移动状态变更条件 "),
//			GFrameCounter, __FUNCTION__);
//#endif
//		EndStateAbilitySuccessfully();
//		return;
//	}

	// --------------------------
	// 4. Montage Initialization
	// --------------------------

	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, theLocomotionParams->Index);
	float PlayRate = theLocomotionParams->PlayRate;
	float StartPosition = theLocomotionParams->StartPosition;

	UAnimMontage* PlayMontage = UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(AnimInstance, theLocomotionParams);

	// --------------------------
	// 5. Pose Matching (Smooth Transition)
	// --------------------------
	const TArray<ELocomotionStatus> SupportPoseSearchStatuses = {
		ELocomotionStatus::START,
		ELocomotionStatus::MOVING,
		ELocomotionStatus::PIVOT,
		ELocomotionStatus::CIRCLE,
		ELocomotionStatus::GAITTRANSITION,
		ELocomotionStatus::JUMPMOBILELAND
	};

	if (SupportPoseSearchStatuses.Contains(GetOwnerLocomotionStatus()))
	{
		if (UAnimMontage* LastMontage = GetLastLocomotionMontage())
		{
			{
				const FLocomotionParams* LastLocomotionParams = nullptr;

				if (bIsBlendingOut)
				{
					UVMM_MontageLibrary::MatchingMontageBlendRemainingTime(AnimInstance, LastMontage, PlayMontage);
				}

				const float LastPosition = UVMM_MontageLibrary::GetMontagePlayPosition(GetAnimInstanceFromActorInfo_Safe(), LastMontage, false);

				if (theLocomotionParams->SyncGroup.GroupName != NAME_None && LastLocomotionParams && LastLocomotionParams->SyncGroup.GroupName == theLocomotionParams->SyncGroup.GroupName)
				{
					StartPosition = LastPosition;
				}
				else if (FAnimMontageInstance* LastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, LastMontage))
				{
					TArray<FFloatRange> EmptySearchRanges;
					if (!theLocomotionParams->bLooping)
					{
						EmptySearchRanges = theLocomotionParams->SearchRanges;
					}
					StartPosition = UVMM_PoseSearchLibrary::ComparePosesAsMontageInstance(AnimInstance, LastMontageInstance, PlayMontage, LocomotionData->PoseSearchBones, EmptySearchRanges, LocomotionData->bUseComponentPoseSearchBones);
				}

//#if ENABLE_VISUAL_LOG
//				UE_VLOG(AvatarCharacter, LogVMM_MOVING, Verbose, TEXT("%d, %hs, 姿态匹配结果：上一个蒙太奇=%s, 播放位置=%.2f, 当前蒙太奇=%s, 起始位置=%.2f"),
//					GFrameCounter, __FUNCTION__,
//					*LastMontage->GetName(),
//					LastPosition,
//					*PlayMontage->GetName(),
//					StartPosition);
//#endif
			}
		}
	}

	/*if (GetOwnerLocomotionStatus() == ELocomotionStatus::CIRCLE)
	{
		if (PlayMontage)
		{
			PlayMontage->BlendIn.SetBlendTime(0.2f);
		}
	}*/

	// --------------------------
	// 6. Montage Playback & State Update
	// --------------------------

	UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo_Safe(), GetLastLocomotionMontage());

	UE_LOG(LogNeonVMM, Verbose, TEXT("UVMM_GameplayAbility_Locomotion::ResponseMovementLoop-Begin: %d"), GFrameCounter);

	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::MOVING, theSkillParamsGroup, PlayMontage, PlayRate, StartPosition);
	if (MontageLocalID == INDEX_NONE)
	{
#if ENABLE_VISUAL_LOG
		UE_VLOG(AvatarCharacter, LogVMM_MOVING, Verbose, TEXT("%d, %hs,  退出原因：移动蒙太奇播放失败"),
			GFrameCounter, __FUNCTION__);
#endif
		EndStateAbilityFailed();
		return;
	}

	UE_LOG(LogNeonVMM, Verbose, TEXT("UVMM_GameplayAbility_Locomotion::ResponseMovementLoop-End: %d, Montage: %s")
		, GFrameCounter, *GetNameSafe(PlayMontage));


	SetLocomotionMontage(PlayMontage, MontageLocalID);

#if ENABLE_VISUAL_LOG
	UE_VLOG(AvatarCharacter, LogVMM_MOVING, Verbose, TEXT("%llu,  %s->%hs, 响应并播放移动循环动画成功, [上个状态] %s,  [播放蒙太奇] %s,  [起步位置] %f,  [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s  "),
		GFrameCounter,
		*UVMM_Library::PrintDirectCaller(),
		__FUNCTION__,
		*UEnum::GetDisplayValueAsText(GetOwnerLocomotionStatus()).ToString(),
		*GetNameSafe(PlayMontage),
		StartPosition,
		*ChooserFilterParams.RotationMode.ToString(),
		*ChooserFilterParams.Stance.ToString(),
		*UEnum::GetDisplayValueAsText(ChooserFilterParams.AngleDirection).ToString(),
		*UEnum::GetDisplayValueAsText(ChooserFilterParams.InputDirection).ToString()
	);
#endif

	SetOwnerLocomotionStatus();

	if (!LocomotionData->MovementLoop_Emotion_CoolDownRange.IsNearlyZero() && theLocomotionParams->bLooping && LocomotionData->EmotionGaidTags.HasTag(CurrentGait) && !AutoCheckEmotionTimer.IsValid())
	{
		if (ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured()))
		{
			const float MovementLoop_Emotion_CoolDown = FMath::RandRange(LocomotionData->MovementLoop_Emotion_CoolDownRange.X, LocomotionData->MovementLoop_Emotion_CoolDownRange.Y);
			const UAnimMontage* thePlayingMontage = theAbilityComponent->GetRepLocomotionMontageInfo_Mutable().AnimMontage;
			const float MontageTime = thePlayingMontage->GetPlayLength() / (PlayRate * thePlayingMontage->RateScale);
			const float NextTime = FMath::RoundToInt(MovementLoop_Emotion_CoolDown / MontageTime) * MontageTime - StartPosition;

			TWeakObjectPtr<ANeonCharacterBase> WeakThis = AvatarCharacter;
			GetWorld()->GetTimerManager().SetTimer(AutoCheckEmotionTimer,
				[WeakThis, this]
			{
				if (WeakThis.IsValid())
				{
					if (UAbilitySystemComponent* ASC = WeakThis->GetAbilitySystemComponent())
					{
						ASC->AddMinimalReplicationGameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionDefaultEmotionTag());
						AutoCheckEmotionTimer.Invalidate();
					}
				}
			}, NextTime, false);
#if ENABLE_VISUAL_LOG
			UE_VLOG(AvatarCharacter, LogVMM_MOVING, Verbose,
				TEXT("%llu,  %hs, 启动情绪检测定时器, : Interval: %f,start position:%f,random cd:%f"),
				GFrameCounter, __FUNCTION__, NextTime, StartPosition, MovementLoop_Emotion_CoolDown);
#endif	
		}

	}

	// 保持 ability 活着，直到 blendout event 由 Montage 回调处理
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("Moving播放动画成功"));
}


//void UVMM_GameplayAbility_AI_Locomotion_Moving::OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus)
//{
//
//	
//}

void UVMM_GameplayAbility_AI_Locomotion_Moving::OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted)
{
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


	UNeonMonster_AnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo_Safe();
	if (!theAnimInstance)
	{
		EndStateAbilityFailed();
		return;
	}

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

void UVMM_GameplayAbility_AI_Locomotion_Moving::OnMontageBlendOutTransition(UAnimMontage* InMontage, bool bInterrupted)
{
	UNeonCharacterMovementComponentBase* theMovementComp = GetAICharacterMovementCompSafe();
	if (!theMovementComp)
	{
		EndStateAbilityFailed();
		return;
	}

	if (!bInterrupted)
	{
		ResponseMovementLoop();
	}
	else
	{
		EndStateAbilitySuccessfully();
		//如果没输入就停步
		if (!theMovementComp->HasValidPlayerInput())
		{
			if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo_Safe())
			{
				if (ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Stop_Tag())))
				{

				}
			}
		}
	}
}


//// --- RegisterEmotionChangedEvent / UnRegisterEmotionChangedEvent (migrated) ---
//void UVMM_GameplayAbility_AI_Locomotion_Moving::RegisterEmotionChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC)
//{
//	// Get and validate Neon character instance
//	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
//	if (!AvatarCharacter)
//	{
//		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
//		return;
//	}
//
//	// Check
//	if (!InAbilityComponent || !InCMC)
//	{
//		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("传入的AbilityComponent或CMC为空"));
//		return;
//	}
//
//	// Get Emotion Tags
//	const TArray<FGameplayTag>& EmotionTags = UNeonGameplayGlobalGameSetting::GetLocomotionEmotionTags();
//	if (EmotionTags.IsEmpty())
//	{
//		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("情绪标签列表为空"));
//		return;
//	}
//
//	// Check And Remove existing ones that match
//	for (const auto& TagHandlePair : RegisteredGameplayTagsEventHandles)
//	{
//		if (EmotionTags.Contains(TagHandlePair.Key))
//		{
//			InAbilityComponent->RegisterGameplayTagEvent(TagHandlePair.Key).Remove(TagHandlePair.Value);
//		}
//	}
//
//	// Register New Delegate
//	for (const FGameplayTag& EmotionTag : EmotionTags)
//	{
//		// check is valid
//		if (!EmotionTag.IsValid())
//		{
//			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的情绪标签"));
//			continue;
//		}
//
//		// Bind Delegate
//		FOnGameplayEffectTagCountChanged::FDelegate EmotionDelegate;
//		EmotionDelegate.BindUObject(this, &UVMM_GameplayAbility_AI_Locomotion_Moving::OnEmotionChangedEventCallback); // placeholder bind to avoid missing symbol
//		FDelegateHandle EmotionDelegateHandle = InAbilityComponent->RegisterGameplayTagEvent(EmotionTag).Add(EmotionDelegate);
//
//		// 检查句柄有效性
//		if (EmotionDelegateHandle.IsValid())
//		{
//			RegisteredGameplayTagsEventHandles.Add(EmotionTag, EmotionDelegateHandle);
//		}
//		else
//		{
//			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("无法为标签 %s 注册事件"), *EmotionTag.ToString());
//		}
//	}
//}
//
//void UVMM_GameplayAbility_AI_Locomotion_Moving::UnRegisterEmotionChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC)
//{
//	// Get and validate Neon character instance
//	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
//	if (!AvatarCharacter)
//	{
//		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
//		return;
//	}
//
//	// Check
//	if (!InAbilityComponent || !InCMC)
//	{
//		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("InAbilityComponent或InCMC为空"));
//		return;
//	}
//
//	// Get Emotion Tags
//	const TArray<FGameplayTag>& EmotionTags = UNeonGameplayGlobalGameSetting::GetLocomotionEmotionTags();
//	if (EmotionTags.IsEmpty())
//	{
//		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("情绪标签列表为空"));
//		return;
//	}
//
//	// UnRegister Delegate
//	for (const FGameplayTag& EmotionTag : EmotionTags)
//	{
//		// Check 
//		if (!EmotionTag.IsValid())
//		{
//			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的情绪标签"));
//			continue;
//		}
//
//		// Find Handle
//		FDelegateHandle* HandlePtr = RegisteredGameplayTagsEventHandles.Find(EmotionTag);
//		if (!HandlePtr || !HandlePtr->IsValid())
//		{
//			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("标签 %s 没有有效句柄"), *EmotionTag.ToString());
//			continue;
//		}
//
//		// Unregister
//		InAbilityComponent->UnregisterGameplayTagEvent(*HandlePtr, EmotionTag, EGameplayTagEventType::NewOrRemoved);
//
//		// Remove entry
//		RegisteredGameplayTagsEventHandles.Remove(EmotionTag);
//	}
//}
//
//
//// --- OnEmotionChangedEventCallback replicated from UVMM_GameplayAbility_Locomotion ---
//void UVMM_GameplayAbility_AI_Locomotion_Moving::OnEmotionChangedEventCallback(const FGameplayTag InTag, int32 InTagCount)
//{
//	if (InTagCount == 0)
//	{
//		return;
//	}
//
//	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
//	if (!AvatarCharacter)
//	{
//		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：角色转换为ANeonCharacterBase失败"));
//		return;
//	}
//
//	// 必须在 MOVING 状态下处理情绪动画
//	if (LocomotionStatus != ELocomotionStatus::MOVING)
//	{
//		if (UAbilitySystemComponent* ASC = AvatarCharacter->GetAbilitySystemComponent())
//		{
//			ASC->RemoveLooseGameplayTag(InTag);
//			ASC->RemoveMinimalReplicationGameplayTag(InTag);
//		}
//		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose,
//			TEXT("执行情绪动画失败，不在MOVING中，当前状态：%s "), *UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());
//		return;
//	}
//
//	// Validate movement component
//	UNeonCharacterMovementComponentBase* theMovementComp = GetAICharacterMovementCompSafe();
//	if (theMovementComp == nullptr)
//	{
//		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("移动组件无效"));
//		return;
//	}
//
//	// Emotion default tag handling: trigger immediate loop (copy of original behavior)
//	//const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();
//	//const ECardinalDirection theMoveDirection = theMovementComp->GetAdjustMovementCardinalDirection();
//	bIsEmotionBlock = true;
//	ON_SCOPE_EXIT
//	{
//		bIsEmotionBlock = false;
//	};
//	// Use the shared loop function implemented above
//	ResponseMovementLoop();
//
//	// Remove the emotion tag after handling
//	if (UAbilitySystemComponent* ASC = AvatarCharacter->GetAbilitySystemComponent())
//	{
//		ASC->RemoveLooseGameplayTag(InTag);
//		ASC->RemoveMinimalReplicationGameplayTag(InTag);
//	}
//}
