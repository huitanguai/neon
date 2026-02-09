// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_GameplayAbility_Locomotion.h"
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

UVMM_GameplayAbility_Locomotion::UVMM_GameplayAbility_Locomotion(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, LocomotionStatus(ELocomotionStatus::MAX)
	, LastLocomotionStatus(ELocomotionStatus::MAX)
	, LocomotionData(nullptr)
	, LastLocomotionData(nullptr)
	, StartMontage(nullptr)
	, MovingMontage(nullptr)
	, PivotMontage(nullptr)
	, ResponsePivotAccumulateTime(0.f)
	, StopMontage(nullptr)
	, JumpMontage(nullptr)
{
	ReplicationPolicy = EGameplayAbilityReplicationPolicy::ReplicateYes;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	// Initialize movement mode tags
	for (int32 Index = 0; Index < EMovementMode::MOVE_MAX ; Index++)
	{
		MovementModeTags.FindOrAdd(EMovementMode(Index));
	}
}

void UVMM_GameplayAbility_Locomotion::ActivateAbility(const FGameplayAbilitySpecHandle InHandle
	, const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo
	, const FGameplayEventData* InTriggerEventData)
{
	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = Cast<UNeonCharacterMovementComponentBase>(InActorInfo->MovementComponent.Get());
	if (theMovementComp == nullptr)
	{
		EndAbility(InHandle, InActorInfo, InActivationInfo, true, false);
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("移动组件无效"));
		
		return;
	}
	
	theMovementComp->bNotifyApex = true;
	theMovementComp->MovementDirectionDelegate.AddUniqueDynamic(this, &UVMM_GameplayAbility_Locomotion::ResponseMovementDirection);
	theMovementComp->MovementAbilityDelegate.AddUniqueDynamic(this, &UVMM_GameplayAbility_Locomotion::ResponseMovementAbility);
	theMovementComp->MovementAcceptableRadiusDelegate.BindUObject(this, &UVMM_GameplayAbility_Locomotion::GetAcceptableRadius);
	theMovementComp->PredictLandingDelegate.AddDynamic(this, &UVMM_GameplayAbility_Locomotion::OnLandedCallback);
	// Bind character movement mode changed delegate
	if (AvatarCharacter)
	{
		AvatarCharacter->bUseControllerRotationYaw = false;
		AvatarCharacter->LandedDelegate.AddDynamic(this, &UVMM_GameplayAbility_Locomotion::OnLandedCallback);
		AvatarCharacter->OnJumpedDelegate.AddUniqueDynamic(this, &UVMM_GameplayAbility_Locomotion::OnJumped);
		AvatarCharacter->FaceRotationDelegate.AddUniqueDynamic(this, &UVMM_GameplayAbility_Locomotion::OnFaceRotation);
		AvatarCharacter->MovementModeChangedDelegate.AddUniqueDynamic(this, &UVMM_GameplayAbility_Locomotion::OnMovementModeChange);
		AvatarCharacter->CharacterLocomotionStateUpdateDelegate.AddUniqueDynamic(this, &UVMM_GameplayAbility_Locomotion::OnLocomotionStateUpdate);
	}

	if (UAbilitySystemComponent* AbilityComponent = InActorInfo->AbilitySystemComponent.Get())
	{
		if (IgnoreStartTag.IsValid())
		{
			FOnGameplayEffectTagCountChanged::FDelegate GameplayTagDelegate;
			GameplayTagDelegate.BindUObject(this, &UVMM_GameplayAbility_Locomotion::OnIgnoreStartGameplayEventCallback);
			RegisteredGameplayTagsEventHandles.Add(IgnoreStartTag, AbilityComponent->RegisterAndCallGameplayTagEvent(IgnoreStartTag, GameplayTagDelegate));
		}

		RegisterRotationModeChangedEvent(AbilityComponent,theMovementComp);
		RegisterGaitChangedEvent(AbilityComponent,theMovementComp);
		RegisterEmotionChangedEvent(AbilityComponent, theMovementComp);
		RegisterEnvironmentChangedEvent(AbilityComponent, theMovementComp);
		JumpLandEventHandle = AbilityComponent->GenericGameplayEventCallbacks.FindOrAdd(LyraGameplayTags::Neon_Event_JumpLand).AddUObject(this, &UVMM_GameplayAbility_Locomotion::HandleJumpLandEvent);
	}

	// Check the animation instance is valid
	UVMM_AnimInstance* theAnimInstance = Cast<UVMM_AnimInstance>(InActorInfo->GetAnimInstance());
	if (theAnimInstance == nullptr)
	{
		return;
	}

	// Bind the locomotion data changed delegate
	theAnimInstance->LocomotionDataDelegate.AddUniqueDynamic(this, &UVMM_GameplayAbility_Locomotion::SetLocomotionData);
	theAnimInstance->OnMontageStarted.AddUniqueDynamic(this,&UVMM_GameplayAbility_Locomotion::OnExternalMontageStartedvent);
	theAnimInstance->OnMontageBlendingOut.AddUniqueDynamic(this,&UVMM_GameplayAbility_Locomotion::OnExternalMontageBlendOutEvent);

	// Initialize animation dataset
	if (theAnimInstance->InitializeAnimRegistryId() == false)
	{
		SetLocomotionData(theAnimInstance->GetLocomotionData());
	}

	SetLocomotionStatus(ELocomotionStatus::IDLEBREAKS);
}

void UVMM_GameplayAbility_Locomotion::EndAbility(const FGameplayAbilitySpecHandle InHandle
	, const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo
	, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoStopTimerHandle);
	}

	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = Cast<UNeonCharacterMovementComponentBase>(InActorInfo->MovementComponent.Get());
	if (theMovementComp == nullptr)
	{
		Super::EndAbility(InHandle, InActorInfo, InActivationInfo, bReplicateEndAbility, bWasCancelled);
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("移动组件无效"));
		return;
	}

	if (UAbilitySystemComponent* AbilityComponent = InActorInfo->AbilitySystemComponent.Get())
	{
		for (TPair<FGameplayTag, FDelegateHandle>& Pair : RegisteredGameplayTagsEventHandles)
		{
			if (Pair.Value.IsValid())
			{
				AbilityComponent->UnregisterGameplayTagEvent(Pair.Value, Pair.Key);
			}
		}

		UnRegisterRotationModeChangedEvent(AbilityComponent,theMovementComp);
		UnRegisterGaitChangedEvent(AbilityComponent,theMovementComp);
		UnRegisterEmotionChangedEvent(AbilityComponent, theMovementComp);
		UnRegisterEnvironmentChangedEvent(AbilityComponent,theMovementComp);

		AbilityComponent->GenericGameplayEventCallbacks.FindOrAdd(LyraGameplayTags::Neon_Event_JumpLand).Remove(JumpLandEventHandle);
	}
	
	// Unbind the delegates
	theMovementComp->MovementDirectionDelegate.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::ResponseMovementDirection);
	theMovementComp->MovementAbilityDelegate.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::ResponseMovementAbility);
	theMovementComp->PredictLandingDelegate.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::OnLandedCallback);
	// Unbind character movement mode changed delegate
	if (AvatarCharacter)
	{
		AvatarCharacter->OnJumpedDelegate.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::OnJumped);
		AvatarCharacter->LandedDelegate.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::OnLandedCallback);
		AvatarCharacter->FaceRotationDelegate.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::OnFaceRotation);
		AvatarCharacter->MovementModeChangedDelegate.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::OnMovementModeChange);
		AvatarCharacter->CharacterLocomotionStateUpdateDelegate.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::OnLocomotionStateUpdate);
	}

	// Check the animation instance is valid
	UVMM_AnimInstance* theAnimInstance = Cast<UVMM_AnimInstance>(InActorInfo->GetAnimInstance());
	if (theAnimInstance == nullptr)
	{
		Super::EndAbility(InHandle, InActorInfo, InActivationInfo, bReplicateEndAbility, bWasCancelled);
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("移动组件无效"));
		return;
	}

	// Bind the locomotion data changed delegate
	theAnimInstance->LocomotionDataDelegate.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::SetLocomotionData);
	theAnimInstance->OnMontageStarted.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::OnExternalMontageStartedvent);
	theAnimInstance->OnMontageBlendingOut.RemoveDynamic(this, &UVMM_GameplayAbility_Locomotion::OnExternalMontageBlendOutEvent);

	// Callback
	Super::EndAbility(InHandle, InActorInfo, InActivationInfo, bReplicateEndAbility, bWasCancelled);
}


UAnimInstance* UVMM_GameplayAbility_Locomotion::GetAnimInstanceFromActorInfo() const
{
	if (!ensure(CurrentActorInfo))
	{
		return nullptr;
	}

	// Check the self animation instance is valid, we return the result
	if (CurrentActorInfo->AnimInstance.IsValid())
	{
		return CurrentActorInfo->AnimInstance.Get();
	}

	// Check the ability system component is valid
	UAbilitySystemComponent* theAbilityComponent = GetAbilitySystemComponentFromActorInfo_Ensured();
	if (theAbilityComponent == nullptr)
	{
		return nullptr;
	}

	// Return owner cached reference
	return theAbilityComponent->AbilityActorInfo.IsValid() ? theAbilityComponent->AbilityActorInfo->GetAnimInstance() : nullptr;
}

UMovementComponent* UVMM_GameplayAbility_Locomotion::GetMovementComponentFromActorInfo() const
{
	if (!ensure(CurrentActorInfo))
	{
		return nullptr;
	}

	return CurrentActorInfo->MovementComponent.Get();
}

UCharacterMovementComponent* UVMM_GameplayAbility_Locomotion::GetCharacterMovementComponentFromActorInfo() const
{
	return Cast<UCharacterMovementComponent>(GetMovementComponentFromActorInfo());
}

UNeonCharacterMovementComponentBase* UVMM_GameplayAbility_Locomotion::GetVirtualCharacterMovementComponentFromActorInfo() const
{
	return Cast<UNeonCharacterMovementComponentBase>(GetMovementComponentFromActorInfo());
}

FChooserFilterParameters UVMM_GameplayAbility_Locomotion::GetChooserFilterParameters(ELocomotionStatus InLocomotionStatus, FChooserFootPositionSelection InFootPositionSelection)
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

FChooserFilterParameters UVMM_GameplayAbility_Locomotion::GetCurrentChooserFilterParameter() const
{
	return CurrentChooserFileterParam;
}

#pragma region Virtual Animation Skills
int32 UVMM_GameplayAbility_Locomotion::PlaySkillMontage(ELocomotionStatus Status, const FVirtualSkillParamsGroup& InSkillParamsGroup, UAnimMontage*& OutPlayMontage, float InPlayRate, float InStartPosition, const UVMM_LocomotionData* FutureData)
{
	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return INDEX_NONE;
	}

	//UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());

	FLocomotionMontageReplicatedInfo theMontageInfo;
	theMontageInfo.LocalID = theAbilityComponent->LocallyLocomotionMontageInfo.LocalID + 1;
	theMontageInfo.AnimMontage = OutPlayMontage;
	theMontageInfo.ChooserTable = InSkillParamsGroup.ChooserTable;
	theMontageInfo.DataAsset = InSkillParamsGroup.DataAsset;
	theMontageInfo.ParamsIndex = InSkillParamsGroup.ParamsIndex;
	theMontageInfo.bRepPlayRate = !FMath::IsNearlyEqual(InPlayRate, 1.f);
	theMontageInfo.PlayRate = InPlayRate;
	theMontageInfo.bRepPosition = !FMath::IsNearlyEqual(InStartPosition, 0.f);
	theMontageInfo.Position = InStartPosition;
	theMontageInfo.BlendTime = OutPlayMontage ? OutPlayMontage->BlendIn.GetBlendTime() : -1.f;
	
	if (Status == ELocomotionStatus::JUMPSTART)
	{
		theMontageInfo.TargetMovementMode = MOVE_Jumping;
	}
	
	if (bSendFutureData)
	{
		theMontageInfo.FutureDataAsset = InSkillParamsGroup.DataAsset;
	}
	else
	{
		theMontageInfo.FutureDataAsset = FutureData;
	}
	
	// Check the animation instance is valid
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	check(theAnimInstance);
	
	// Play the skill params
	UAnimMontage* LocomotionMontage = theAbilityComponent->PlaySkillMontage(theMontageInfo);

	// Define the play condition
	if (LocomotionMontage)
	{
		if (FAnimMontageInstance* ActivateMontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, GetLocomotionMontage()))
		{
			ActivateMontageInstance->SetEnableRootMotionWarp(false);
		}

		ActivateDataAsset = InSkillParamsGroup.DataAsset;
		
		
		// Bind montage blend out event
		MontageBlendOutDelegate.BindUObject(this, &UVMM_GameplayAbility_Locomotion::OnAnimSkillMontageBlendOutEvent, Status);
		theAnimInstance->Montage_SetBlendingOutDelegate(MontageBlendOutDelegate, LocomotionMontage);

		// Bind montage blend ended event
		MontageBlendEndedDelegate.BindUObject(this, &UVMM_GameplayAbility_Locomotion::OnAnimSkillMontageBlendEndedEvent);
		theAnimInstance->Montage_SetEndDelegate(MontageBlendEndedDelegate, LocomotionMontage);

		// Cache the params group data
		SkillParamsGroup = InSkillParamsGroup;
	}

	OutPlayMontage = LocomotionMontage;

	// Return the result
	return LocomotionMontage ? theMontageInfo.LocalID : INDEX_NONE;
}

bool UVMM_GameplayAbility_Locomotion::StopSkillMontage(int32 LocalID)
{
	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return false;
	}

	// Stop the active montage
	theAbilityComponent->StopSkillMontage(LocalID);

	// Return the result
	return true;
}

void UVMM_GameplayAbility_Locomotion::OnClearAnimSkillRuntimeData(UAnimMontage* InMontage)
{
	UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), InMontage);
}

void UVMM_GameplayAbility_Locomotion::OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus)
{
	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("Montage: %s"), *GetNameSafe(InMontage));

	bIsBlendingOut = true;
	ON_SCOPE_EXIT
	{
		bIsBlendingOut = false;
	};

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("移动组件无效"));
		return;
	}
	
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (!theAnimInstance)
	{
		return;
	}

	if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
	{
		WarpingComponent->RemoveWarpTarget("Locomotion");
	}
	
	// Always unlock cached rotation input
	/*if (bLockRotationInput)
	{
		bLockRotationInput = false;
		theMovementComp->SetIgnoreRotationInput(false);
	}*/
	theMovementComp->SetIgnoreRotationInput(false);
	
	// Get last locomotion status(@FZJ:打断的时候用上一个状态，不打断自然混出用当前状态)
	const ELocomotionStatus theLocomotionStatus = bInterrupted ? InStaus : LocomotionStatus;
	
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
	if (bInterrupted)
	{
		if (CanResponseMovement() == false || !theMovementComp->IsMovingOnGround())
		{
			// @Todo
			// Always reset the same status
			ResetSameLocomotionStatus(LocomotionStatus);
			return;
		}	
	}

	// Get current movement data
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
		//@FZJ:为了情绪动画能够重新choose loop而加的代码。
		// ResponseMovementLoop(CurrentGait, theMoveDirection);
		break;

	case ELocomotionStatus::START:
	case ELocomotionStatus::PIVOT:
	case ELocomotionStatus::CIRCLE:
	case ELocomotionStatus::GAITTRANSITION:
		if (theMovementComp->HasValidPlayerInput())
		{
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
			
			// Update response movement pivot animation
			if (UpdateMovementPivot(FLT_MAX))
			{
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入移动折返逻辑，满足条件有：基于运动状态%s , 当前包含玩家输入,  "),*UEnum::GetDisplayValueAsText(theLocomotionStatus).ToString());
				return;
			}

			// Always response movement loop
			if (ResponseMovementLoop(CurrentGait, theMoveDirection))
			{

			}
		}
		break;

	case ELocomotionStatus::STOP:
	case ELocomotionStatus::TRANSITION:
	case ELocomotionStatus::TURNINPLACE:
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

		// Always reset the same status
		ResetSameLocomotionStatus(theLocomotionStatus);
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
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入移动折返逻辑，满足条件有：基于运动状态%s , 当前包含玩家输入,  "),*UEnum::GetDisplayValueAsText(theLocomotionStatus).ToString());
				return;
			}

			// Always response movement loop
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

void UVMM_GameplayAbility_Locomotion::OnAnimSkillMontageBlendEndedEvent(UAnimMontage* InMontage, bool bInterrupted)
{
}

float UVMM_GameplayAbility_Locomotion::GetRotationAlphaCuvre(UAnimMontage* Montage) const
{
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (!theAnimInstance)
	{
		return FLT_MAX;
	}

	// Check the rotation curve name is valid
	const FName theRotationCurveName = "YawRotationAlpha";

	FAnimMontageInstance* MontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, Montage);
	if (!MontageInstance)
	{
		return FLT_MAX;
	}

	// Search the curve data
	bool bHasCurveData = false;
	const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(Montage, theRotationCurveName, MontageInstance->GetPosition(), bHasCurveData);

	return bHasCurveData ? theCurveValue : FLT_MAX;
}

void UVMM_GameplayAbility_Locomotion::OnRotationModeChangedEventCallback(const FGameplayTag InTag, int32 InTagCount)
{
	if (InTagCount <= 0)
	{
		return;
	}
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr != LyraCharacter && LyraCharacter->bSkipVMMRotationModeChanged)
	{
		return;
	}

	OnCharacterRotationModeChanged(ECharacterRotationMode::MAX,ECharacterRotationMode::MAX);
}


void UVMM_GameplayAbility_Locomotion::RegisterRotationModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC)
{
	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	 // Check
    if (!InAbilityComponent || !InCMC)
    {
        NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("传入的AbilityComponent或CMC为空"));
        return;
    }
	
    // Get Rotation Tags
    const TArray<FGameplayTag>& RotationModeTags = AvatarCharacter->GetRotationModeGameplayTags();
    if (RotationModeTags.IsEmpty())
    {
        NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("旋转模式标签列表为空"));
        return;
    }

    // Check And Remove
    for (const auto& TagHandlePair : RegisteredGameplayTagsEventHandles)
    {
        if (RotationModeTags.Contains(TagHandlePair.Key))
        {
            InAbilityComponent->RegisterGameplayTagEvent(TagHandlePair.Key).Remove(TagHandlePair.Value);
        }
    }

    // Register New Delegate
    for (const FGameplayTag& RotationModeTag : RotationModeTags) 
    {
        // check is valid
        if (!RotationModeTag.IsValid())
        {
            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的旋转模式标签"));
            continue;
        }

        // Bidn Delegate
        FOnGameplayEffectTagCountChanged::FDelegate RotationModeDelegate;
        RotationModeDelegate.BindUObject(this, &UVMM_GameplayAbility_Locomotion::OnRotationModeChangedEventCallback);
        // Register And Add Delegate Handle
        FDelegateHandle RotationModeDelegateHandle = InAbilityComponent->RegisterGameplayTagEvent(RotationModeTag).Add(RotationModeDelegate);
        
        // 检查句柄有效性
        if (RotationModeDelegateHandle.IsValid())
        {
            RegisteredGameplayTagsEventHandles.Add(RotationModeTag, RotationModeDelegateHandle);
        }
        else
        {
            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("无法为标签 %s 注册事件"), *RotationModeTag.ToString());
        }
    }
}

void UVMM_GameplayAbility_Locomotion::UnRegisterRotationModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC)
{
	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check
	if (!InAbilityComponent || !InCMC)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("InAbilityComponent或InCMC为空"));
		return;
	}

	// Get Rotation Tags
	const TArray<FGameplayTag>& RotationModeTags = AvatarCharacter->GetRotationModeGameplayTags();
	if (RotationModeTags.IsEmpty())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("旋转模式标签列表为空"));
		return;
	}

	// UnRegister Delegate
	for (const FGameplayTag& RotationModeTag : RotationModeTags)
	{
		// Check 
		if (!RotationModeTag.IsValid())
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的旋转模式标签"));
			continue;
		}

		// Fidn Hanlde
		FDelegateHandle* HandlePtr = RegisteredGameplayTagsEventHandles.Find(RotationModeTag);
		if (!HandlePtr || !HandlePtr->IsValid())
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("标签 %s 没有有效句柄"), *RotationModeTag.ToString());
			continue;
		}

		// Ex Unregister
		InAbilityComponent->UnregisterGameplayTagEvent(*HandlePtr, RotationModeTag, EGameplayTagEventType::NewOrRemoved);
        
		// Remove Handle
		RegisteredGameplayTagsEventHandles.Remove(RotationModeTag);
	}
}

void UVMM_GameplayAbility_Locomotion::RegisterEmotionChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC)
{
	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check
	if (!InAbilityComponent || !InCMC)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("传入的AbilityComponent或CMC为空"));
		return;
	}

	// Get Rotation Tags
	const TArray<FGameplayTag>& EmotionTags = UNeonGameplayGlobalGameSetting::GetLocomotionEmotionTags();
	if (EmotionTags.IsEmpty())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("情绪标签列表为空"));
		return;
	}

	// Check And Remove
	for (const auto& TagHandlePair : RegisteredGameplayTagsEventHandles)
	{
		if (EmotionTags.Contains(TagHandlePair.Key))
		{
			InAbilityComponent->RegisterGameplayTagEvent(TagHandlePair.Key).Remove(TagHandlePair.Value);
		}
	}

	// Register New Delegate
	for (const FGameplayTag& EmotionTag : EmotionTags)
	{
		// check is valid
		if (!EmotionTag.IsValid())
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的情绪标签"));
			continue;
		}

		// Bidn Delegate
		FOnGameplayEffectTagCountChanged::FDelegate EmotionDelegate;
		EmotionDelegate.BindUObject(this, &UVMM_GameplayAbility_Locomotion::OnEmotionChangedEventCallback);
		// Register And Add Delegate Handle
		FDelegateHandle EmotionDelegateHandle = InAbilityComponent->RegisterGameplayTagEvent(EmotionTag).Add(EmotionDelegate);

		// 检查句柄有效性
		if (EmotionDelegateHandle.IsValid())
		{
			RegisteredGameplayTagsEventHandles.Add(EmotionTag, EmotionDelegateHandle);
		}
		else
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("无法为标签 %s 注册事件"), *EmotionTag.ToString());
		}
	}
}

void UVMM_GameplayAbility_Locomotion::UnRegisterEmotionChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC)
{
	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check
	if (!InAbilityComponent || !InCMC)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("InAbilityComponent或InCMC为空"));
		return;
	}

	// Get Rotation Tags
	const TArray<FGameplayTag>& EmotionTags = UNeonGameplayGlobalGameSetting::GetLocomotionEmotionTags();
	if (EmotionTags.IsEmpty())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("情绪标签列表为空"));
		return;
	}

	// UnRegister Delegate
	for (const FGameplayTag& EmotionTag : EmotionTags)
	{
		// Check 
		if (!EmotionTag.IsValid())
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的情绪标签"));
			continue;
		}

		// Fidn Hanlde
		FDelegateHandle* HandlePtr = RegisteredGameplayTagsEventHandles.Find(EmotionTag);
		if (!HandlePtr || !HandlePtr->IsValid())
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("标签 %s 没有有效句柄"), *EmotionTag.ToString());
			continue;
		}

		// Ex Unregister
		InAbilityComponent->UnregisterGameplayTagEvent(*HandlePtr, EmotionTag, EGameplayTagEventType::NewOrRemoved);

		// Remove Handle
		RegisteredGameplayTagsEventHandles.Remove(EmotionTag);
	}
}

void UVMM_GameplayAbility_Locomotion::OnGaitChangedEventCallback(const FGameplayTag InTag, int32 InTagCount)
{
	if (InTagCount <= 0)
	{
		return;
	}

	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* CMC = GetVirtualCharacterMovementComponentFromActorInfo();
	if (CMC == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("移动组件无效"));
		return;
	}
	
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr != LyraCharacter && LyraCharacter->bSkipVMMRotationModeChanged)
	{
		return;
	}

	// Get and validate animation instance
	// 获取并验证动画实例
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (theAnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return;
	}
	
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("调用OnGaitChanged函数 "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());

	OnGaitChanged(AvatarCharacter);
}

void UVMM_GameplayAbility_Locomotion::RegisterGaitChangedEvent(UAbilitySystemComponent* InAbilityComponent,
	UNeonCharacterMovementComponentBase* InCMC)
{
	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check
    if (!InAbilityComponent || !InCMC)
    {
        NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("传入的AbilityComponent或CMC为空"));
        return;
    }

    // Get Gait Tags
    const TArray<FGameplayTag>& GaitTags = AvatarCharacter->GetGaitGameplayTags();
    if (GaitTags.IsEmpty())
    {
        NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("步态标签列表为空"));
        return;
    }

    // Check And Remove
    for (const auto& TagHandlePair : RegisteredGameplayTagsEventHandles)
    {
        if (GaitTags.Contains(TagHandlePair.Key))
        {
            InAbilityComponent->RegisterGameplayTagEvent(TagHandlePair.Key).Remove(TagHandlePair.Value);
        }
    }

    // Register New Delegate
    for (const FGameplayTag& GaitTag : GaitTags) 
    {
        // check is valid
        if (!GaitTag.IsValid())
        {
            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的步态标签"));
            continue;
        }

        // Bidn Delegate
        FOnGameplayEffectTagCountChanged::FDelegate GaitDelegate;
        GaitDelegate.BindUObject(this, &UVMM_GameplayAbility_Locomotion::OnGaitChangedEventCallback);

        // Register And Add Delegate Handle
        FDelegateHandle GaitDelegateHandle = InAbilityComponent->RegisterGameplayTagEvent(GaitTag).Add(GaitDelegate);
        
        // 检查句柄有效性
        if (GaitDelegateHandle.IsValid())
        {
            RegisteredGameplayTagsEventHandles.Add(GaitTag, GaitDelegateHandle);
        }
        else
        {
            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("无法为标签 %s 注册事件"), *GaitTag.ToString());
        }
    }
}

void UVMM_GameplayAbility_Locomotion::UnRegisterGaitChangedEvent(UAbilitySystemComponent* InAbilityComponent,
	UNeonCharacterMovementComponentBase* InCMC)
{

	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check
    if (!InAbilityComponent || !InCMC)
    {
    	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("InAbilityComponent或InCMC为空"));
    	return;
    }
	
    // Get Rotation Tags
    const TArray<FGameplayTag>& GaitTags = AvatarCharacter->GetGaitGameplayTags();
    if (GaitTags.IsEmpty())
    {
    	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("步态标签列表为空"));
    	return;
    }

    // UnRegister Delegate
    for (const FGameplayTag& GaitTag : GaitTags)
    {
    	// Check 
    	if (!GaitTag.IsValid())
    	{
    		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的步态模式标签"));
    		continue;
    	}

    	// Fidn Hanlde
    	FDelegateHandle* HandlePtr = RegisteredGameplayTagsEventHandles.Find(GaitTag);
    	if (!HandlePtr || !HandlePtr->IsValid())
    	{
    		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("标签 %s 没有有效句柄"), *GaitTag.ToString());
    		continue;
    	}

    	// Ex Unregister
    	InAbilityComponent->UnregisterGameplayTagEvent(*HandlePtr, GaitTag, EGameplayTagEventType::NewOrRemoved);
        
    	// Remove Handle
    	RegisteredGameplayTagsEventHandles.Remove(GaitTag);
    }
}

void UVMM_GameplayAbility_Locomotion::RegisterEnvironmentChangedEvent(UAbilitySystemComponent* InAbilityComponent,
	UNeonCharacterMovementComponentBase* InCMC)
{
	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check
    if (!InAbilityComponent || !InCMC)
    {
        NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("传入的AbilityComponent或CMC为空"));
        return;
    }

    // 获取环境交互标签
    const TArray<FGameplayTag>& EnvironmentTags = UNeonGameplayGlobalGameSetting::GetLocomotionEnvironmentTags();
    if (EnvironmentTags.IsEmpty())
    {
        NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("环境交互标签列表为空"));
    	
        return;
    }
	
	// 临时存储需要移除的标签
	TArray<FGameplayTag> TagsToRemove;
	// 遍历已注册的旧标签句柄，移除「不在新标签列表中」的句柄
	for (const auto& TagHandlePair : RegisteredEnvironmentGameplayTagsEventHandles)
	{
		if (!EnvironmentTags.Contains(TagHandlePair.Key))
		{
			// 移除ASC中的句柄
			InAbilityComponent->RegisterGameplayTagEvent(TagHandlePair.Key).Remove(TagHandlePair.Value);
			// 标记为待删除，避免遍历中修改Map
			TagsToRemove.Add(TagHandlePair.Key);
		}
	}
	// 从Map中清理已移除的标签句柄
	for (const FGameplayTag& Tag : TagsToRemove)
	{
		RegisteredEnvironmentGameplayTagsEventHandles.Remove(Tag);
	}

	// 注册新标签
    for (const FGameplayTag& EnvironmentTag : EnvironmentTags) 
    {
        // check is valid
        if (!EnvironmentTag.IsValid())
        {
            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的环境标签"));
            continue;
        }

    	// 如果该标签已注册，跳过 避免重复注册
    	if (RegisteredEnvironmentGameplayTagsEventHandles.Contains(EnvironmentTag))
    	{
    		continue;
    	}

        // Delegate绑定带参数的回调
        FOnGameplayEffectTagCountChanged::FDelegate EnvironmentDelegate;
        EnvironmentDelegate.BindUObject(this, &UVMM_GameplayAbility_Locomotion::OnEnvironmentChangedEventCallback);

    	// 注册事件并获取句柄
        FDelegateHandle EnvironmentDelegateHandle = InAbilityComponent->RegisterGameplayTagEvent(EnvironmentTag).Add(EnvironmentDelegate);
        
        // 检查句柄有效性
        if (EnvironmentDelegateHandle.IsValid())
        {
            RegisteredEnvironmentGameplayTagsEventHandles.Add(EnvironmentTag, EnvironmentDelegateHandle);
            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("成功注册标签 %s 的监听"), *EnvironmentTag.ToString());
        }
        else
        {
            NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("无法为标签 %s 注册事件"), *EnvironmentTag.ToString());
        }
    }
}

void UVMM_GameplayAbility_Locomotion::UnRegisterEnvironmentChangedEvent(UAbilitySystemComponent* InAbilityComponent,
	UNeonCharacterMovementComponentBase* InCMC)
{
	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check
	if (!InAbilityComponent || !InCMC)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("InAbilityComponent或InCMC为空"));
		return;
	}
	
	// 移除所有注册的句柄
	for (const auto& TagHandlePair : RegisteredEnvironmentGameplayTagsEventHandles)
	{
		InAbilityComponent->UnregisterGameplayTagEvent(TagHandlePair.Value, TagHandlePair.Key, EGameplayTagEventType::NewOrRemoved);
	}
	RegisteredEnvironmentGameplayTagsEventHandles.Empty();
}

#pragma endregion


#pragma region Task
bool UVMM_GameplayAbility_Locomotion::CanResponseMovement()
{
	// Check the ability system component is valid
	UAbilitySystemComponent* theAbilityComponent = GetAbilitySystemComponentFromActorInfo_Ensured();

	// Check the block tag condition
	const bool bHasBlockTag = theAbilityComponent->HasAnyMatchingGameplayTags(ActivationBlockedTags);
	if (bHasBlockTag)
	{
		return false;
	}

	// Default
	return true;
}

void UVMM_GameplayAbility_Locomotion::SetLocomotionData(const UVMM_LocomotionData* InData)
{
	// NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("%d, %hs."));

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

	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		OnFailed();
		return;
	}

	// Check the animation instance is valid
	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("Invalid movement component"));
		return;
	}

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("Invalid movement component"));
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
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("进入OnGaitChanged函数, 当前角色信息: [当前数据]%s, [上一个数据]%s, [运动状态] %s, [当前旋转模式] %s, [上一个旋转模式] %s, [当前步态] %s, [上一个步态] %s, "),*LocomotionData.GetName(),
		   *LastLocomotionData.GetName(),
		   *UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
		   *AvatarCharacter->CurrentRotationModeGameplayTag.GetTagLeafName().ToString(),
		   *AvatarCharacter->LastRotationModeGameplayTag.GetTagLeafName().ToString(),
		   *AvatarCharacter->GetCurrentGaitGameplayTag().GetTagLeafName().ToString(),
		   *AvatarCharacter->GetLastGaitGameplayTag().GetTagLeafName().ToString()
		   );

		
		bGaitChangedFromDataChanged = true;
		OnGaitChanged(AvatarCharacter);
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
		switch (LocomotionStatus)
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
		case ELocomotionStatus::PIVOT:
			/*if (!bAllowOnGaitChanged)
			{
				ResponseMovementStart(CurrentGait, EAngleDirection::ForwardLF, theMoveDirection);
				return;
			}*/
			ResponseMovementLoop(CurrentGait, theMoveDirection);
			return;

		case ELocomotionStatus::GAITTRANSITION:
// 			if (AvatarCharacter->IsTargetedRotationMode())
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

			// Update response movement pivot animation
			if (UpdateMovementPivot(FLT_MAX))
			{
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入移动折返逻辑，满足条件有：基于运动状态%s , 当前包含玩家输入 "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());
				return;
			}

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
	else if (AvatarCharacter->IsTargetedRotationMode4GameplayTag())
	{
		// @TODO
		if (AvatarCharacter->GetNeonCharacterState().bDive)
		{
			return;
		}
		StopSkillMontage(GetLocomotionMontageNetworkID(LocomotionStatus));
		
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

void UVMM_GameplayAbility_Locomotion::SetLocomotionStatus(const ELocomotionStatus& InStatus)
{
	if (InStatus == ELocomotionStatus::IDLEBREAKS)
	{
		TryEnterRelaxed();
	}	
	else
	{
		ClearRelaxed();
	}

	// Check the new status is valid
	if (LocomotionStatus == InStatus)
	{
		return;
	}

	LastLocomotionStatus = LocomotionStatus;
	LocomotionStatus = InStatus;
	
	// 
	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (AnimInstance == nullptr)
	{
		return;
	}

	// Set Locomotion Status For AnimInstance
	AnimInstance->SetLocomotionStatus(InStatus);

	// 
	if (InStatus != ELocomotionStatus::MOVING || InStatus == ELocomotionStatus::GAITTRANSITION)
	{
		// Check the animation instance is valid
		AnimInstance->SetAllowCaculateMovingTime(false);
		AnimInstance->SetMovingAccumulateTime(0.f);
		
	}
	else
	{
		// 在运动状态切换，并且不为Moving的时候重置动画蓝图计时
		// Check the animation instance is valid
		AnimInstance->SetAllowCaculateMovingTime(true);
	}
}

void UVMM_GameplayAbility_Locomotion::ResetSameLocomotionStatus(const ELocomotionStatus& InStatus)
{
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Get and validate character movement component
	// 获取并验证角色运动组件
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!theMovementComp)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：角色运动组件无效"));
		return;
	}
	
	// Check the new status is valid
	if (LocomotionStatus != InStatus)
	{
		return;
	}

	// Reset
	SetLocomotionStatus(ELocomotionStatus::IDLEBREAKS);
	
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("重置运动哦给状态为 %s"),*GetNameSafe(GetLocomotionMontage()));

}

void UVMM_GameplayAbility_Locomotion::ForceResetLocomotionStatus(const ELocomotionStatus& InStatus)
{
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// 清理定时器（避免延迟回调再次触发蒙太奇或阻塞标签）
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoStopTimerHandle);
		World->GetTimerManager().ClearTimer(RelaxedTimer);
		World->GetTimerManager().ClearTimer(AutoCheckEmotionTimer);
	}

	// 尝试停止并清理通过 LocomotionMontages 注册的所有本地蒙太奇（优先使用 LocalID 停止）
	for (const TPair<ELocomotionStatus, TPair<TObjectPtr<UAnimMontage>, int32>>& Pair : LocomotionMontages)
	{
		const TPair<TObjectPtr<UAnimMontage>, int32>& MontagePair = Pair.Value;
		UAnimMontage* Montage = MontagePair.Key.Get();
		int32 LocalID = MontagePair.Value;

		// 清理蒙太奇的运行时绑定事件（安全）
		if (Montage)
		{
			OnClearAnimSkillRuntimeData(Montage);
		}

		// 通过 local id 停止（此方法会触发 Ability / ASC 的停止流程）
		if (LocalID != INDEX_NONE)
		{
			StopSkillMontage(LocalID);
		}
		else if (Montage)
		{
			// 兜底：如果没有 local id，则直接在 AnimInstance 上停止该蒙太奇
			if (UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo())
			{
				UVMM_MontageLibrary::MontageStop(AnimInstance, Montage);
			}
		}
	}

	// 也停止所有缓存的蒙太奇指针，防止残留
	if (UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo())
	{
		UVMM_MontageLibrary::MontageStop(AnimInstance, StartMontage);
		UVMM_MontageLibrary::MontageStop(AnimInstance, MovingMontage);
		UVMM_MontageLibrary::MontageStop(AnimInstance, PivotMontage);
		UVMM_MontageLibrary::MontageStop(AnimInstance, StopMontage);
		UVMM_MontageLibrary::MontageStop(AnimInstance, JumpMontage);
		UVMM_MontageLibrary::MontageStop(AnimInstance, IdleMontage);
		UVMM_MontageLibrary::MontageStop(AnimInstance, TransitionMontage);
		UVMM_MontageLibrary::MontageStop(AnimInstance, GaitTransitionMontage);
		UVMM_MontageLibrary::MontageStop(AnimInstance, CircleMontage);
		UVMM_MontageLibrary::MontageStop(AnimInstance, TurnMontage);
	}

	// 清空缓存与状态
	LocomotionMontages.Empty();
	RecordMovingMontages.Reset();

	StartMontage = nullptr;
	MovingMontage = nullptr;
	PivotMontage = nullptr;
	StopMontage = nullptr;
	JumpMontage = nullptr;
	IdleMontage = nullptr;
	TransitionMontage = nullptr;
	GaitTransitionMontage = nullptr;
	CircleMontage = nullptr;
	TurnMontage = nullptr;

	ActivateDataAsset = nullptr;
	
	// 重置内部临时状态与输入记录
	bIsBlendingOut = false;
	bLockRotationInput = false;
	bIsCircle = false;
	RecordInputs.Reset();
	ResponseTurnAccumulateTime = 0.f;
	ResponsePivotAccumulateTime = 0.f;

	// 重置技能参数缓存（安全置空）
	SkillParamsGroup.DataAsset = nullptr;
	SkillParamsGroup.ParamsIndex = 0;

	// 最后把运动状态设置为调用者传入的状态（通常传 IDLEBREAKS）
	SetLocomotionStatus(InStatus);

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("Reset to %s"), *StaticEnum<ELocomotionStatus>()->GetNameStringByValue((int64)InStatus));
}

UAnimMontage* UVMM_GameplayAbility_Locomotion::GetLocomotionMontage(const ELocomotionStatus* InStatus) const
{
	// Choose cached locomotion status
	switch (InStatus ? *InStatus : LocomotionStatus)
	{
	case ELocomotionStatus::TURNINPLACE:
		return TurnMontage;

	case ELocomotionStatus::START:
		return StartMontage;

	case ELocomotionStatus::MOVING:
		return MovingMontage;

	case ELocomotionStatus::PIVOT:
		return PivotMontage;
		
	case ELocomotionStatus::GAITTRANSITION:
		return GaitTransitionMontage;
				
	case ELocomotionStatus::JUMPSTART:
	case ELocomotionStatus::JUMPFALLING:
	case ELocomotionStatus::JUMPLAND:
	case ELocomotionStatus::JUMPMOBILELAND:
	case ELocomotionStatus::JUMPPREDICTLAND:
		return JumpMontage;

	case ELocomotionStatus::STOP:
		return StopMontage;
		
	case ELocomotionStatus::IDLEBREAKS:
		return IdleMontage;
	}

	// INVALID
	return nullptr;
}

int32 UVMM_GameplayAbility_Locomotion::GetLocomotionMontageNetworkID(ELocomotionStatus InStatus) const
{
	const TPair<TObjectPtr<UAnimMontage>, int32>* Pair = LocomotionMontages.Find(InStatus);
	return Pair ? Pair->Value : INDEX_NONE;
}

#pragma endregion


#pragma region Input
EAngleDirection UVMM_GameplayAbility_Locomotion::GetDesiredInputDirection(FRotator* OutRotation) const
{
	// Define the default foot direction type
	EAngleDirection theFootDirection = EAngleDirection::MAX;

	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return theFootDirection;
	}

	// Check the avatar actor is valid
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(theAbilityComponent->GetAvatarActor());
	if (AvatarCharacter == nullptr)
	{
		return theFootDirection;
	}

	// Get actor view rotation data
	FVector theEyeLoc; FRotator theEyeRot;
	AvatarCharacter->GetActorEyesViewPoint(theEyeLoc, theEyeRot);

	// Get the avatar rotation
	const FRotator theAvatarRotation = AvatarCharacter->GetActorRotation();

	// Get the input rotation
	FRotator theInputRotation = FRotator::ZeroRotator;
	if (AvatarCharacter && AvatarCharacter->IsPivotalRotationMode4GameplayTag())
	{
		if (auto* theMovementComp = CastChecked<UNeonCharacterMovementComponentBase>(AvatarCharacter->GetMovementComponent()))
		{
			theInputRotation = theMovementComp->GetAdjustMovementRotation();
		}
	}

	FRotator theLocalViewRotation = theEyeRot - theAvatarRotation;
	theLocalViewRotation.Pitch = 0.f;
	theLocalViewRotation.Roll = 0.f;
	theLocalViewRotation.Normalize();

	// Calculate the input rotation angle
	const FRotator theDesiredInputRotation = theInputRotation.IsZero() ? theLocalViewRotation : (FQuat(theInputRotation) * FQuat(theLocalViewRotation)).Rotator();

	// Calculate the start direction type
	theFootDirection = UVMM_Library::GetAngleDirectionType(theDesiredInputRotation.Yaw);

	// Output the rotation value
	if (OutRotation != nullptr)
	{
		*OutRotation = theDesiredInputRotation;
	}

	// Return the result
	return theFootDirection;
}

FRotator UVMM_GameplayAbility_Locomotion::GetDesiredInputRotation() const
{
	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return FRotator::ZeroRotator;
	}

	// Check the avatar actor is valid
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(theAbilityComponent->GetAvatarActor());
	if (AvatarCharacter == nullptr)
	{
		return FRotator::ZeroRotator;
	}

	// Get actor view rotation data
	FVector theEyeLoc; FRotator theEyeRot;
	AvatarCharacter->GetActorEyesViewPoint(theEyeLoc, theEyeRot);

	// Get the avatar rotation
	const FRotator theAvatarRotation = AvatarCharacter->GetActorRotation();

	// Calculate the local view rotation
	FRotator theLocalViewRotation = theEyeRot;

	// Get the input rotation
	FRotator theInputRotation = FRotator::ZeroRotator;
	if (AvatarCharacter && AvatarCharacter->IsPivotalRotationMode4GameplayTag())
	{
		if (auto* theMovementComp = CastChecked<UNeonCharacterMovementComponentBase>(AvatarCharacter->GetMovementComponent()))
		{
			theInputRotation = theMovementComp->GetAdjustMovementRotation();
		}
	}
	else
	{
		theLocalViewRotation = UKismetMathLibrary::NormalizedDeltaRotator(theEyeRot, theAvatarRotation);
	}

	theLocalViewRotation.Pitch = 0.f;
	theLocalViewRotation.Roll = 0.f;
	theLocalViewRotation.Normalize();

	// Calculate the input rotation angle
	const FRotator theDesiredInputRotation = theInputRotation.IsZero() ? theLocalViewRotation : (FQuat(theInputRotation) * FQuat(theLocalViewRotation)).Rotator();

	// Return the result
	return theDesiredInputRotation;
}

FRotator UVMM_GameplayAbility_Locomotion::GetLastDesiredInputRotation() const
{
	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return FRotator::ZeroRotator;
	}

	// Check the avatar actor is valid
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(theAbilityComponent->GetAvatarActor());
	if (AvatarCharacter == nullptr)
	{
		return FRotator::ZeroRotator;
	}

	// Get actor view rotation data
	FVector theEyeLoc; FRotator theEyeRot;
	AvatarCharacter->GetActorEyesViewPoint(theEyeLoc, theEyeRot);

	// Get the avatar rotation
	const FRotator theAvatarRotation = AvatarCharacter->GetActorRotation();

	// Calculate the local view rotation
	FRotator theLocalViewRotation = theEyeRot;

	// Get the input rotation
	FRotator theInputRotation = FRotator::ZeroRotator;
	if (AvatarCharacter && AvatarCharacter->IsPivotalRotationMode4GameplayTag())
	{
		if (auto* theMovementComp = CastChecked<UNeonCharacterMovementComponentBase>(AvatarCharacter->GetMovementComponent()))
		{
			theInputRotation = theMovementComp->GetLastMovementRotation();
		}
	}
	else
	{
		theLocalViewRotation = theEyeRot - theAvatarRotation;
	}

	theLocalViewRotation.Pitch = 0.f;
	theLocalViewRotation.Roll = 0.f;
	theLocalViewRotation.Normalize();

	// Calculate the input rotation angle
	const FRotator theDesiredInputRotation = theInputRotation.IsZero() ? theLocalViewRotation : (FQuat(theInputRotation) * FQuat(theLocalViewRotation)).Rotator();

	// Return the result
	return theDesiredInputRotation;
}

/**
 * Handles response logic for movement direction changes, including stop, turn-in-place, circle movement,
 * start, and loop movement, based on current locomotion status and input conditions.
 * 基于当前运动状态与输入条件，处理移动方向响应逻辑，包括停步、原地转身、移动循环、起步及移动循环
 * @param InMovementComp Neon character movement component (provides input, velocity, and locomotion state). Neon角色运动组件（提供输入、速度及运动状态数据）
 */
void UVMM_GameplayAbility_Locomotion::ResponseMovementDirection(UNeonCharacterMovementComponentBase* InMovementComp)
{
	// Debug assertion: Ensure movement component is valid
	// 调试断言：确保运动组件有效
	check(InMovementComp);

	// --------------------------
	// 1. Component & Condition Validation
	// --------------------------

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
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
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("运动数据无效"));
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
						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入停步, 原因: 基础方向为MAX, 移动输入被忽略, 当前角色信息: [运动状态] %s, [旋转模式] %s,  [姿态] %s, [步态] %s, [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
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

						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入停步失败, 停止当前状态 %s 对应的蒙太奇, 并设置运动状态为IDLEBREAKS"),*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString());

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
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("StopInput"));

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
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：满足原地转身条件，当前速度(%f) 小于DA中填写的ResponseTurnInPlaceSpeedFromStop(%f); 当前DA的bResponseStopTurnInPlacewe为true，允许停步时响应原地转身"),
				CurrentSpeed2D,
				LocomotionData->ResponseTurnInPlaceSpeedFromStop);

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
						TWeakObjectPtr<UVMM_GameplayAbility_Locomotion> WeakThis = this;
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

		// @Todo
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
					NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试从移动循环->停步状态时进入折返, 调用UpdateMovementPivot, 当前状态信息: 移动循环蒙太奇权重 = %.2f / DA配置允许切换权重 %.2f, 移动循环混合时间 =%.2f / DA配置允许切换的混合时间%.2f "),theMontageWeight, LocomotionData->ResponsePivotAsMovingWeightFromStop,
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

				if (UpdateMovementPivot(FLT_MAX))
				{
					return;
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

void UVMM_GameplayAbility_Locomotion::ResponseMovementAbility(UNeonCharacterMovementComponentBase* InMovementComp, bool InTrigger)
{
	if (InTrigger)
	{
		// Check the response movement condition
		if (CanResponseMovement() == false)
		{
			//CanActivateAbility()
			return;
		}

		// Check the movement component is valid
		UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
		if (theMovementComp == nullptr)
		{
			return;
		}

		// Trigger moving on ground mode
		if (!theMovementComp->IsMovingOnGround())
		{
			return;
		}

		// If is crouched, we should execute disable crouch, don't play jump.
		if (theMovementComp->IsCrouching())
		{
			if (ACharacter* AvatarCharacterOwner = theMovementComp->GetCharacterOwner())
			{
				AvatarCharacterOwner->UnCrouch();
			}
			return;
		}

		// Response jump only --- NOW
		// ResponseMovementJump(InMovementComp, ELocomotionStatus::JUMPSTART);
	}
}
#pragma endregion

void UVMM_GameplayAbility_Locomotion::TryEnterRelaxed()
{
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return;
	}

	if (theAbilityComponent->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementDive()))
	{
		return;
	}

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		return;
	}
	
	if (!theMovementComp->IsMovingOnGround())
	{
		return;
	}
	

	// Check the avatar character is valid
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(theMovementComp->GetCharacterOwner());
	if (AvatarCharacter == nullptr || !AvatarCharacter->IsLocallyControlled())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DelayTime = UKismetMathLibrary::RandomFloatInRange(EnterRelaxedTimeRange.X, EnterRelaxedTimeRange.Y);
	EntryRelaxedTime = DelayTime;

	TWeakObjectPtr<UVMM_GameplayAbility_Locomotion> WeakThis = this;
	World->GetTimerManager().SetTimer(RelaxedTimer, [WeakThis]
		{
			if (WeakThis.IsValid())
			{
				WeakThis->OnRelaxedTimerEvent();
			}
		}, DelayTime, false);
}

void UVMM_GameplayAbility_Locomotion::ClearRelaxed()
{

	UVMM_MontageLibrary::MontageStop(GetAnimInstanceFromActorInfo(), IdleMontage);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(RelaxedTimer);
}

/**
 * Handles idle break animation playback triggered by relaxed timer (executes when character is idle on ground).
 * 处理由放松计时器触发的待机动画播放（角色在地面待机时执行）
 */
void UVMM_GameplayAbility_Locomotion::OnRelaxedTimerEvent()
{
	// --------------------------
	// 1. Core Component Validation
	// 1. 核心组件校验
	// --------------------------

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check if movement component's character owner is valid
	// 验证NEON移动组件（角色移动状态的核心处理器）
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("运动组件为空，无法继续执行"));
		return;
	}

	// Skip if character is not on ground (idle break only plays in ground state)
	// 角色不在地面时跳过（待机仅在地面状态播放）
	if (!theMovementComp->IsMovingOnGround())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("角色不在地面移动，跳过处理"));
		return;
	}

	// Validate Animation Instance (required for montage creation/playback)
	// 验证动画实例（蒙太奇创建/播放的必要依赖）
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("动画实例为空，无法继续执行"));
		return;
	}

	// --------------------------
	// 2. Locomotion Data Validation
	// 2. 移动数据校验
	// --------------------------
	
	// Validate core locomotion data asset (contains idle break animation parameters)
	// 验证核心移动数据资源（包含待机动画参数）
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("运动数据(LocomotionData)为空！"));
		return;
	}

	// Validate AnimationChooser (required when chooser table locomotion mode is enabled)
	// 启用选择器表格移动模式时，验证动画选择器有效性
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("选择表(Chooser)为空！"));
		return;
	}

	// --------------------------
	// 3. Idle Break Parameters Calculation
	// 3. 待机参数计算
	// --------------------------
	
	// Create filter parameters for IDLEBREAKS status (no foot position restriction by default)
	// 创建待机状态的选择器过滤参数（默认无脚部位置限制）
	FChooserFilterParameters ChooserFilterParams_Idle = GetChooserFilterParameters(ELocomotionStatus::IDLEBREAKS,FChooserFootPositionSelection());

	// Evaluate idle break locomotion parameters (use Chooser or default IdleParams)
	// 评估待机移动参数（优先使用选择器，否则使用默认待机参数）
	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Idle);
	CurrentChooserFileterParam = ChooserFilterParams_Idle;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();

	/// Validate evaluated locomotion parameters (check curves/settings completeness)
	// 验证评估后的移动参数（检查曲线/配置完整性）
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("无效的运动参数(LocomotionParams)"));
		return;
	}

	// --------------------------
	// 4. Montage Preparation
	// 4. 蒙太奇准备
	// --------------------------

	// Create virtual skill parameter group (binds locomotion data and parameter index)
	// 创建虚拟技能参数组（关联移动数据与参数索引）
	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, theLocomotionParams->Index);

	// Initialize animation play rate and start position from parameters
	// 从移动参数初始化动画播放速率和起始位置
	float thePlayRate = theLocomotionParams->PlayRate;
	float theStartPosition = theLocomotionParams->StartPosition;
	
	// Clear existing idle montage bind events to avoid duplicate triggers
	// 清除已有的待机蒙太奇绑定事件（避免重复触发，原注释条件预留扩展）
	if (true/*LocomotionStatus == ELocomotionStatus::START*/)
	{
		UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), IdleMontage);
	}

	// --------------------------
	// 5. Montage Playback & Validation
	// 5. 蒙太奇播放与校验
	// --------------------------
	
	// Play idle break montage (PlaySkillMontage assigns value to PlayMontage)
	// 播放待机蒙太奇（PlaySkillMontage会为PlayMontage赋值）
	UAnimMontage* thePlayMontage = nullptr;
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::IDLEBREAKS, theSkillParamsGroup, thePlayMontage, thePlayRate, theStartPosition);

	// Exit if montage playback fails (returned INDEX_NONE)
	// 蒙太奇播放失败时退出（返回INDEX_NONE）
	if (MontageLocalID == INDEX_NONE)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("播放蒙太奇失败，返回INDEX_NONE"));
		return;
	}

	// --------------------------
	// 6. State Caching & Log Output
	// 6. 状态缓存与日志输出
	// --------------------------

	// Output debug log with montage playback information

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("响应并播放待机动画成功,  [进入待机的放松时间]%f, [运动状态] %s,  [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "),EntryRelaxedTime,
	   *UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
	   *GetNameSafe(thePlayMontage),
	   MontageLocalID,
	   *ChooserFilterParams_Idle.RotationMode.ToString(),
	   *ChooserFilterParams_Idle.Stance.ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Idle.AngleDirection).ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Idle.InputDirection).ToString()
	   );

	
	// Cache current idle montage and ID for subsequent state management
	// 缓存当前待机蒙太奇及ID，用于后续状态管理
	IdleMontage = thePlayMontage;
	LocomotionMontages.Add(ELocomotionStatus::IDLEBREAKS, {thePlayMontage, MontageLocalID});
}

#pragma region Movement
void UVMM_GameplayAbility_Locomotion::OnJumped()
{
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr || !theMovementComp->IsMovingOnGround())
	{
		return;
	}
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(theMovementComp->GetCharacterOwner());
	if (AvatarCharacter == nullptr || !AvatarCharacter->IsLocallyControlled())
	{
		return;
	}
	ResponseMovementJump(GetVirtualCharacterMovementComponentFromActorInfo(), ELocomotionStatus::JUMPSTART);
}

void UVMM_GameplayAbility_Locomotion::OnLandedCallback(const FHitResult& Hit)
{
	if (LocomotionStatus == ELocomotionStatus::JUMPLAND || LocomotionStatus == ELocomotionStatus::JUMPMOBILELAND)
	{
		return;
	}

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		return;
	}
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(theMovementComp->GetCharacterOwner());
	if (AvatarCharacter == nullptr || !AvatarCharacter->IsLocallyControlled())
	{
		return;
	}

	NEON_UE_LOG(AvatarCharacter, LogNeonHeroVmmJump, Verbose, TEXT("尝试响应移动跳跃逻辑"));
	
	ResponseMovementJump(theMovementComp, theMovementComp->HasPlayerInput() ? ELocomotionStatus::JUMPMOBILELAND : ELocomotionStatus::JUMPLAND);
}

void UVMM_GameplayAbility_Locomotion::OnFaceRotation(const float InDeltaSeconds, const FRotator InControlRotation)
{
	// Check the response condition
	if (CanResponseMovement() == false)
	{
		return;
	}

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		return;
	}
	
	if (!AvatarCharacter->IsLocallyControlled())
	{
		return;
	}
	
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		return;
	}

	// Check the movement mode is valid
	if (!theMovementComp->IsMovingOnGround())
	{
		return;
	}
	
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入移动折返逻辑，满足条件有：基于运动状态%s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());
	
	// Update response movement pivot animation
	if (UpdateMovementPivot(InDeltaSeconds))
	{
		return;
	}

	// Update turn in place
	if (UpdateTurnInPlace(InDeltaSeconds) == false)
	{
		// We should try update turn rate
	}

	UpdateMovementCircle(InDeltaSeconds);
}

void UVMM_GameplayAbility_Locomotion::OnCharacterRotationModeChanged(const ECharacterRotationMode InCharacterRotationMode, const ECharacterRotationMode InLastCharacterRotationMode)
{
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("移动组件无效"));
		return;
	}
	
	if (!AvatarCharacter->IsLocallyControlled())
	{
		return;
	}

	// TODO: ZLF Replace IsMovingOnGround()
	if (!theMovementComp->IsMovingOnGround() && !theMovementComp->IsFalling()
		&& theMovementComp->MovementMode != MOVE_Diving)
	{
		return;
	}

	if (UVMM_AnimInstance* theCustomAnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo()))
	{
		// Record Data Change Type
		theCustomAnimInstance->DataChangedType = ELocomotionDataChangedType::FromRotationModeChanged;
		
		if (theCustomAnimInstance->UpdateLocomotionData())
		{
			// If has update locomotion data, we should wait OnLocomotionDataChanged event.
			return;
		}
	}

	// Check the locomotion data is valid
	if (LocomotionData == nullptr)
	{
		return;
	}
	
	// Get current movement data
	const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	const EAngleDirection theMoveFootDirection = GetDesiredInputDirection();
	const ECardinalDirection theMoveDirection = theMovementComp->GetAdjustMovementCardinalDirection();
	const ECardinalDirection theLastMoveDirection = theMovementComp->GetMovementCardinalDirection();

	// Set rotation rate
// 	if (CVarVMM_EnableRootMotion.GetValueOnAnyThread())
// 	{
// 		theMovementComp->RotationRate.Yaw = LocomotionData->GetCircleIncrementalAngle(theGaitAxisRange, theMovementComp->CharacterBase->GetCharacterRotationMode(), theMoveDirection);
// 	}
// 
	// Response moving on ground now
	if (!theMovementComp->IsMovingOnGround() || !theMovementComp->HasValidPlayerInput())
	{
		return;
	}

	// Check the new movement direction is valid
	if (theMoveDirection == ECardinalDirection::Forward && theLastMoveDirection == ECardinalDirection::Forward
		&& (LocomotionStatus == ELocomotionStatus::START || LocomotionStatus == ELocomotionStatus::MOVING))
	{
		return;
	}

	// // Clear current montage bind event
	// UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());

	// Response movement state again
	if (UpdateMovementPivot() == false)
	{
		// Always check the moving weight is valid
		if (true || theMovementComp->Velocity.Size2D() > 100.f)
		{
			// Response stop... haven't other animation....


			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入停步, 原因: 更新移动折返失败; 当前角色信息: [运动状态] %s, [上次旋转模式] %s, [当前旋转模式] %s,  [姿态] %s, [步态] %s, [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
			   *theMovementComp->CharacterBase->LastRotationModeGameplayTag.GetTagLeafName().ToString(),
			   *theMovementComp->CharacterBase->CurrentRotationModeGameplayTag.GetTagLeafName().ToString(),
			   *theMovementComp->CharacterBase->CurrentStanceGameplayTag.GetTagLeafName().ToString(),
			   *theMovementComp->CharacterBase->GetCurrentGaitGameplayTag().ToString(),
			   *UEnum::GetDisplayValueAsText(theMovementComp->MovementDirection).ToString(),
			   *UEnum::GetDisplayValueAsText(theMovementComp->InputDirection).ToString()
			   );

			ResponseMovementStop(CurrentGait, AvatarCharacter->GetLastRotationModeGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal() ? ECardinalDirection::Forward : theLastMoveDirection);

			// Try lock rotation input, can't bank rotation
// 			if (bLockRotationInput == false)
// 			{
// 				bLockRotationInput = true;
// 				theMovementComp->SetIgnoreRotationInput(true);
// 			}
		}
		else
		{
			ResponseMovementLoop(CurrentGait, theMoveDirection);
		}
	}
}

void UVMM_GameplayAbility_Locomotion::OnMovementModeChange(ACharacter* InCharacter, EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	check(InCharacter);

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}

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

	if (AvatarCharacter == nullptr || !AvatarCharacter->IsLocallyControlled())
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
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("Invalid last movement mode tag: %d"), int32(PrevMovementMode));
	}

	// NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Log, TEXT("ZLF->UVMM_GameplayAbility_Locomotion::OnMovementModeChange, Character:%s, Role:%d, RemoteRole:%d, PrevMovementMode:%d, theMovementMode:%d, GFrameCounter:%lld"),
	//	*InCharacter->GetName(), InCharacter->GetLocalRole(), InCharacter->GetRemoteRole(), PrevMovementMode, theMovementMode, GFrameCounter);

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
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("Invalid movement mode tag: %d"), int32(theMovementMode));
	}

	if (!theMovementComp->IsMovingOnGround())
	{
		ClearRelaxed();
	}

	// Response falling mode
	if (theMovementMode == EMovementMode::MOVE_Falling)
	{
		// If is playing procedural jump start animation, we should wait jump apex callback.
		// if (theMovementComp->bNotifyApex/* && UVMM_MontageLibrary::GetMontageIsPlaying(GetAnimInstanceFromActorInfo(), JumpMontage)*/)
		// {
		// 	return;
		// }
		//
		// // UnCrouch
		// InCharacter->UnCrouch();


		if (!theAbilityComponent->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementDive()))
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonHeroVmmJump, Verbose, TEXT("尝试响应移动跳跃逻辑 - JumpFalling状态"));
			ResponseMovementJump(theMovementComp, ELocomotionStatus::JUMPFALLING);
		}
	}
	else if (theMovementComp->IsMovingOnGround() && PrevMovementMode == MOVE_Jumping && LocomotionStatus == ELocomotionStatus::JUMPSTART)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonHeroVmmJump, Verbose, TEXT("尝试响应移动跳跃逻辑 - JumpMobileLand状态或者JumpLand状态"));
		ResponseMovementJump(theMovementComp, theMovementComp->HasPlayerInput() ? ELocomotionStatus::JUMPMOBILELAND : ELocomotionStatus::JUMPLAND);
	}
	else if (PrevMovementMode == MOVE_Flying && theMovementMode == MOVE_Walking)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonHeroVmmJump, Verbose, TEXT("尝试响应移动跳跃逻辑 - JumpMobileLand状态或者JumpLand状态"));
		ResponseMovementJump(theMovementComp, theMovementComp->HasPlayerInput() ? ELocomotionStatus::JUMPMOBILELAND : ELocomotionStatus::JUMPLAND);
	}
}

#pragma endregion


#pragma region Gait

/**
 * Handles response logic when character gait changes (e.g., walk → run), including component validation,gait transition animation selection, montage playback, and motion warping configuration.
 * 处理角色步态变化（如走→跑）时的响应逻辑，包括组件验证、步态切换动画筛选、蒙太奇播放及运动扭曲配置
 * @param InCharacter The character whose gait has changed (target for gait transition logic). 步态发生变化的角色（步态切换逻辑的目标对象）
 */
void UVMM_GameplayAbility_Locomotion::OnGaitChanged(ACharacter* InCharacter)
{
	// --------------------------
	// 1. Validate core components
	// --------------------------

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Get and validate UVMM animation instance
	// 获取并验证UVMM动画实例
	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：UVMM动画实例无效"));
		return;
	}

	// Determine which locomotion data to use: last data if changed from data update, else current data
	// 确定使用的运动数据：若从数据变化触发步态切换则用上次数据，否则用当前数据
	const UVMM_LocomotionData* AnimData = bGaitChangedFromDataChanged ? LastLocomotionData : LocomotionData;
	if (AnimData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动数据无效（bGaitChangedFromDataChanged=%d）"),bGaitChangedFromDataChanged);
		return;
	}

	// Validate character ownership and local control (only locally controlled chars trigger transition)
	// 验证角色归属与本地控制（仅本地控制角色触发步态切换）
	if (InCharacter == nullptr || !InCharacter->IsLocallyControlled())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：角色非本地控制，不触发步态切换"));
		return;
	}
	
	// Get and validate Neon movement component 
	// 获取并验证Neon运动组件
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("错误：Neon角色运动组件无效"));
		return;
	}

	// --------------------------
	// 2. Filter invalid states
	// --------------------------

	// Skip transition if character is in jump-related states (avoid interrupting jump animations)
	// 若角色处于跳跃相关状态（跳跃下落/着陆），跳过切换（避免打断跳跃动画）
	if (LocomotionStatus == ELocomotionStatus::JUMPMOBILELAND
		|| LocomotionStatus == ELocomotionStatus::JUMPFALLING
		|| LocomotionStatus == ELocomotionStatus::JUMPSTART
		|| LocomotionStatus ==ELocomotionStatus::JUMPLAND)
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：当前状态为跳跃相关（%s），不触发步态切换 "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());

		return;
	}
	
	// Skip transition if character is not on ground or sliding (unstable movement states)
	// 若角色不在地面或正在滑动（不稳定运动状态），跳过切换
	if (!theMovementComp->IsMovingOnGround())
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：角色不在地面（%d）"),theMovementComp->IsMovingOnGround());

		return;
	}

	// Skip transition if no valid input and not diving (no movement intent)
	// 若无有效输入且未俯冲（无移动意图），跳过切换
	if (!theMovementComp->HasValidPlayerInput() && !AvatarCharacter->GetNeonCharacterState().bDive)
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：无有效输入（%d）且未俯冲（%d） "),theMovementComp->HasValidPlayerInput(), AvatarCharacter->GetNeonCharacterState().bDive);

		return;
	}

	// --------------------------
	// 3. Get gait transition data
	// --------------------------

	// Get Gait Transition Data
	// 获取步态转换数据
	const FGameplayTag LastGait = theMovementComp->CharacterBase->GetLastGaitGameplayTag();				// 上一次步态标签（如Walk）
	const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();		// 当前步态标签（如Run）
	const EAngleDirection theMoveFootDirection = GetDesiredInputDirection();							// 脚部期望方向（左/右）
	const ECardinalDirection theMoveDirection = theMovementComp->GetAdjustMovementCardinalDirection();	// 调整后移动方向（前/后）
	const EInputDirection theInputDirection = theMovementComp->InputDirection;							// 原始输入方向
	// 调整后输入方向：轴向旋转模式下强制为向前，否则用原始输入方向
	const EInputDirection theAdjustInputDirection = theMovementComp->CharacterBase->IsPivotalRotationMode4GameplayTag()
		? EInputDirection::Forward
		: theMovementComp->InputDirection;

	// --------------------------
	// 4. Handle rotation mode logic
	// --------------------------

	// @TODO: Targeted rotation mode logic (temporarily disabled, set to false)
	// 目标朝向旋转模式逻辑（暂不启用，强制为false）
	if (/*theMovementComp->CharacterBase->IsTargetedRotationMode()*/false)
	{
		theMovementComp->PhysicsLocallyRotation(FLT_MAX);
	}
	// Pivotal rotation mode (default: use transition animation)
	// 枢轴旋转模式（默认：使用切换动画）
	else
	{
		float theSearchPosition = 0.f;	// 最优姿势匹配的播放位置（由ComparePose输出）
		// 判断是否为“瞄准转放松”场景：数据变化触发+当前帧更新旋转模式+上次模式为目标朝向
		bool bIsAimToRlx = bGaitChangedFromDataChanged
			&& AvatarCharacter->UpdateCharacterRotationModeFrame == GFrameCounter
			&& AvatarCharacter->LastCharacterRotationMode == ECharacterRotationMode::Targeted;

		// 确定动画输入方向：瞄准转放松用原始输入方向，飞扑时用原始方向，否则用调整后方向
		EInputDirection theAnimatedInputDirection = bIsAimToRlx ? theInputDirection : theAdjustInputDirection;
		if (AvatarCharacter->GetNeonCharacterState().bDive)
		{
			theAnimatedInputDirection = theInputDirection;
		}

		// --------------------------
		// 4.1 Get left/right foot transition params
		// --------------------------
	
		// Left Foot (LF) gait transition params: filter for left foot selection (index 0)
		// 左脚（LF）步态切换参数：筛选左脚配置（索引0）
		FChooserFilterParameters ChooserFilterParams_GaitTransition_LF = GetChooserFilterParameters(ELocomotionStatus::GAITTRANSITION, FChooserFootPositionSelection(true, 0));
		const FLocomotionParams* LocomotionParams_LF = UVMM_Library::EvaluateChooserLocomotionParams(AnimData->AnimationChooser, ChooserFilterParams_GaitTransition_LF);
		
		// Right Foot (RF) gait transition params: filter for right foot selection (index 1)
		// 右脚（RF）步态切换参数：筛选右脚配置（索引1）
		FChooserFilterParameters ChooserFilterParams_GaitTransition_RF = GetChooserFilterParameters(ELocomotionStatus::GAITTRANSITION, FChooserFootPositionSelection(true, 1));
		const FLocomotionParams* LocomotionParams_RF = UVMM_Library::EvaluateChooserLocomotionParams(AnimData->AnimationChooser, ChooserFilterParams_GaitTransition_RF);

		// Compare LF/RF params and select optimal pose (updates theSearchPosition)
		// 对比左右脚参数，选择最优姿势（更新theSearchPosition）
		const FLocomotionParams* theLocomotionParams = ComparePose({ LocomotionParams_LF, LocomotionParams_RF}, theSearchPosition);

		CurrentChooserFileterParam = theLocomotionParams == LocomotionParams_LF ? ChooserFilterParams_GaitTransition_LF : ChooserFilterParams_GaitTransition_RF;
		CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();

		// --------------------------
		// 4.2 Adjust params based on active montage
		// --------------------------

		// Get active locomotion montage instance (for curve validation)
		// 获取当前激活的运动蒙太奇实例（用于曲线验证）
		if (FAnimMontageInstance* ActivateMontageIns = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, GetLocomotionMontage()))
		{
			// @TODO: haven't aim to sprint now
			// @TODO: Pivotal rotation mode: skip if anim layer weight not full (avoid incomplete transitions)
			// 轴向旋转模式：若动画层权重未达满值则跳过（避免未完成的切换）
			if (AvatarCharacter->IsPivotalRotationMode4GameplayTag())
			{
				bool bHasAnimLayerWeightCurve = false;
				// 获取动画层权重曲线值（判断当前层是否稳定）
				float AnimLayerWeightValue = UVMM_CurveLibrary::GetCurveValueFromMontage(ActivateMontageIns->Montage, "AnimLayerWeight", ActivateMontageIns->GetPosition(), bHasAnimLayerWeightCurve);
				if (bHasAnimLayerWeightCurve && !FAnimWeight::IsFullWeight(AnimLayerWeightValue))
				{
					NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：动画层权重(%.2f)未达满值，不触发步态切换 "),AnimLayerWeightValue);
					return;
				}
			}

			// Check if active montage has YawRotation curve (0-0.4s range) to determine turn direction
			// 检查激活蒙太奇是否有YawRotation曲线（0-0.4秒范围），用于判断转向方向
			bool bActivateTurnRight = false;
			if (UVMM_CurveLibrary::HasRotationCurve(ActivateMontageIns->Montage, "YawRotation", FVector2d(0.f, 0.4f), bActivateTurnRight))
			{
				// Adjust params: select LF/RF based on turn direction match
				// 调整参数：根据转向方向匹配选择左脚/右脚参数
				bool bTurnRight_LF = false;
				// Check if LF params have YawRotation curve (same range)
				// 检查左脚参数是否有YawRotation曲线（同范围）
				if (LocomotionParams_LF && UVMM_CurveLibrary::HasRotationCurve(Cast<UAnimSequence>(LocomotionParams_LF->Asset), "YawRotation", FVector2d(0.f, 0.4f), bTurnRight_LF))
				{
					// 激活蒙太奇与左脚转向方向一致 → 选右脚参数；反之选左脚
					if (bActivateTurnRight == bTurnRight_LF)
					{
						theLocomotionParams = LocomotionParams_RF;
					}
					else
					{
						theLocomotionParams = LocomotionParams_LF;
					}
				}
				// Fallback: skip if LF params are null and rotation curve not full weight
				// 降级处理：左脚参数为空且旋转曲线未达满值则跳过
				else if (AvatarCharacter->IsPivotalRotationMode4GameplayTag())
				{
					// @TODO:
					// 检查当前运动蒙太奇的YawRotationAlpha曲线值是否达到满值
					bool bHasCurveData = false;
					const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(GetLocomotionMontage(), "YawRotationAlpha", ActivateMontageIns->GetPosition(), bHasCurveData);
					if (!FAnimWeight::IsFullWeight(theCurveValue))
					{
						NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：YawRotationAlpha曲线值(%.2f)未达满值，不触发步态切换 "),theCurveValue);
						return;
					}
				}
			}
		}
		
		// --------------------------
		// 4.3 Reset search position if changed from data update
		// --------------------------

		// TODO
		// 若从数据变化触发步态切换，重置搜索位置（避免旧位置影响新动画）
		if (bGaitChangedFromDataChanged)
		{
			theSearchPosition = 0.f;
		}

		// --------------------------
		// 4.4 Play gait transition montage
		// --------------------------

		// 判断运动参数是否有效
		if (theLocomotionParams && theLocomotionParams->IsValid())
		{
			// Create skill parameter group (associate anim data with params index)
			// 创建技能参数组（关联动画数据与参数索引）
			 const FVirtualSkillParamsGroup theSkillParamsGroup(AnimData, theLocomotionParams->Index);
			
			// Calculate montage start position: max of default start & optimal search position
			// 计算蒙太奇起始位置：取默认起始位置与最优搜索位置的最大值
			float thePlayRate = theLocomotionParams->PlayRate;
			float theStartPosition = FMath::Max(theLocomotionParams->StartPosition, theSearchPosition);

			// Set trajectory status (mark as gait transition for subsequent logic)
			// 设置轨迹状态（标记为步态切换，供后续逻辑识别）
			TrajectoryGait = CurrentGait;
			TrajectoryLocomotionStatus = ELocomotionStatus::GAITTRANSITION;

			// Clear existing bind events for current locomotion montage (avoid duplicates)
			// 清理当前运动蒙太奇的绑定事件（避免重复事件）
			UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());

			// Play gait transition montage and get local ID
			// 播放步态切换蒙太奇并获取本地ID
			UAnimMontage* thePlayMontage = nullptr;
			const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::GAITTRANSITION, theSkillParamsGroup, thePlayMontage, thePlayRate, theStartPosition, LocomotionData);

			// If play fails, reset trajectory status and return
			// 若播放失败，重置轨迹状态并返回
			if (MontageLocalID == INDEX_NONE)
			{
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：播放步态切换蒙太奇失败，本地ID无效 "));
				TrajectoryGait.Reset();
				TrajectoryLocomotionStatus.Reset();
				return;
			}

			// --------------------------
			// 4.5 motion warping
			// --------------------------
			
			// Add motion warping target (ensure smooth rotation during transition)
			// 添加运动扭曲目标（确保切换过程中旋转平滑）
            if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
            {
            	FMotionWarpingTarget WarpingTarget;
            	WarpingTarget.Name = "Locomotion"; // 与动画通知的扭曲目标名一致
            	WarpingTarget.Location = AvatarCharacter->GetActorLocation(); // 使用当前位置
            	// 扭曲旋转：枢轴模式下用期望输入旋转，否则用角色朝向旋转（归零Roll/Pitch）
            	WarpingTarget.Rotation = AvatarCharacter->IsPivotalRotationMode4GameplayTag()
            		? GetDesiredInputRotation()
            		: FRotator(0.f, AvatarCharacter->GetLookingRotation().Yaw, 0.f);
            	// 缓存目标旋转（供后续检查）
            	TargetGaitTransitionRotation = WarpingTarget.Rotation;	
            	//UKismetSystemLibrary::DrawDebugArrow(this, WarpingTarget.Location, WarpingTarget.Location + WarpingTarget.Rotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 5.f, 2.f);
            	// 更新扭曲目标
            	WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
            }
			
			// --------------------------
			// 4.6 Post-playback adjustments & Debug log 
			// --------------------------

			// Reset trajectory status (transition montage blends out; avoid residual state)
			// 重置轨迹状态（切换蒙太奇淡出，避免残留状态）
			TrajectoryGait.Reset();
			TrajectoryLocomotionStatus.Reset();

			// Cache gait transition data (for subsequent logic)
			// 缓存步态切换数据（供后续逻辑使用）
			ResponseTransitionFrame = GFrameCounter;					// 记录切换帧号
			GaitTransitionMontage = thePlayMontage;						// 缓存步态切换蒙太奇
			LocomotionMontages.Add(ELocomotionStatus::GAITTRANSITION, {thePlayMontage, MontageLocalID});	// 添加到蒙太奇映射表
			ActivatedInputDirection = theMovementComp->InputDirection;	// 缓存激活时输入方向
			SetLocomotionStatus(ELocomotionStatus::GAITTRANSITION);		// 更新运动状态为步态切换

			// Output visual log for gait transition (debug playback details)
			// 输出步态切换视觉日志（调试播放详情）

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("响应并播放步态切换成功,  [运动状态] %s,  [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [旋转模式] %s,  [姿态] %s,  [步态切换] %s,  [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
			   *GetNameSafe(thePlayMontage),
			   MontageLocalID,
			   *ChooserFilterParams_GaitTransition_LF.RotationMode.ToString(),
			   *ChooserFilterParams_GaitTransition_LF.Stance.ToString(),
			   *ChooserFilterParams_GaitTransition_LF.GaitTransition.ToString(),
			   *UEnum::GetDisplayValueAsText(ChooserFilterParams_GaitTransition_LF.AngleDirection).ToString(),
			   *UEnum::GetDisplayValueAsText(ChooserFilterParams_GaitTransition_LF.InputDirection).ToString()
			   );

			
			// 步态过渡存在原地的动画，比如飞扑靶向起身，美术表示后续再出资源，这个版本需要清理缓存输入，避免response movement direction失败
			if (theLocomotionParams->GetCustomParamPtr<FClearActivateInputDirectionParam>())
			{
				ActivatedInputDirection = EInputDirection::MAX;
			}

			// --------------------------
			// 4.7 Handle data-changed specific logic
			// --------------------------
			
			// Revert the before animation layer weight
			// 恢复动画层权重至动画前状态
			if (bGaitChangedFromDataChanged)
			{
				// Cast to UVMM anim instance
				// 转换为UVMM动画实例
				if (UVMM_AnimInstance* theCustomAnimInstance = Cast<UVMM_AnimInstance>(AnimInstance))
				{
					bool bHasRotationCurve = false;
					// 获取YawRotation曲线在0.2秒处的值（判断是否需要旋转锁定）
					float YawRotationCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(thePlayMontage, "YawRotation", 0.2f, bHasRotationCurve);

					// If rotation curve exists: lock rotation input and delay remove blocked tags
					// 若存在旋转曲线：锁定旋转输入并延迟移除阻塞标签（解决动画通知延迟）
					if (bHasRotationCurve)
					{
						//10_31注释掉
						// bLockRotationInput = true;
						// theMovementComp->SetIgnoreRotationInput(true);	// 忽略用户旋转输入
						
						// 解决动画通知延迟一帧的问题
						if (UWorld* World = GetWorld())
						{
							// Add blocked tags to prevent unintended ability activation
							// 添加阻塞标签，防止意外技能激活
							if (UAbilitySystemComponent* AbilityComponent = GetAbilitySystemComponentFromActorInfo_Ensured())
							{
								theMovementComp->SetIgnoreRotationInput(true);
								AbilityComponent->AddLooseGameplayTags(ActivationBlockedTags);
							}

							// Set 0.01s timer to remove blocked tags (fixes 1-frame notification delay)
							// 设置0.01秒定时器移除阻塞标签（解决1帧通知延迟问题）
							TWeakObjectPtr<UVMM_GameplayAbility_Locomotion> WeakThis = this;
							GetWorld()->GetTimerManager().SetTimer(AutoStopTimerHandle, [WeakThis]
								{
									if (WeakThis.IsValid())
									{
										if (UNeonCharacterMovementComponentBase* MovementComp = WeakThis->GetVirtualCharacterMovementComponentFromActorInfo())
										{
											MovementComp->SetIgnoreRotationInput(false);
										}
										if (UAbilitySystemComponent* AbilityComponent = WeakThis->GetAbilitySystemComponentFromActorInfo_Ensured())
										{
											AbilityComponent->RemoveLooseGameplayTags(WeakThis->ActivationBlockedTags);
										}
									}
								}, 0.01f, false);
							// 设置定时器后提前退出
							return;  
						}
					}
					// Lerp anim layer weight to 0 (revert to default layer)
					// 线性插值动画层权重到0（恢复默认层）
					theCustomAnimInstance->LerpAnimLayerWeight(0.f);
				}
			}
			// 成功切换后退出
			return; 
		}
	}

#if 0
	// Get the gait attribute data
	const FLocomotionGaitAttributeData* theGaitAttributeData = AnimData->GetGaitAttributeData(theGaitAxisRange.X, theLastGaitAxis);
	if (theGaitAttributeData)
	{
		// Gait up
		if (theGaitAxisRange.X > theLastGaitAxis)
		{
			if (theGaitAttributeData->bResponseMovementStartInUp)
			{
				ResponseMovementStart(theGaitAxisRange, theMoveFootDirection, theMoveDirection);
				return;
			}
			else if (theGaitAttributeData->bResponseMovementStartInDown)
			{
				ResponseMovementStop(FIntPoint(theLastGaitAxis, theGaitAxisRange.Y), theMoveDirection);
				return;
			}
		}
		else
		{
			if (theGaitAttributeData->bResponseMovementStartInDown)
			{
				ResponseMovementStart(theGaitAxisRange, theMoveFootDirection, theMoveDirection);
				return;
			}
			else if (theGaitAttributeData->bResponseMovementStopInDown)
			{
				ResponseMovementStop(FIntPoint(theLastGaitAxis, theGaitAxisRange.Y), theMoveDirection);
				return;
			}
		}
	}
#endif

	// --------------------------
	// 5. Fallback: Re-activate current locomotion state
	// --------------------------
	
	// If transition params are invalid, re-activate current locomotion state
	// 若切换参数无效，重新激活当前运动状态
	switch (LocomotionStatus)
	{
	case ELocomotionStatus::START:
#if 1
		// Stop active locomotion montage (restart start state)
		// 停止当前运动蒙太奇（重启起步状态）
		StopSkillMontage(GetLocomotionMontageNetworkID(LocomotionStatus));
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("fallback：当前状态为起步，停止蒙太奇重启 "));
#else
		ResponseMovementStart(theGaitAxisRange, theMoveFootDirection, theMoveDirection);
#endif
		return;

	case ELocomotionStatus::MOVING:
	case ELocomotionStatus::CIRCLE:
		// Re-activate movement loop (ensure consistent motion)
		// 重新激活移动循环（确保运动连贯）
		ResponseMovementLoop(CurrentGait, theMoveDirection);
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("fallback：当前状态为移动/循环，调用移动循环 "));
		return;
	}
}

const FLocomotionParams* UVMM_GameplayAbility_Locomotion::ComparePose(const TArray<const FLocomotionParams*>& MultiParams, float& OutPos) const
{
	if (MultiParams.IsEmpty())
	{
		return nullptr;
	}

	// Check the animation instance is valid
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (theAnimInstance == nullptr)
	{
		return MultiParams[0];
	}

	check(LocomotionData);

	TArray<FName> PoseSearchBoneNames;
	PoseSearchBoneNames.Reset(LocomotionData->PoseSearchBones.Num());
	for (const FBoneReference& Bone : LocomotionData->PoseSearchBones)
	{
		PoseSearchBoneNames.Add(Bone.BoneName);
	}

	float BestPos = 0.f;
	float BestCost = FLT_MAX;
	const FLocomotionParams* BestParams = MultiParams[0];

	for (const FLocomotionParams* Params : MultiParams)
	{
		if (!Params || !Params->IsValid())
		{
			continue;
		}

		float COST = FLT_MAX;
		const float POS = UVMM_PoseSearchLibrary::TrajectoryPose(theAnimInstance, Params->GetSearchAsset(), Params->SearchRanges, PoseSearchBoneNames, COST);

		if (POS >= 0.f && COST < BestCost)
		{
			BestPos = POS;
			BestCost = COST;
			BestParams = Params;
		}
	}

	OutPos = BestPos;

	return BestParams;
}

#pragma endregion


#pragma region Transition
/**
 * Handles locomotion data transition logic (plays transition animation between different locomotion data assets).
 * 处理移动数据过渡逻辑（在不同移动数据资源间播放过渡动画）
 * @return true if transition animation plays successfully; false if any validation/execution fails. 过渡动画播放成功返回true；任一校验/执行步骤失败返回false
 */
bool UVMM_GameplayAbility_Locomotion::ResponseDataTransition()
{
	// --------------------------
	// 1. Core Component Validation
	// 1. 核心组件校验
	// --------------------------

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// Validate Animation Instance (required for transition montage playback)
	// 验证动画实例（过渡蒙太奇播放的必要依赖）
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return false;
	}

	// --------------------------
	// 2. Failure Handler Definition
	// 2. 失败处理逻辑定义
	// --------------------------

	// Local function
	// Local lambda for transition failure (restores animation layer weight)
	// 过渡失败的局部处理逻辑（恢复动画层权重）
	auto OnFailed = [&]()
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("过渡失败：执行恢复逻辑"));
		// Revert the before animation layer weight
		//theAnimInstance->RevertBeforeLayerWeight();
	};

	// --------------------------
	// 3. Character & Locomotion Data Validation
	// 3. 角色与移动数据校验
	// --------------------------
	
	// Validate Ability System Component and check transition blocking tags
	// 验证技能系统组件，检查过渡阻断标签
	if (UAbilitySystemComponent* theAbilityComponent = GetAbilitySystemComponentFromActorInfo_Ensured())
	{
		const bool bHasBlockTag = theAbilityComponent->HasAnyMatchingGameplayTags(DataTransitionBlockedTags);
		if (bHasBlockTag)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：技能系统组件存在过渡阻断标签"),IgnoreStartTagCount);
			return false;
		}
	}

	// Validate Last Locomotion Data (previous locomotion state for transition)
	// 验证上一个移动数据（过渡的起始移动状态）
	if (LastLocomotionData == nullptr)
	{
		OnFailed();
		const FString RotationModeStr = AvatarCharacter->IsTargetedRotationMode4GameplayTag() ? TEXT("Targeted") : TEXT("Pivoted");
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：上一个移动数据(LastLocomotionData)无效。角色：%s，旋转模式：%s，姿态标签：%s，角度方向：%s"),
					*AvatarCharacter->GetName(),
					*RotationModeStr,
					*AvatarCharacter->GetCurrentStanceGameplayTag().GetTagName().ToString(),
					*UVMM_Library::GetAngleDirectionString(GetDesiredInputDirection()));
		return false;
	}

	// Validate AnimationChooser for LastLocomotionData (required if chooser table is enabled)
	// 上一个移动数据启用选择器表格时，验证动画选择器有效性
	if (!LastLocomotionData->CanUseChooserTableLocomotionData())
	{
		OnFailed();
		const FString RotationModeStr = AvatarCharacter->IsTargetedRotationMode4GameplayTag() ? TEXT("Targeted") : TEXT("Pivoted");
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：上一个移动数据的动画选择器无效。角色：%s，旋转模式：%s，姿态标签：%s，角度方向：%s"),
			*AvatarCharacter->GetName(),
			*RotationModeStr,
			*AvatarCharacter->GetCurrentStanceGameplayTag().GetTagName().ToString(),
			*UVMM_Library::GetAngleDirectionString(GetDesiredInputDirection()));
		return false;
	}

	// Validate Current Locomotion Data (target locomotion state for transition)
	// 验证当前移动数据（过渡的目标移动状态）
	if (LocomotionData == nullptr)
	{
		OnFailed();
		const FString RotationModeStr = AvatarCharacter->IsTargetedRotationMode4GameplayTag() ? TEXT("Targeted") : TEXT("Pivoted");
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：当前移动数据(LocomotionData)无效。角色：%s，旋转模式：%s，姿态标签：%s，角度方向：%s"),
			*AvatarCharacter->GetName(),
			*RotationModeStr,
			*AvatarCharacter->GetCurrentStanceGameplayTag().GetTagName().ToString(),
			*UVMM_Library::GetAngleDirectionString(GetDesiredInputDirection()));
		return false;
	}

	// Validate AnimationChooser for LocomotionData (required if chooser table is enabled)
	// 当前移动数据启用选择器表格时，验证动画选择器有效性
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		OnFailed();
		const FString RotationModeStr = AvatarCharacter->IsTargetedRotationMode4GameplayTag() ? TEXT("Targeted") : TEXT("Pivoted");
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：当前移动数据的动画选择器无效。角色：%s，旋转模式：%s，姿态标签：%s，角度方向：%s"),
			*AvatarCharacter->GetName(),
			*RotationModeStr,
			*AvatarCharacter->GetCurrentStanceGameplayTag().GetTagName().ToString(),
			*UVMM_Library::GetAngleDirectionString(GetDesiredInputDirection()));
		return false;
	}
	
	// --------------------------
	// 4. Transition Parameters Calculation
	// 4. 过渡参数计算
	// --------------------------

	// Calculate target rotation (use control rotation for targeted mode, input rotation for pivoted mode)
	// 计算目标旋转（锁定模式用控制旋转， pivot模式用输入旋转）
	FRotator TargetRotation = AvatarCharacter->IsTargetedRotationMode4GameplayTag() ? AvatarCharacter->GetControlRotation() : GetDesiredInputRotation();
	TargetRotation.Roll = 0.f;
	TargetRotation.Pitch = 0.f;

	// Create filter parameters for TRANSITION status (no foot position restriction by default)
	// 创建过渡状态的选择器过滤参数（默认无脚部位置限制）
	FChooserFilterParameters ChooserFilterParams_Transition = GetChooserFilterParameters(ELocomotionStatus::TRANSITION, FChooserFootPositionSelection());

	// Evaluate transition locomotion parameters via LastLocomotionData's AnimationChooser
	// 通过上一个移动数据的动画选择器评估过渡移动参数
	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LastLocomotionData->AnimationChooser, ChooserFilterParams_Transition) ;

	CurrentChooserFileterParam = ChooserFilterParams_Transition;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();

	// Validate evaluated transition parameters
	// 验证评估后的过渡参数
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{
		OnFailed();
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：过渡参数无效。上一个移动数据：%s，当前移动数据：%s"),
			*LastLocomotionData->GetDataName().ToString(),
			*LocomotionData->GetDataName().ToString());
		return false;
	}
	
	// --------------------------
	// 5. Transition Montage Preparation
	// 5. 过渡蒙太奇准备
	// --------------------------
	
	// Create virtual skill parameter group (binds last locomotion data and parameter index)
	// 创建虚拟技能参数组（关联上一个移动数据与参数索引）
	const FVirtualSkillParamsGroup theSkillParamsGroup(LastLocomotionData, theLocomotionParams->Index);

	// Initialize animation play rate and start position from parameters
	// 从过渡参数初始化播放速率和起始位置
	float thePlayRate = theLocomotionParams->PlayRate;
	float theStartPosition = theLocomotionParams->StartPosition;

	// @TODO: Sync transition start position for player-controlled targeted rotation mode
	// 玩家控制且处于锁定旋转模式时，同步过渡起始位置（LastLocomotionData->bSyncTransitionPos需启用）
	if (AvatarCharacter->IsPlayerControlled() && AnimInstance && AvatarCharacter->IsTargetedRotationMode4GameplayTag() && LastLocomotionData->bSyncTransitionPos)
	{
		if (FAnimMontageInstance* LastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, TransitionMontage))
		{
			// Get "AnimLayerWeight" curve value from last transition montage
			// 从上一个过渡蒙太奇获取"AnimLayerWeight"曲线值
			bool bHasCurveData = false;
			const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(TransitionMontage, "AnimLayerWeight", LastMontageInstance->GetPosition(), bHasCurveData);
			// Map curve value (0-1) to start position (0-0.25) for smooth sync
			// 将曲线值（0-1）映射为起始位置（0-0.25），实现平滑同步
			theStartPosition = FMath::GetMappedRangeValueClamped(FVector2D(0.f, 1.f), FVector2D(0.f, 0.25f), theCurveValue);
		}
	}

	// Create dynamic transition montage from locomotion parameters
	// 根据过渡参数创建动态过渡蒙太奇
	UAnimMontage* thePlayMontage = UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(AnimInstance, theLocomotionParams);
	if (thePlayMontage == nullptr)
	{
		OnFailed();
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：创建过渡蒙太奇失败"));
		return false;
	}

	// --------------------------
    // 6. Montage Playback & Motion Warping
    // 6. 蒙太奇播放与运动扭曲
    // --------------------------
    	
	// Play transition montage (pass target locomotion data for state update)
	// 播放过渡蒙太奇（传入目标移动数据用于状态更新）
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::TRANSITION, theSkillParamsGroup, thePlayMontage, thePlayRate, theStartPosition, LocomotionData);

	// Exit if montage playback fails
	// 蒙太奇播放失败时退出
	if (MontageLocalID == INDEX_NONE)
	{
		OnFailed();
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：过渡蒙太奇播放失败"));
		return false;
	}
	
	//@FZJ:避免配表，给所有带旋转的transition自动开启motion warping
	const FTransform MotionTransform = UMotionWarpingUtilities::ExtractRootMotionFromAnimation(theLocomotionParams->Asset, theStartPosition, theLocomotionParams->Asset->GetPlayLength());

	//if (!theLocomotionParams->AnimatedRotation.IsNearlyZero(UE_KINDA_SMALL_NUMBER))
	if (FMath::Abs(MotionTransform.Rotator().Yaw)> 5.f)
	{
		if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
		{
			FMotionWarpingTarget WarpingTarget;
			WarpingTarget.Name = "Locomotion";
			WarpingTarget.Location = AvatarCharacter->GetActorLocation();
			WarpingTarget.Rotation = TargetRotation;
			//UKismetSystemLibrary::DrawDebugArrow(this, WarpingTarget.Location, WarpingTarget.Location + WarpingTarget.Rotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 5.f, 2.f);
			WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
		}
	}

	// Stop idle montage to avoid animation conflict during transition
	// 停止待机蒙太奇，避免过渡期间动画冲突
	UVMM_MontageLibrary::MontageStop(GetAnimInstanceFromActorInfo(), IdleMontage);

	// --------------------------
	// 7. State Caching & Log Output
	// 7. 状态缓存与日志输出
	// --------------------------
	
	// Cache transition state for subsequent management
	// 缓存过渡状态用于后续管理
	TransitionMontage = thePlayMontage;
	ResponseTransitionFrame = GFrameCounter;
	LocomotionMontages.Add(ELocomotionStatus::TRANSITION, {thePlayMontage, MontageLocalID});
	SetLocomotionStatus(theLocomotionParams->LocomotionStatus);

	// Output visual log for gait transition (debug playback details)
	// 输出数据过渡视觉日志（调试播放详情）

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("响应并播放数据过渡成功,  [运动状态] %s,  [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [旋转模式] %s,  [姿态] %s,  [步态切换] %s,  [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
	   *GetNameSafe(thePlayMontage),
	   MontageLocalID,
	   *ChooserFilterParams_Transition.RotationMode.ToString(),
	   *ChooserFilterParams_Transition.Stance.ToString(),
	   *ChooserFilterParams_Transition.GaitTransition.ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Transition.AngleDirection).ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Transition.InputDirection).ToString()
	   );


	// Return the result
	return MontageLocalID != INDEX_NONE;
}
#pragma endregion


#pragma region Turn
bool UVMM_GameplayAbility_Locomotion::CanChangeTurn(const UVMM_LocomotionData* InData, const FLocomotionParams* InParams, bool* OutResult /*= nullptr*/, float* OutBlendTime /*= nullptr*/)
{
	// Check the ability system component is valid
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent == nullptr)
	{
		return false;
	}

	// Check the animation instance is valid
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (theAnimInstance == nullptr)
	{
		return false;
	}

	// Check last montage instance isvalid
	FAnimMontageInstance* theLastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, TurnMontage);
	if (theLastMontageInstance == nullptr)
	{
		return true;
	}

	// Calculate the montage play state
	if (!theLastMontageInstance->IsPlaying())
	{
		return true;
	}

#if 0
	// Check the params data is valid
	if (SkillParamsGroup.DataAsset == InData && SkillParamsGroup.ParamsIndex == InParams->Index)
	{
		return false;
	}

	// Check the cached turn angle is valid
	if (TurnAngle != 0.f)
	{
		// Get the desired turn angle
		const float theDesiredAngle = InParams->AnimatedRotation.Yaw;
		if (theDesiredAngle != 0.f)
		{
			// Check the fast path rotate axis is valid
			const float theLastAxis = TurnAngle / FMath::Abs(TurnAngle);
			const float theDeisredAxis = theDesiredAngle / FMath::Abs(theDesiredAngle);
			if (theLastAxis == theDeisredAxis)
			{
				return false;
			}
		}
	}
#endif

	// Search the curve data
	bool bHasCurveData = false;
	const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(TurnMontage, "YawRotationAlpha", theLastMontageInstance->GetPosition(), bHasCurveData);

	// Check the curve data is valid
	if (bHasCurveData == false)
	{
		return false;
	}

	// Check the rotation alpha is full weight
	if (theCurveValue > 0.975f)
	{
		return true;
	}

	// Return the result
	return false;
}

/**
 * Update turn-in-place state to determine if the conditions for triggering turn-in-place are met
 * 更新原地转身状态，判断是否满足触发原地转身的条件
 * @param InDeltaSeconds Frame interval time (in seconds) 帧间隔时间(秒)
 * @return Whether turn-in-place is successfully triggered 是否成功触发原地转身
 */
bool UVMM_GameplayAbility_Locomotion::UpdateTurnInPlace(const float InDeltaSeconds)
{
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// If current trajectory status is already turn-in-place, no need to check again
	// 若当前轨迹状态已为原地转身，则无需重复检查
	if (TrajectoryLocomotionStatus.IsSet() && TrajectoryLocomotionStatus.GetValue() == ELocomotionStatus::TURNINPLACE)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：当前轨迹状态已为原地转身，则无需重复检查"));
		return false;
	}

	// If current locomotion status is within [START, PIVOT] range (MOVING,CIRCLE,GAITTRANSITION), do not trigger turn
	// 若当前运动状态处于[起步, 折返]范围内(移动循环,移动转弯,步态切换)时，不触发转身
	if (LocomotionStatus >= ELocomotionStatus::START && LocomotionStatus <= ELocomotionStatus::PIVOT)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：当前运动状态是 %s ，不触发转身"), *UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());
		return false;
	}
	
	// Check locomotion data validity and whether it can respond to turn-in-place
	// 检查DA运动数据有效性及DA配置中是否允许响应原地转身
	if (!LocomotionData || !LocomotionData->CanResponseTurnInPlace())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：LocomotionData为空或者LocomotionData中的bResponseTurnInPlace是False"));
		return false;
	}

	// Get and check the validity of character movement component
	// 获取并检查角色运动组件有效性
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色运动组件无效"));
		return false;
	}

	// Do not trigger turn-in-place if there is player movement input (prioritize movement input)
	// 若存在玩家移动输入，不触发原地转身(优先响应移动输入)
	if (theMovementComp->HasPlayerInput())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：存在玩家移动输入，不触发原地转身"));
		return false;
	}

	// Get and check character instance validity; only locally controlled characters can trigger
	// 仅本地控制角色可触发
	if (AvatarCharacter == nullptr || !AvatarCharacter->IsLocallyControlled())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效，或者是非本地控制角色"));
		return false;
	}

	// Check animation instance validity
	// 检查动画实例有效性
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return false;
	}

#if 0
	// Check the montage play condition
	if (UVMM_MontageLibrary::GetMontageIsPlaying(theAnimInstance, PivotMontage))
	{
		return false;
	}
#endif

#if 1 // Waiting task

	// Wait for response time: trigger is allowed only after accumulated frame time reaches the set threshold
	// 等待响应时间：累计帧时间达到设定阈值后才允许触发
	const float& theWaitTime = LocomotionData->GetResponseTurnInPlaceIntervalTime();

	// Response pivot event
	if (UVMM_Library::WaitTime(InDeltaSeconds, ResponseTurnAccumulateTime, theWaitTime))
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 通过原因：需要等待时长是 %f , 当前累计帧时间是%f"),ResponseTurnAccumulateTime,
		   theWaitTime
		   );

		// Reset accumulated time.
		// 重置累计时间
		ResponseTurnAccumulateTime = 0.f;

	}
	else
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 退出原因：需要等待时长是 %f , 当前累计帧时间是%f"),ResponseTurnAccumulateTime,
		   theWaitTime
		   );

		return false;
	}
#endif

	// Current gait tag.
	// 当前步态标签
	const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	// Desired input direction.
	// 输入期望方向
	FRotator theDesiredRotation;
	const EAngleDirection theMoveFootDirection = GetDesiredInputDirection(&theDesiredRotation);

	// Check if desired rotation angle is within non-response range (trigger turn only when out of range)
	// 检查期望旋转角度是否在不响应范围内(仅超出范围时才触发转身)
	const FVector2D& theResponseAngleRange = LocomotionData->GetResponseTurnInPlaceAngleRange();
	if (FMath::IsWithinInclusive(theDesiredRotation.Yaw, theResponseAngleRange.X, theResponseAngleRange.Y))
	{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 退出原因：需要满足的旋转角度范围(%f,%f),当前期望旋转角度是%f"),theResponseAngleRange.X,
		   theResponseAngleRange.Y,
		   theDesiredRotation.Yaw
		   );

		return false;
	}

	// Execute turn-in-place logic and return the result
	// 执行原地转身逻辑并返回结果
	return ResponseTurnInPlace(CurrentGait, theMoveFootDirection);
}

/**
 * Handles the response logic for turn-in-place, including validating necessary components, retrieving animation parameters, playing the turn montage, and updating locomotion state.
 * 处理原地转身的响应逻辑，包括验证必要组件、获取动画参数、播放转身蒙太奇及更新运动状态
 * @param InGait The current gait gameplay tag (e.g., walk, run) to determine turn animation style. 当前步态游戏性标签(如行走、奔跑)，用于确定转身动画风格
 * @param InDirection The angular direction of the turn (e.g., left, right) to select the correct animation. 转身的角度方向(如左、右)，用于选择对应的动画
 * @return True if the turn-in-place montage is successfully played and state is updated; false otherwise.若原地转身蒙太奇成功播放且状态更新则返回true；否则返回false
 */
bool UVMM_GameplayAbility_Locomotion::ResponseTurnInPlace(const FGameplayTag& InGait, const EAngleDirection& InDirection)
{
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// Get and check UVMM_AnimInstance validity
	// 获取并检查UVMM动画实例有效性
	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：UVMM动画实例无效"));
		return false;
	}

	// Do not trigger if animation layer weight is updating (avoid layer conflict)
	// 动画层权重处于更新中时不触发(避免层冲突)
	if (AnimInstance->bUpdateLayerWeight > 0)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：UpdateLayerWeight 动画层权重正在更新"));
		return false;
	}

	// Get and check character movement component validity
	// 获取并检查角色运动组件有效性
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (MovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色运动组件无效"));
		return false;
	}

	// Check locomotion DA data validity (core config for turn-in-place)
	// 检查运动DA数据有效性(原地转身核心配置)
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动DA数据无效"));
		return false;
	}

	// Check animation chooser validity if chooser table is enabled
	// 若启用动画选择器表，则检查选择器配置有效性
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动DA启用选择器表，但选择器配置无效"));
		return false;
	}

	// Check if DA config allows turn-in-place response
	// 检查DA配置是否允许响应原地转身
	if (!LocomotionData->CanResponseTurnInPlace())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 退出原因：DA配置不允许响应原地转身，bResponseTurnInPlace为false")
		   );
		return false;
	}

	// Build filter parameters for turn-in-place montage selection，Get locomotion params via chooser table
	// 构建原地转身的动画选择表筛选参数(指定运动状态与足部位置)，并且通过选择器表获取运动参数
	FChooserFilterParameters ChooserFilterParames_TurnInPlace = GetChooserFilterParameters(ELocomotionStatus::TURNINPLACE, FChooserFootPositionSelection());
	const FLocomotionParams* LocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParames_TurnInPlace);

	CurrentChooserFileterParam = ChooserFilterParames_TurnInPlace;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();

	// Check validity of obtained locomotion params (Params/config must exist)
	// 检查获取的运动参数有效性(需包含有效运动参数与配置)
	if (LocomotionParams == nullptr || !LocomotionParams->IsValid())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 退出原因：DA配置不允许响应原地转身，bResponseTurnInPlace为false")
		   );
		return false;
	}

	// Check if turn switch condition is satisfied
	// 检查转身切换条件是否满足
	if (!CanChangeTurn(LocomotionData, LocomotionParams))
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 退出原因：不满足转身切换条件，可能是不含转身曲线或者还没达到转身曲线阈值"));
		return false;
	}

	// Create skill parameter group (associate DA data with montage index)
	// 创建技能参数组(关联运动DA数据与蒙太奇索引)
	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, LocomotionParams->Index);
	
	// Get montage playback config (use params from CHT)
	// 获取蒙太奇播放配置(使用运动参数中配置的的速率与起始位置)
	float thePlayRate = LocomotionParams->PlayRate;
	float theStartPosition = LocomotionParams->StartPosition;

	// Create dynamic montage for turn-in-place
	// 创建原地转身动态蒙太奇
	UAnimMontage* PlayMontage = UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(AnimInstance, LocomotionParams);
	if (PlayMontage == nullptr)
	{
		return false;
	}

	// Cache last locomotion montage instance
	TArray<FAnimMontageInstance*> theLastMotionMontageInstances;

#if 0 // @TODO
	// Each every montage instance
	for (FAnimMontageInstance* theMontageInstance : theAnimInstance->MontageInstances)
	{
		// Check the montage instance is valid
		if (theMontageInstance == nullptr)
		{
			continue;
		}

		// Check is equal desired montage
		if (theMontageInstance->Montage == StartMontage || theMontageInstance->Montage == TurnMontage)
		{
			theLastMotionMontageInstances.Add(theMontageInstance);
		}

		// Always set the turn blend in time
		if (thePlayMontage->BlendIn.GetBlendTime() != 0.4f)
		{
			thePlayMontage->BlendIn.SetBlendTime(0.4f);
			thePlayMontage->BlendIn.SetBlendOption(EAlphaBlendOption::HermiteCubic);
			thePlayMontage->BlendIn.Reset();
		}
	}
#endif

	// Play turn-in-place montage and get local ID (for subsequent management)
	// 播放原地转身蒙太奇并获取本地ID(用于后续状态管理)
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::TURNINPLACE, theSkillParamsGroup, PlayMontage, thePlayRate, theStartPosition);
	if (MontageLocalID == INDEX_NONE)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 退出原因：播放蒙太奇失败，蒙太奇名：%s"),*GetNameSafe(PlayMontage));
		return false;
	}

	// Add motion warping target (ensure character rotates to desired direction)
	// 添加运动扭曲目标(确保角色旋转至期望方向)
	if (ANeonCharacterBase* GAAvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
		{
			FMotionWarpingTarget WarpingTarget;
			WarpingTarget.Name = "Locomotion"; // 与动画通知中扭曲目标名保持一致
			WarpingTarget.Location = GAAvatarCharacter->GetActorLocation();

			// Determine target rotation (use control rotation if targeted mode is enabled)
			// 确定目标旋转(若启用靶向模式则使用控制旋转，否则使用输入期望旋转)
			FRotator TargetRotation = GAAvatarCharacter->IsTargetedRotationMode4GameplayTag() ? GAAvatarCharacter->GetControlRotation() : GetDesiredInputRotation();
			TargetRotation.Roll = 0.f;
			TargetRotation.Pitch = 0.f;
			WarpingTarget.Rotation = TargetRotation;
			//UKismetSystemLibrary::DrawDebugArrow(this, WarpingTarget.Location, WarpingTarget.Location + WarpingTarget.Rotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 5.f, 2.f);

			// Update warping target (create if not exist, update if exist)
			// 更新扭曲目标(不存在则创建，存在则覆盖)
			WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
		}
	}
#if 0 // @TODO
	// Pause every locomotion montage instance
	for (FAnimMontageInstance* theMontageInstance : theLastMotionMontageInstances)
	{
		// Check the montage instance is valid
		if (theMontageInstance == nullptr)
		{
			continue;
		}

		// Pause
		theMontageInstance->Pause();
	}
#endif

	// Cache turn-in-place state (for subsequent logic judgment)
	// 缓存原地转身状态(用于后续逻辑判断)
	TurnMontage = PlayMontage;
	TurnAngle = LocomotionParams->AnimatedRotation.Yaw;
	LocomotionMontages.Add(ELocomotionStatus::TURNINPLACE, {PlayMontage, MontageLocalID});
	SetLocomotionStatus(LocomotionParams->LocomotionStatus);

	// Output visual log for gait transition (debug playback details)
	// 输出原地转身视觉日志（调试播放详情）

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("响应并播放原地转身成功,  [运动状态] %s,  [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [旋转模式] %s,  [姿态] %s,  [步态切换] %s,  [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
	   *GetNameSafe(PlayMontage),
	   MontageLocalID,
	   *ChooserFilterParames_TurnInPlace.RotationMode.ToString(),
	   *ChooserFilterParames_TurnInPlace.Stance.ToString(),
	   *ChooserFilterParames_TurnInPlace.GaitTransition.ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParames_TurnInPlace.AngleDirection).ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParames_TurnInPlace.InputDirection).ToString()
	   );

	
	// Return success if montage is played (local ID is valid)
	// 蒙太奇播放成功则返回true(本地ID有效即为成功)
	return MontageLocalID != INDEX_NONE;
}


#pragma endregion


#pragma region Start

void UVMM_GameplayAbility_Locomotion::OnIgnoreStartGameplayEventCallback(const FGameplayTag InTag, int32 InTagCount)
{
	IgnoreStartTagCount = InTagCount;
}

/**
 * Triggers movement start logic: validates components, retrieves start animation parameters,plays start montage, configures motion warping, and updates locomotion state/cache.
 * 触发移动起步逻辑：验证组件有效性、获取起步动画参数、播放起步蒙太奇、配置运动扭曲、更新运动状态与缓存
 * @param InGait Gait gameplay tag for the start animation (e.g., walk, run). 起步动画对应的步态标签（如行走、奔跑）
 * @param InFaceDirection Desired facing angle direction (e.g., forward-left, forward-right). 期望的朝向角度方向（如前左、前右）
 * @param InDirection Cardinal movement direction (e.g., forward, backward). 基本移动方向（如前、后）
 * @return True if start montage is successfully played; false otherwise. 若起步蒙太奇成功播放则返回true；否则返回false
 */
bool UVMM_GameplayAbility_Locomotion::ResponseMovementStart(const FGameplayTag& InGait, const EAngleDirection& InFaceDirection, const ECardinalDirection& InDirection)
{
	// --------------------------
	// Validate core components
	// --------------------------

	// Get and validate avatar character 
	// 获取并验证角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}

	// Get and validate Neon movement component 
	// 获取并验证Neon运动组件
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!theMovementComp)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：Neon角色运动组件无效"));
		return false;
	}

	// Get and validate animation instance
	// 获取并验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return false;
	}

	// Validate locomotion data (core config for start parameters)
	// 验证运动数据（起步参数的核心配置）
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动数据（LocomotionData）无效"));
		return false;
	}

	// Validate animation chooser if chooser table is enabled in locomotion data
	// 若运动数据启用选择器表，则验证动画选择器有效性
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动数据启用选择器表，但AnimationChooser无效"));
		return false;
	}

	// Skip start logic if ignore count > 0 (temporary block from external logic)
	// 若忽略起步标签计数>0则跳过（外部逻辑临时阻塞）
	if (IgnoreStartTagCount > 0)
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：IgnoreStartTagCount= %d>0，临时阻塞起步"),IgnoreStartTagCount);

		IgnoreStartTagCount = 0;
		return false;
	}

	// Check if locomotion data allows start step (configurable in DA)
	// 检查运动数据是否允许起步动作（在DA中配置）
	if (!LocomotionData->CanResponseStartStep())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动数据配置不允许起步（CanResponseStartStep返回false）"));
		return false;
	}

	// --------------------------
	// Determine foot index for start animation
	// --------------------------

	// Default foot index (0=left, 1=right)
	// 默认脚部索引（0=左，1=右）
	int32 FootIndex = 0;

	// @TODO: use activate foot index
	// Get active start montage instance (to check previous playback state)
	// 获取当前激活的起步蒙太奇实例（检查上一次播放状态）
	FAnimMontageInstance* LastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, StartMontage);

	// Adjust foot index based on continuous forward input (avoid same foot repetition)
	// 基于连续向前输入调整脚部索引（避免重复使用同一只脚）
	if (LastMontageInstance && theMovementComp->InputDirection == EInputDirection::Forward && ActivatedInputDirection == EInputDirection::Forward)
	{
		// If montage position < 0.4s: use start foot index; else: switch foot (0↔1)
		// 若蒙太奇位置<0.4秒：使用起始脚部索引；否则：切换脚部（0↔1）
		FootIndex = (LastMontageInstance->GetPosition() < 0.4f) ? StartFootIndex : (StartFootIndex == 0 ? 1 : 0);
	}

// 	else
// 	{
// 		const double DeltaTime = UGameplayStatics::GetTimeSeconds(this) - StartMontageTime;
// 		if (DeltaTime < 0.4f)
// 		{
// 			FootIndex = StartFootIndex == 0 ? 1 : 0;
// 		}
// 	}

	// --------------------------
	// Get start locomotion parameters
	// --------------------------
	
	// Create filter parameters for start animation (no specific foot selection)
	// 创建起步动画的筛选参数（不指定特定脚部）
	FChooserFilterParameters ChooserFilterParams_Start = GetChooserFilterParameters(ELocomotionStatus::START,FChooserFootPositionSelection());
	// Evaluate optimal locomotion params using chooser and filter
	// 使用选择器和筛选参数评估最优运动参数
	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Start);

	CurrentChooserFileterParam = ChooserFilterParams_Start;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();

	// Validate evaluated parameters (must have valid animation asset)
	// 验证评估的参数（必须包含有效的动画资源）
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动参数无效，步态：%s，朝向：%s，方向：%s"),*InGait.GetTagName().ToString(),
		*UVMM_Library::GetAngleDirectionString(InFaceDirection),
		*UVMM_Library::GetCardinalDirectionString(InDirection));

		return false;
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
	float theStartPosition = theLocomotionParams->StartPosition;	// 从DA配置获取的起始位置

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

	// Set trajectory status (mark as start for subsequent logic)
	// 设置轨迹状态（标记为起步，供后续逻辑识别）
	TrajectoryGait = InGait;
	TrajectoryLocomotionStatus = ELocomotionStatus::START;

	// Note: Forced to true (original condition: LocomotionStatus == START)
	// 注：当前强制清理（原始条件为“当前运动状态是起步”）
	if (true/*LocomotionStatus == ELocomotionStatus::START*/)
	{
		// Clear existing bind events for start montage (prevent duplicate callbacks)
		// 清理起步蒙太奇已有的绑定事件（防止重复回调）
		UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());
	}

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("ResponseMovementStart-Begin: %d"), GFrameCounter);
	
	// Play the skill params
	// 创建起步蒙太奇
	UAnimMontage* thePlayMontage = nullptr;
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::START, theSkillParamsGroup, thePlayMontage, thePlayRate, theStartPosition);

	// If montage play fails, reset trajectory status and return
	// 若蒙太奇播放失败，重置轨迹状态并返回
	if (MontageLocalID == INDEX_NONE)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：播放起步蒙太奇失败，本地ID %d无效"),MontageLocalID);
		// Reset invalid trajectory state to avoid residual effects
		// 重置无效的轨迹状态以避免残留影响
		TrajectoryGait.Reset();
		TrajectoryLocomotionStatus.Reset();
		return false;
	}

	// Add motion warping target to ensure start animation aligns with desired direction
	// 添加运动扭曲目标，确保起步动画与期望方向对齐
	if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
	{
		FMotionWarpingTarget WarpingTarget;
		WarpingTarget.Name = "Locomotion";								// 必须与动画通知中的目标名一致
		WarpingTarget.Location = AvatarCharacter->GetActorLocation();	// 使用角色当前位置
		WarpingTarget.Rotation = GetDesiredInputRotation();				// 扭曲至期望输入旋转
		TargetStartRotation = WarpingTarget.Rotation;					// 缓存目标旋转供后续验证
		//UKismetSystemLibrary::DrawDebugArrow(this, WarpingTarget.Location, WarpingTarget.Location + WarpingTarget.Rotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 5.f, 2.f);
		
		WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);			// 更新运动扭曲目标
	}
	
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("ResponseMovementStart-End, Montage: %s"), *GetNameSafe(thePlayMontage));

	// Reset trajectory status (start montage blends out; avoid residual state)
	// 重置轨迹状态（起步蒙太奇淡出，避免残留状态）
	TrajectoryGait.Reset();
	TrajectoryLocomotionStatus.Reset();

	// If is playing the params montage, we should cache the params data
	// 缓存起步相关数据
	StartFootIndex = FootIndex;		// 缓存当前脚部索引供下一次起步使用												
	StartMontage = thePlayMontage;	// 缓存播放的起步蒙太奇
	StartMontageDirection = InFaceDirection;	// 缓存起步方向（用于连续性检查）
	ActivatedInputDirection = theMovementComp->InputDirection;	// 缓存激活时的输入方向
	StartMontageTime = UGameplayStatics::GetTimeSeconds(this);	// 记录起步时间（用于间隔检查）
	StartSkillParamsGroup = theSkillParamsGroup;	// 缓存技能参数（用于状态恢复）
	LocomotionMontages.Add(ELocomotionStatus::START, {thePlayMontage, MontageLocalID});	// 添加到运动蒙太奇映射表
	SetLocomotionStatus(theLocomotionParams->LocomotionStatus);	// 更新当前运动状态为Start
	ResetResponseTurnAccumulateTime();	// 重置转向累积计时器

	// Reserved rotation lock logic (commented out; enable if needed)
	// 预留旋转锁定逻辑（已注释；如需启用可打开）
	
	// Lock rotation input if params have animated rotation (prevent user input interference)
	// 若参数包含动画旋转，则锁定旋转输入（防止用户输入干扰动画）
// 	if (theLocomotionParams->HasRotation())
// 	{
// 		if (UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo())
// 		{
// 			bLockRotationInput = true;
// 			theMovementComp->SetIgnoreRotationInput(true);
// 		}
// 	}

	// Reserved root motion mode logic (commented out; platform-specific)
	// 预留根运动模式逻辑（已注释；平台特定逻辑）
	
	// Adjust root motion mode for standalone 
	// 为独立运行模式调整根运动模式
// 	if (AActor* thePawnOwner = theAnimInstance->TryGetPawnOwner())
// 	{
// 		if (thePawnOwner->IsNetMode(NM_Standalone) || true)
// 		{
// 			theAnimInstance->SetRootMotionMode(ERootMotionMode::RootMotionFromMontagesOnly);
// 		}
// 	}

	// Output debug log with montage playback information

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("响应并播放起步动画成功, [运动状态] %s,  [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
	   *GetNameSafe(thePlayMontage),
	   MontageLocalID,
	   *ChooserFilterParams_Start.RotationMode.ToString(),
	   *ChooserFilterParams_Start.Stance.ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Start.AngleDirection).ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Start.InputDirection).ToString()
	   );

	
	// Return the result
	return MontageLocalID != INDEX_NONE;
}

int32 UVMM_GameplayAbility_Locomotion::GetStartMontageFootIndex() const
{
	int32 FootIndex = 0;

	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		return FootIndex;
	}

	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!MovementComp)
	{
		return false;
	}
	
	// @TODO: use activate foot index
	FAnimMontageInstance* LastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, StartMontage);

	if (LastMontageInstance && MovementComp->InputDirection == EInputDirection::Forward && ActivatedInputDirection == EInputDirection::Forward)
	{
		FootIndex = (LastMontageInstance->GetPosition() < 0.4f) ? StartFootIndex : (StartFootIndex == 0 ? 1 : 0);
	}

	return FootIndex;
}

#pragma endregion

#pragma region Emotion

void UVMM_GameplayAbility_Locomotion::OnEmotionChangedEventCallback(const FGameplayTag InTag, int32 InTagCount)
{
	if (InTagCount == 0)
	{
		return;
	}

	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：角色转换为ANeonCharacterBase失败"));
		return;
	}
	
	//必须在moving下
	if (LocomotionStatus != ELocomotionStatus::MOVING)
	{
		if (UAbilitySystemComponent* ASC = AvatarCharacter->GetAbilitySystemComponent())
		{
			//if (Tags.Num())
			{
				//ASC->RemoveLooseGameplayTag(InTag);
				ASC->RemoveMinimalReplicationGameplayTag(InTag);
			}
		}
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose,
			TEXT("执行情绪动画失败，不在loop中，当前状态：%s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());
		return;
	}

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("移动组件无效"));
		return;
	}

	//如果是默认情绪的随机，不loop，立即生效
	//if (UNeonGameplayGlobalGameSetting::GetLocomotionDefaultEmotionTag() == InTag)
	{
		const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();
		const ECardinalDirection theMoveDirection = theMovementComp->GetAdjustMovementCardinalDirection();
		ResponseMovementLoop(CurrentGait, theMoveDirection);
		if (UAbilitySystemComponent* ASC = AvatarCharacter->GetAbilitySystemComponent())
		{
			//if (Tags.Num())
			{
				ASC->RemoveLooseGameplayTag(InTag);
				ASC->RemoveMinimalReplicationGameplayTag(InTag);
			}
		}
	}
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose,TEXT("执行情绪动画完成 "));
	//else if (MovingMontage)
	//{
	//	//如果在移动中，就终止循环，让其在下次进入新的loop判断
	//	if (FAnimMontageInstance* MovingMontageInst = UVMM_MontageLibrary::GetActiveInstanceForMontage(AnimInstance,MovingMontage))
	//	{
	//		MovingMontageInst->SetNextSectionName(MovingMontageInst->GetCurrentSection(),FName());
	//	}
	//}
}

#pragma endregion

#pragma region Moving

/**
 * Checks if locomotion movement state can be changed
 * 检查是否允许变更移动状态
 * @param InData Target locomotion data asset (for parameter comparison). 目标移动数据资源（用于参数对比）
 * @param InParams Target locomotion parameters (for index comparison). 目标移动参数（用于索引对比）
 * @param OutResult Optional output for detailed result (unused currently, reserved for expansion). 可选输出详细结果（当前未使用，预留扩展）
 * @param OutBlendTime Optional output for recommended blend time (unused currently, reserved for expansion). 可选输出推荐混合时间（当前未使用，预留扩展）
 * @return true if movement state change is allowed; false if any validation fails. 允许移动状态变更返回true；任一校验失败返回false
 */
bool UVMM_GameplayAbility_Locomotion::CanResponseChangeMoving(const UVMM_LocomotionData* InData
	, const FLocomotionParams* InParams, bool* OutResult, float* OutBlendTime)
{
	// --------------------------
	// 1. Core Component Validation
	// 1. 核心组件校验
	// --------------------------

	// 获取并验证Neon角色实例
    ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
    if (!AvatarCharacter)
    {
    	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
    	return false;
    }
	
	// Validate Ability System Component (required for locomotion ability logic)
	// 验证技能系统组件（移动技能逻辑的必要依赖）
	ULyraAbilitySystemComponent* AbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (AbilityComponent == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：技能系统组件无效"));
		return false;
	}
	
	// Validate Animation Instance (required for montage state detection)
	// 验证动画实例（蒙太奇状态检测的必要依赖）
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (theAnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return false;
	}

	// Validate input parameters (InData and InParams must be valid for comparison)
	// 验证输入参数（InData和InParams需有效才能进行后续对比）
	if (InData == nullptr || InParams == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：输入的移动数据/参数无效"));
		return false;
	}

	// --------------------------
	// 2. Concurrent Moving Montages Limit
	// 2. 并发移动蒙太奇数量限制
	// --------------------------

#if 1
	
	// Count currently playing moving montages (from RecordMovingMontages cache)
	// 统计当前正在播放的移动蒙太奇数量（基于RecordMovingMontages缓存）
	int32 theMovingMontageNumber = 0;

	// Each every montage instance
	for (FAnimMontageInstance* theMontageInstance : theAnimInstance->MontageInstances)
	{
		// Block if montage instance is invalid (prevent null reference crash)
		// 存在无效蒙太奇实例时直接禁止变更（避免空指针崩溃）
		if (theMontageInstance == nullptr)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：检测到无效的蒙太奇实例"));
			return false;
		}

		// Check if current montage is in moving montages cache
		// 检查当前蒙太奇是否在移动蒙太奇缓存中
		if (RecordMovingMontages.Num() > 0 && RecordMovingMontages.Contains(theMontageInstance->Montage))
		{
			++theMovingMontageNumber;
		}

		// Block if exceeding maximum allowed concurrent moving montages
		// 超过最大允许并发数时禁止变更（当前限制10个，待优化@TODO）
		const int32 MaxConcurrentMovingMontages = 10; // @TODO: 可配置化，根据项目需求调整
		if (theMovingMontageNumber >= MaxConcurrentMovingMontages)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：并发移动蒙太奇数量超限（当前：%d，上限：%d）"), theMovingMontageNumber, MaxConcurrentMovingMontages);
			return false;
		}
	}
#else
	// Calculate the locomotion montage play state
	const bool bIsPlayingMontage = UVMM_MontageLibrary::GetMontageIsPlaying(theAnimInstance, MovingMontage);
	if (bIsPlayingMontage == false)
	{
		return true;
	}
#endif

	// --------------------------
	// 3. Current Montage State Check
	// 3. 当前蒙太奇状态校验
	// --------------------------
	
	// Block if currently playing the same locomotion montage (avoid duplicate playback)
	// 若当前正在播放相同参数的移动蒙太奇，禁止变更（避免重复播放）
	if (UVMM_MontageLibrary::GetMontageIsPlaying(theAnimInstance, MovingMontage) && SkillParamsGroup.DataAsset == InData && SkillParamsGroup.ParamsIndex == InParams->Index)
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：当前已在播放相同参数的移动蒙太奇（数据：%s，索引：%d） "),*GetNameSafe(SkillParamsGroup.DataAsset),
			 SkillParamsGroup.ParamsIndex);

		return false;
	}

	// --------------------------
	// 4. Result Output & Return
	// 4. 结果输出与返回
	// --------------------------


	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("校验通过：[%s]允许变更移动状态 "),*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString()
		);

	
	// Return the result
	return true;
}

/**
 * Responds to locomotion movement loop, handles animation montage creation, pose matching and playback logic.
 * 响应移动循环逻辑，处理动画蒙太奇创建、姿态匹配与播放流程
 * @param InGait Current locomotion gait tag (controls animation speed/type). 当前移动步态标签（控制动画速度/类型）
 * @param InDirection Cardinal direction of movement input (e.g., forward, left). 移动输入的基本方向（如向前、向左）
 * @return true if montage plays successfully; false if any validation/execution fails. 蒙太奇播放成功返回true；任一校验/执行步骤失败返回false
 */
bool UVMM_GameplayAbility_Locomotion::ResponseMovementLoop(const FGameplayTag& InGait, const ECardinalDirection& InDirection)
{
	// --------------------------
	// 1. Core Component Validation
	// 1. 核心组件校验
	// --------------------------

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// Get and validate Animation Instance (required for montage creation/playback)
	// 获取并验证动画实例（蒙太奇创建/播放的必要条件）
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return false;
	}

	// Get and validate Character Movement Component (handles movement input/logic)
	// 验证角色移动组件（处理移动输入/核心逻辑）
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!MovementComp)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：虚拟角色移动组件无效"));
		return false;
	}

	// --------------------------
	// 2. Locomotion Data Validation
	// 2. 移动数据校验
	// --------------------------

	// Validate Locomotion Data Asset (contains animation parameters/curves)
	// 验证移动数据资源（包含动画参数/曲线配置）
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：移动数据资源无效"));
		return false;
	}

	// Validate AnimationChooser (required when using chooser table locomotion mode)
	// 验证动画选择器（启用选择器表格移动模式时必需）
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：动画选择器数据无效"));
		return false;
	}
	
	// --------------------------
	// 3. Locomotion Parameters Calculation
	// 3. 移动参数计算
	// --------------------------
	
	// Create filter parameters for MOVING status (empty foot position selection by default)
	// 创建移动状态的选择器过滤参数（默认无脚部位置限制）
	FChooserFilterParameters ChooserFileterParam_Moving = GetChooserFilterParameters(ELocomotionStatus::MOVING,FChooserFootPositionSelection());
	// Evaluate final locomotion parameters via AnimationChooser
	// 通过动画选择器评估最终移动参数
	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFileterParam_Moving);

	ChooserFileterParam_Moving.ChooserName = LocomotionData->AnimationChooser.GetName();
	CurrentChooserFileterParam = ChooserFileterParam_Moving;

	// Validate evaluated locomotion parameters (checks required curves/settings)
	// 验证评估后的移动参数（检查必要曲线/配置是否完整）
	
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：移动参数无效！步态：%s，方向：%s "),*InGait.GetTagName().ToString(), 
			*UVMM_Library::GetCardinalDirectionString(InDirection));

		return false;
	}
	
	// Check if movement state change is allowed (e.g., cooldown, transition rules)
	// 检查移动状态变更是否允许（如冷却时间、过渡规则校验）
	if (!CanResponseChangeMoving(LocomotionData, theLocomotionParams))
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：不满足移动状态变更条件 "));
		return false;
	}

	// --------------------------
	// 4. Montage Initialization
	// 4. 蒙太奇初始化
	// --------------------------

	// Create virtual skill parameter group (binds locomotion data and parameter index)
	// 创建虚拟技能参数组（关联移动数据与参数索引）
	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, theLocomotionParams->Index);
	
	// Initialize animation play rate and start position from parameters
	// 从移动参数初始化动画播放速率和起始位置
	float PlayRate = theLocomotionParams->PlayRate;
	float StartPosition = theLocomotionParams->StartPosition;

	// Create dynamic montage from locomotion parameters (slot animation wrapper)
	// 根据移动参数创建动态蒙太奇（插槽动画封装）
	UAnimMontage* PlayMontage = UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(AnimInstance, theLocomotionParams);

	// --------------------------
	// 5. Pose Matching (Smooth Transition)
	// 5. 姿态匹配（平滑过渡）
	// --------------------------
	
	// Define locomotion statuses that support pose matching
	// 定义支持姿态匹配的移动状态集合
	const TArray<ELocomotionStatus> SupportPoseSearchStatuses = {
		ELocomotionStatus::START,
		ELocomotionStatus::MOVING,
		ELocomotionStatus::PIVOT,
		ELocomotionStatus::CIRCLE,
		ELocomotionStatus::GAITTRANSITION,
		ELocomotionStatus::JUMPMOBILELAND
	};

	// Execute pose matching if current status is in support list
	// 当前状态支持时执行姿态匹配
	if (SupportPoseSearchStatuses.Contains(GetLocomotionStatus()))
	{
		// Get last played locomotion montage for comparison
		// 获取上一个播放的移动蒙太奇用于对比
		if (UAnimMontage* LastMontage = GetLocomotionMontage())
		{
			// Reserved for last locomotion parameters (future extension)
			// 预留上一个移动参数（未来扩展用）
			const FLocomotionParams* LastLocomotionParams = nullptr;

			// Match blend remaining time if currently blending out (avoid abrupt transition)
			// 处于混合退出状态时，匹配蒙太奇混合剩余时间（避免突变）
			if (bIsBlendingOut)
			{
				UVMM_MontageLibrary::MatchingMontageBlendRemainingTime(AnimInstance, LastMontage, PlayMontage);
			}

			// Get exact play position of the last montage
			// 获取上一个蒙太奇的精确播放位置
			const float LastPosition = UVMM_MontageLibrary::GetMontagePlayPosition(GetAnimInstanceFromActorInfo(), LastMontage, false);
			
			// Use time matching if in the same sync group (maintain animation rhythm)
			// 同一同步组时使用时间匹配（保持动画节奏一致）
			if (theLocomotionParams->SyncGroup.GroupName != NAME_None && LastLocomotionParams && LastLocomotionParams->SyncGroup.GroupName == theLocomotionParams->SyncGroup.GroupName)
			{
				StartPosition = LastPosition;
			}
			// Use pose matching if montage instance exists (optimal start position calculation)
			// 蒙太奇实例存在时，通过姿态匹配计算最优起始位置
			else if(FAnimMontageInstance* LastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, LastMontage))
			{
				// No restricted search time range
				// 无限制搜索时间范围
				TArray<FFloatRange> EmptySearchRanges;
				
				// Compare poses between last and current montage to get start position
				// 对比上一个与当前蒙太奇的姿态，计算起始位置
				StartPosition = UVMM_PoseSearchLibrary::ComparePosesAsMontageInstance(AnimInstance, LastMontageInstance, PlayMontage, LocomotionData->PoseSearchBones, EmptySearchRanges);
			}

			// Debug log for pose matching
			// 姿态匹配调试日志

				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("姿态匹配结果：上一个蒙太奇=%s, 播放位置=%.2f, 当前蒙太奇=%s, 起始位置=%.2f"),*LastMontage->GetName(),
					LastPosition,
					*PlayMontage->GetName(),
					StartPosition);

		}
	}

	// Set fixed blend-in time for CIRCLE status (smooth circular movement transition)
	// 弧形移动状态设置固定淡入时间（保证圆周运动平滑过渡）
	if (LocomotionStatus == ELocomotionStatus::CIRCLE)
	{
		PlayMontage->BlendIn.SetBlendTime(0.2f);
	}

	// --------------------------
	// 6. Montage Playback & State Update
	// 6. 蒙太奇播放与状态更新
	// --------------------------
	
	// Update trajectory status (for movement prediction)
	// 更新轨迹状态（支持移动预测）
	TrajectoryGait = InGait;
	TrajectoryLocomotionStatus = ELocomotionStatus::MOVING;

	// Clear previous montage bind events to avoid conflicts
	// 清除上一个蒙太奇的绑定事件，避免事件冲突
	UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());

	// @Todo ：10_31注释掉，重置忽略旋转更新
	// Always unlock cached rotation input
	// bLockRotationInput = false;
	// theMovementComp->ResetIgnoreRotationUpdated();

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("ResponseMovementLoop-Begin"));

	// Play locomotion montage with full parameters
	// 传入完整参数播放移动蒙太奇
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::MOVING, theSkillParamsGroup, PlayMontage, PlayRate, StartPosition);
	if (MontageLocalID == INDEX_NONE)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 退出原因：移动蒙太奇播放失败"),
				GFrameCounter, __FUNCTION__);
		// Clear invalid trajectory status if playback fails
		// 播放失败时清除无效轨迹状态
		TrajectoryGait.Reset();
		TrajectoryLocomotionStatus.Reset();
		return false;
	}

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("ResponseMovementLoop-End, Montage: %s"), *GetNameSafe(PlayMontage));

	// Reset trajectory status after playback (prevent residual state)
	// 播放后重置轨迹状态（避免残留影响后续移动）
	TrajectoryGait.Reset();
	TrajectoryLocomotionStatus.Reset();

	// Cache current moving montage and update montage map
	// 缓存当前移动蒙太奇，更新移动蒙太奇映射表
	MovingMontage = PlayMontage;
	LocomotionMontages.Add(ELocomotionStatus::MOVING, {PlayMontage, MontageLocalID});
	// Update current locomotion status from parameters
	// 根据参数更新当前移动状态
	SetLocomotionStatus(theLocomotionParams->LocomotionStatus);

	// Cache record moving montages
	// 缓存移动蒙太奇
	RecordMovingMontages.Add(PlayMontage);

	// Cache recent moving montages (max 3 to balance memory and reusability)
	// 缓存近期移动蒙太奇（最多3个，平衡内存与复用性）
	if (RecordMovingMontages.Num() > 3)
	{
		RecordMovingMontages.RemoveAt(0);
	}
	//@FZJ:因为loop不触发blendout Event,所以情绪loop动画需要用timer来触发。
	if (!LocomotionData->MovementLoop_Emotion_CoolDownRange.IsNearlyZero() && theLocomotionParams->bLooping && LocomotionData->EmotionGaidTags.HasTag(InGait) && !AutoCheckEmotionTimer.IsValid())
	{
		if (ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured()))
		{
			const float MovementLoop_Emotion_CoolDown = FMath::RandRange(LocomotionData->MovementLoop_Emotion_CoolDownRange.X, LocomotionData->MovementLoop_Emotion_CoolDownRange.Y);
			const UAnimMontage* thePlayingMontage = theAbilityComponent->GetRepLocomotionMontageInfo_Mutable().AnimMontage;
			const float MontageTime = thePlayingMontage->GetPlayLength() / (PlayRate * thePlayingMontage->RateScale);
			//为了平滑的融合过去就最好是让loop播完再接情绪动画。
			const float NextTime = FMath::RoundToInt(MovementLoop_Emotion_CoolDown / MontageTime) * MontageTime - StartPosition;
			
			TWeakObjectPtr<ANeonCharacterBase> WeakThis = AvatarCharacter;
			GetWorld()->GetTimerManager().SetTimer(AutoCheckEmotionTimer, 
				[WeakThis,this]
				{
					if (WeakThis.IsValid())
					{
						if (UAbilitySystemComponent* ASC = WeakThis->GetAbilitySystemComponent())
						{
							//if (Tags.Num())
							{
								//ASC->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionDefaultEmotionTag());
								ASC->AddMinimalReplicationGameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionDefaultEmotionTag());
								AutoCheckEmotionTimer.Invalidate();
							}
						}

					}
				}, NextTime, false);
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM,Verbose, 
				TEXT("启动情绪检测定时器, : Interval: %f,start position:%f,random cd:%f"),NextTime, StartPosition, MovementLoop_Emotion_CoolDown);
		}
		
	}

	// Output debug log with montage playback information
	// 输出播放成功日志

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("响应并播放移动循环动画成功, [运动状态] %s,  [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s  "),*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
		*GetNameSafe(PlayMontage),
		MontageLocalID,
		*ChooserFileterParam_Moving.RotationMode.ToString(),
		*ChooserFileterParam_Moving.Stance.ToString(),
		*UEnum::GetDisplayValueAsText(ChooserFileterParam_Moving.AngleDirection).ToString(),
		*UEnum::GetDisplayValueAsText(ChooserFileterParam_Moving.InputDirection).ToString()
	);


	// --------------------------
	// 7. Return Result
	// 7. 返回结果
	// --------------------------
	return MontageLocalID != INDEX_NONE;
}



/**
 * Updates circle movement state dynamically based on input rotation and locomotion configuration.
 * 基于输入旋转和运动配置，动态更新移动弧形状态
 * @param InDeltaSeconds Time elapsed since last frame (unused in core logic, reserved for expansion). 距上一帧的时间（核心逻辑未使用，预留扩展）
 * @return true if state is updated successfully (including fallback to loop); false if no update. 状态更新成功（含降级到普通循环）返回true；无更新返回false
 */
bool UVMM_GameplayAbility_Locomotion::UpdateMovementCircle(float InDeltaSeconds)
{
	// --------------------------
	// 1. Core Component Validation
	// 1. 核心组件校验
	// --------------------------

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// Validate Neon Movement Component (get input state, gait, direction data)
	// 验证Neon运动组件（获取输入状态、步态、方向数据）
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (MovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：Neon角色运动组件无效"));
		return false;
	}

	// Validate Animation Instance (check montage state, trigger loop fallback)
	// 验证动画实例（检查蒙太奇状态，触发循环降级）
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return false;
	}

	// Validate locally controlled character (avoid network sync conflicts)
	// 验证本地控制角色（避免网络同步冲突）
	if (AvatarCharacter == nullptr || !AvatarCharacter->IsLocallyControlled())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：非本地控制角色"));
		return false;
	}

	// Validate Locomotion Data Asset (core config for circle update rules)
	// 验证运动DA数据（循环更新规则的核心配置）
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：运动DA数据无效"));
		return false;
	}

	// --------------------------
	// 2. Locomotion Status Validation
	// 2. 运动状态合法性和输入校验
	// --------------------------

	// Only process in MOVING or CIRCLE status (core circle update scenarios)
	// 仅在移动或弧形状态下处理（核心循环更新场景）
	if (GetLocomotionStatus() != ELocomotionStatus::MOVING && GetLocomotionStatus() != ELocomotionStatus::CIRCLE)
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动状态(%s) 非MOVING/CIRCLE，无需更新移动循环"),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());

		return false;
	}
	
	// Skip if no player movement input (no need to update circle state)
	// 无玩家移动输入时跳过（无需更新移动弧形状态）
	if (!MovementComp->HasPlayerInput())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：无玩家移动输入"));
		return false;
	}
	
	// Only allow circle update in Pivotal Rotation Mode
	// 仅支持轴向旋转模式下的循环更新
	if (!AvatarCharacter->IsPivotalRotationMode4GameplayTag())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：角色未处于轴向旋转模式"));
		return false;
	}

	// --------------------------
	// 3. Rotation Direction & Angle Calculation
	// 3. 旋转方向与角度计算
	// --------------------------
	
	// Get desired input rotation (target rotation from player input)
	// 获取期望输入旋转（玩家输入对应的目标旋转）
	const FRotator DesiredRotation = GetDesiredInputRotation();
	// Get last frame's update rotation (for direction consistency check)
	// 获取上一帧更新旋转（用于方向一致性判断）
	const FRotator LastUpdateRot = MovementComp->GetLastUpdateRotation();
	// Get current actor rotation (for real-time angle calculation)
	// 获取当前角色旋转（用于实时角度计算）
	const FRotator CurrentActorRot = AvatarCharacter->GetActorRotation();
	const FRotator OldDeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(DesiredRotation, LastUpdateRot);
	const FRotator NewDeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(DesiredRotation, CurrentActorRot);

	// Check if rotation direction is consistent (both clockwise or both counterclockwise)
	// 判断旋转方向是否一致（均为顺时针或均为逆时针）
	const bool bIsSameDirection = (OldDeltaRot.Yaw >= 0 && NewDeltaRot.Yaw >= 0) || (OldDeltaRot.Yaw < 0 && NewDeltaRot.Yaw < 0);

	// Get absolute value of current rotation angle (for threshold check)
	// 获取当前旋转角度的绝对值（用于阈值判断）
	const float NewAngleAbs = FMath::Abs(NewDeltaRot.Yaw);

	// --------------------------
	// 4. Circle Fallback to Loop Movement
	// 4. 移动弧形降级为移动循环
	// --------------------------
	
	// Get current movement data
	// 获取当前步态和基本运动方向
	const FGameplayTag CurrentGait = MovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	const ECardinalDirection MoveDirection = MovementComp->GetAdjustMovementCardinalDirection();

	// Trigger loop movement if: rotation angle < threshold OR direction changed
	// 满足以下条件时降级为普通移动循环：旋转角度<阈值 或 旋转方向改变
	if (NewAngleAbs < LocomotionData->ResponseCicleAngle || !bIsSameDirection)
	{
		// Fallback to loop movement if circle montage is playing
		// 若循环蒙太奇正在播放，触发普通移动循环
		if (UVMM_MontageLibrary::GetMontageIsPlaying(AnimInstance, CircleMontage))
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("从移动弧形->移动循环, 原因：旋转角度不足或方向改变, 移动循环降级"),
							GFrameCounter, __FUNCTION__);
			ResponseMovementLoop(CurrentGait, MoveDirection);
		}

		// Return true (fallback is considered a valid update)
		// 返回true（降级处理视为有效更新）
		return true;
	}

	// --------------------------
	// 5. Circle Update Condition Check
	// 5. 移动弧形更新条件校验
	// --------------------------
	
	// Skip if DA disables circle update (bUpdateCircle flag)
	// 若DA禁用循环更新（bUpdateCircle配置），直接退出
	if (!LocomotionData->bUpdateCircle)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动DA禁用移动弧形更新"),
							GFrameCounter, __FUNCTION__);
		return false;
	}

	// Check input press duration (avoid frequent update)
	// 校验输入按压时长（避免频繁更新）
	if (RecordInputs.Num() > 0)
	{
		// 获取输入按压时长
		const float PressedInputTime = UKismetSystemLibrary::GetGameTimeInSeconds(this) - RecordInputs.Last().Value;
		if (PressedInputTime < LocomotionData->UpdateCirclePressedTime)
		{

			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：输入按压时长(%.2fs) 未达到阈值(%.2fs)"),PressedInputTime,
			LocomotionData->UpdateCirclePressedTime);

			return false;
		}
	}

	// Check circle montage weight (avoid update during transition)
	// 校验循环蒙太奇权重（避免过渡过程中更新）
	if (FAnimMontageInstance* CircleMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, CircleMontage))
	{
		// 检查移动弧形的权重是否大于0.25
		if (CircleMontageInstance->GetWeight() > 0.25f)
		{

			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：循环蒙太奇权重(%.2f) 超过阈值(0.25)，过渡中不更新"),CircleMontageInstance->GetWeight());

			return false;
		}
	}

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入移动弧形"));

	// Return the result
	return ResponseMovementCircle(NewDeltaRot.Yaw >= 0.f);
}

/**
 * Triggers circle movement animation (clockwise/counterclockwise) based on input direction and locomotion state. 基于输入方向和运动状态，触发移动循环动画（顺时针/逆时针）
 * @param RightCircle Whether the circle movement is clockwise (true = right circle, false = left circle). 移动循环方向（true=顺时针/右向循环，false=逆时针/左向循环）
 * @return true if circle movement is successfully triggered; false if any condition is not met. 移动循环触发成功返回true；任何条件不满足返回false
 */
bool UVMM_GameplayAbility_Locomotion::ResponseMovementCircle(bool RightCircle)
{
	// --------------------------
	// 1. Locomotion Status Validation
	// 1. 运动状态合法性校验
	// --------------------------

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// Only allow circle movement in [START, PIVOT] status or JUMPMOBILELAND status
	// 仅允许在[起步, 折返]状态或移动跳跃着陆状态触发移动循环
	if (LocomotionStatus < ELocomotionStatus::START)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：运动状态(%s) 小于START，无法触发移动循环"),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());
		return false;
	}
	if (LocomotionStatus > ELocomotionStatus::PIVOT && LocomotionStatus != ELocomotionStatus::JUMPMOBILELAND)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：运动状态(%s) 不在[START, PIVOT]或JUMPMOBILELAND范围内"),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString());
		return false;
	}

	// --------------------------
	// 2. Core Component Validation
	// 2. 核心组件校验
	// -------------------------- 

	// Validate Animation Instance (required for montage creation/playback)
	// 验证动画实例（蒙太奇创建/播放必需）
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (theAnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return false;
	}

	// Validate Neon Movement Component (get gait, direction, locomotion params)
	// 验证Neon运动组件（获取步态、方向、运动参数等）
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!theMovementComp)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：Neon角色运动组件无效"));
		return false;
	}

	// --------------------------
	// 3. Circle Movement Condition Check
	// 3. 移动循环前置条件校验
	// --------------------------

	// Skip if circle montage is already playing with the same direction
	// 若目标方向的循环蒙太奇已在播放，直接返回成功（避免重复触发）
	if (UVMM_MontageLibrary::GetMontageIsPlaying(theAnimInstance, CircleMontage) && IsAnimatedRightCircelDirection == RightCircle)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：循环蒙太奇已在播放（方向为右方向：%hhd）"),RightCircle);
		return true;
	}

	// Validate Locomotion Data Asset (core config for circle movement)
	// 验证运动DA数据（移动循环的核心配置）
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动DA数据无效"));
		return false;
	}

	// Check if DA allows circle movement (bEnableCircleMovement flag)
	// 检查DA是否允许移动循环（bEnableCircleMovement配置）
	if (!LocomotionData->CanResponseCircle())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动DA禁用移动循环"));
		return false;
	}

	// Only allow circle movement in Pivotal Rotation Mode
	// 仅支持轴向旋转模式下的移动循环
	if (!AvatarCharacter->IsPivotalRotationMode4GameplayTag())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：角色未处于轴向旋转模式"));
		return false;
	}

	// --------------------------
	// 4. Get Core Locomotion Data
	// 4. 获取核心运动数据
	// --------------------------
	
	// Get current movement data
	const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();				// 当前步态（走/跑）
	const EAngleDirection MoveFootDirection = GetDesiredInputDirection();										// 脚部期望方向（左/右/前）
	const ECardinalDirection MoveDirection = theMovementComp->GetAdjustMovementCardinalDirection();				// 调整后移动方向（前/后/左/右）
	const EInputDirection InputDirection = theMovementComp->InputDirection;										// 原始输入方向
	const ECardinalDirection& LastMoveDirection = theMovementComp->GetAdjustLastMovementCardinalDirection();	// 上一次移动方向（用于降级处理）

	// --------------------------
	// 5. Locomotion Params Validation
	// 5. 运动参数校验
	// --------------------------
	
	// Get circle movement params from DA (direction: 1=Right, -1=Left)
	// 从DA获取移动循环参数（方向标识：1=右向，-1=左向）
	const FLocomotionParams* LocomotionParams = nullptr;
	// const FLocomotionParams* theLocomotionParams = LocomotionData->GetMovingCircleParams(theGaitAxisRange, theMoveDirection, RightCircle ? 1.f : -1.f);

	// Validate params (ensure non-null and valid config)
	// 校验参数有效性（非空+配置合法）
	if (LocomotionParams == nullptr || !LocomotionParams->IsValid())
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：循环运动参数无效 - 步态：%s，移动方向：%s，循环方向为右方向：%hhd"),*CurrentGait.GetTagName().ToString(),
		 *UVMM_Library::GetCardinalDirectionString(MoveDirection),
		 RightCircle);

		return false;
	}

	// --------------------------
	// 6. Montage Creation & Configuration
	// 6. 蒙太奇创建与配置
	// --------------------------
	
	// Build skill parameter group (bind DA and params index)
	// 构建技能参数组（绑定DA和参数索引）
	const FVirtualSkillParamsGroup CircleSkillParamsGroup(LocomotionData, LocomotionParams->Index);

	// Get montage playback config from params (play rate + start position)
	// 从参数获取蒙太奇播放配置（播放速率+起始位置）
	float PlayRate = LocomotionParams->PlayRate;
	float StartPosition = LocomotionParams->StartPosition;

	// Create dynamic circle montage
	// 创建动态循环蒙太奇
	UAnimMontage* thePlayMontage = UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(theAnimInstance, LocomotionParams);

	// --------------------------
	// 7. Pose Search (Smooth Transition)
	// 7. 姿态搜索（平滑过渡）
	// --------------------------

	// Clear existing montage bind events to avoid duplicate callbacks
	// 清理已有蒙太奇绑定事件，防止重复回调
	UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());

	// Use pose search to calculate smooth start position (match last montage's pose)
	// 通过姿态搜索计算平滑起始位置（匹配上一个蒙太奇的姿态）
	if (UAnimMontage* theLastMontage = GetLocomotionMontage())
	{
		if (FAnimMontageInstance* LastMontageInstance = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, theLastMontage))
		{
			StartPosition = UVMM_PoseSearchLibrary::ComparePosesAsMontageInstance(theAnimInstance, LastMontageInstance, thePlayMontage, LocomotionData->PoseSearchBones, LocomotionParams->SearchRanges);
		}
	}

	// --------------------------
	// 8. Play Circle Montage & Update State
	// 8. 播放循环蒙太奇并更新状态
	// --------------------------
	
	// Record trajectory data (for state recovery/fallback)
	// 记录轨迹数据（用于状态恢复/降级）
	TrajectoryGait = CurrentGait;
	TrajectoryLocomotionStatus = ELocomotionStatus::CIRCLE;
	IsAnimatedRightCircelDirection = RightCircle;

	// Play circle montage via PlaySkillMontage (handles replication and event binding)
	// 通过PlaySkillMontage播放循环蒙太奇（处理复制和事件绑定）
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::CIRCLE, CircleSkillParamsGroup, thePlayMontage, PlayRate, StartPosition);

	// Fail fast if montage play failed
	// 蒙太奇播放失败，清理轨迹数据并返回
	if (MontageLocalID == INDEX_NONE)
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：循环运动参数无效 - 步态：%s，移动方向：%s，循环方向为右方向：%hhd"),*CurrentGait.GetTagName().ToString(),
		 *UVMM_Library::GetCardinalDirectionString(MoveDirection),
		 RightCircle);

		// Clear invalid play state.
		TrajectoryGait.Reset();
		TrajectoryLocomotionStatus.Reset();
		return false;
	}

	// Clear trajectory data (no longer needed after successful play)
	// 蒙太奇播放成功，清理轨迹数据.
	TrajectoryGait.Reset();
	TrajectoryLocomotionStatus.Reset();

	// Cache circle montage and update locomotion state
	// 缓存循环蒙太奇并更新运动状态
	CircleMontage = thePlayMontage;
	LocomotionMontages.Add(ELocomotionStatus::CIRCLE, {thePlayMontage, MontageLocalID});
	SetLocomotionStatus(ELocomotionStatus::CIRCLE);

	// Output debug log with montage playback information
	// 输入移动弧形播放成功的日志信息
/*
	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("响应并播放移动弧形成功, [运动状态] %s,  [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [当前旋转模式] %s,  [当前姿态] %s,  [当前角度方向] %s,  [当前输入方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
	   *GetNameSafe(thePlayMontage),
	   MontageLocalID,
	   AvatarCharacter->GetCurrentRotationModeGameplayTag().GetTagLeafName(),
	   AvatarCharacter->GetCurrentStanceGameplayTag().GetTagLeafName(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Pivot.AngleDirection).ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Pivot.InputDirection).ToString()
	   );
*/

	// --------------------------
	// 9. Return Result
	// 9. 返回结果
	// --------------------------
	return MontageLocalID != INDEX_NONE;
}

void UVMM_GameplayAbility_Locomotion::OnEnvironmentChangedEventCallback(const FGameplayTag InTag, int32 InTagCount)
{
	if (InTagCount <= 0)
	{
		return;
	}

	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return;
	}
	
	// Get and validate animation instance
	// 获取并验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return;
	}

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (MovementComp == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("移动组件无效"));
		return;
	}

	// Get current movement data
	const FGameplayTag CurrentGait = MovementComp->CharacterBase->GetCurrentGaitGameplayTag();				// 当前步态（走/跑）
	const EAngleDirection MoveFootDirection = GetDesiredInputDirection();										// 脚部期望方向（左/右/前）
	const ECardinalDirection MoveDirection = MovementComp->GetAdjustMovementCardinalDirection();				// 调整后移动方向（前/后/左/右）
	const EInputDirection InputDirection = MovementComp->InputDirection;										// 原始输入方向
	const ECardinalDirection& LastMoveDirection = MovementComp->GetAdjustLastMovementCardinalDirection();		// 上一次移动方向（用于停步）
	const float CurrentSpeed2D = MovementComp->Velocity.Size2D();
	
	switch (GetLocomotionStatus())
	{
		case ELocomotionStatus::MOVING:
			{
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试切换Loop动画; 原因：EnvironmentTag %s 了%s标签"),InTagCount > 0 ? TEXT("增加") : TEXT("删除"),
				*InTag.GetTagLeafName().ToString());

				ResponseMovementLoop(CurrentGait, MoveDirection);
			}
			break;
			
		default:
			break;
	}
}

#pragma endregion


#pragma region Pivot

/**
 * Updates movement pivot (direction reversal) state, validates trigger conditions, calculates rotation differences, and triggers pivot logic if conditions are met.
 * 更新移动折返（方向反转）状态，验证触发条件，计算旋转差值，满足条件则触发折返逻辑
 * @param InDeltaSeconds Frame interval time (in seconds) for time-based checks. 用于时间相关检查的帧间隔时间（秒）
 * @param InLastDirection Output parameter to store the last movement direction (updated in specific logic). 输出参数，用于存储上一次移动方向（在特定逻辑中更新）
 * @return True if movement pivot is successfully triggered; false otherwise. 若成功触发移动折返则返回true；否则返回false
 */
bool UVMM_GameplayAbility_Locomotion::UpdateMovementPivot(const float InDeltaSeconds, ECardinalDirection* InLastDirection)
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
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色运动组件无效"));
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
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效或非本地控制角色"));
		return false;
	}

	// Get and validate animation instance
	// 获取并验证动画实例
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
	if (theAnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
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
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 通过原因：折返需要等待时长是 %.2f , 当前累计帧时间是%.2f"),NeededWaitTime,ResponsePivotAccumulateTime);

		ResponsePivotAccumulateTime = 0.f; // 重置累计时间
	}
	else
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 当前累计帧时间(%.2f)未达DA设定的折返需要等待时长阈值(%.2f)，不触发折返"),NeededWaitTime,ResponsePivotAccumulateTime);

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

					NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 通过原因：旋转曲线值(%.2f)低于DA阈值(%.2f)，不触发折返"),theCurveValue,LocomotionData->ResponsePivotRotationAlpha);

				return false;
			}
		}

		// Trigger pivot only in pivotal rotation mode
		// 仅在轴向旋转模式下处理折返
		if (AvatarCharacter->IsPivotalRotationMode4GameplayTag()/* || theMoveDirection == ECardinalDirection::Forward*/)
		{
// 			if (ActivatedInputDirection == theInputDirection)
// 			{
// 				return false;
// 			}

			// Check the response angle is valid
			const float theResponseAngle = LocomotionData->GetResponsePivotAngle(); // DA配置的折返触发角度
			bool bResponsePivot = FMath::Abs(DeltaRot.Yaw) >= theResponseAngle; // 初始角度判断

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
				NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 通过原因：修正后旋转角度未达阈值，不触发折返"));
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
		
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT(" 通过原因：所有验证通过，尝试进入移动折返逻辑")
		   );


	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("[UpdateMovementPivot] 准备调用ResponseMovementPivot | 角度差=%.1f°, 当前步态=%s"),FMath::Abs(DeltaRot.Yaw), *CurrentGait.GetTagName().ToString());

		
		// Trigger movement pivot after all validations are passed
		// 所有验证通过后，触发移动折返逻辑
		return ResponseMovementPivot(CurrentGait, theMoveFootDirection,theMoveDirection);
	}

	// Return the result
	return false;
}

/**
 * Triggers movement pivot (direction reversal) logic: validates components, retrieves optimal locomotion params, plays pivot montage, and updates locomotion state/cache.
 * 触发移动折返（方向反转）逻辑：验证组件有效性、获取最优运动参数、播放折返蒙太奇、更新运动状态与缓存
 * @param InGait Current gait gameplay tag (e.g., walk, run) to match pivot animation. 当前步态游戏性标签（如行走、奔跑），用于匹配折返动画
 * @param InFaceDirection Desired facing angle direction (e.g., left, right) for pivot. 折返的期望朝向角度方向（如左、右）
 * @param InDirection Current cardinal movement direction (e.g., forward, backward). 当前基本移动方向（如前、后）
 * @return True if pivot montage is successfully played and state is updated; false otherwise. 若折返蒙太奇成功播放且状态更新则返回true；否则返回false
 */
bool UVMM_GameplayAbility_Locomotion::ResponseMovementPivot(const FGameplayTag& InGait, const EAngleDirection& InFaceDirection, const ECardinalDirection& InDirection)
{
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// Get and validate character movement component
	// 获取并验证角色运动组件
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!theMovementComp)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色运动组件无效"));
		return false;
	}
	
	// Get and validate animation instance
	// 获取并验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (!AnimInstance)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：动画实例无效"));
		return false;
	}
	
	// Validate locomotion DA data (core config for pivot params)
	// 验证运动DA数据（折返参数的核心配置）
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动DA数据无效"));
		return false;
	}

	// Validate animation chooser if chooser table is enabled in DA
	// 若DA启用选择器表，则验证选择器配置有效性
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：DA启用选择器表，但选择器配置无效"));
		return false;
	}
	
	// Check if DA config allows pivot step for current gait
	// 检查DA配置是否允许当前步态触发折返步骤
	if (!LocomotionData->CanResponsePivotStep(InGait))
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：DA配置不允许当前步态(%s)触发折返"), *InGait.GetTagName().ToString());
		return false;
	}

	// If DA enables "pivot → start" logic, redirect to start response (bypass pivot montage)
	// 若DA启用“折返转起步”逻辑，则重定向到起步响应（跳过折返蒙太奇）
	if (LocomotionData->bResponsePivotStartStep)
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入移动起步， [运动状态] %s,  [输入步态] %s,  [输入角度方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
		   *InGait.GetTagLeafName().ToString(),
		   *UEnum::GetDisplayValueAsText(InFaceDirection).ToString()
		   );

		return ResponseMovementStart(InGait, InFaceDirection,InDirection);
	}
	
	// Get current foot position index (reserved for future foot-specific logic; not used currently)
	// 获取当前脚部位置索引（为后续脚部特定逻辑预留，当前未使用）
	const int32 theFootIndex = GetFootPosition();

	// Get latest current gait (ensure consistency with real-time movement state)
	// 获取最新当前步态（确保与实时移动状态一致）
	const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	
	// Base pivot params: default filter (no specific foot selection)
	// 基础折返参数：默认筛选（不指定特定脚部）
	FChooserFilterParameters ChooserFilterParams_Pivot = GetChooserFilterParameters(ELocomotionStatus::PIVOT, FChooserFootPositionSelection());
	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Pivot) ;

	CurrentChooserFileterParam = ChooserFilterParams_Pivot;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();

	// Playback position for optimal pose matching (output by ComparePose)
	// 最优姿势匹配的播放位置（由ComparePose输出）
	float theSearchPosition = 0.f;

	// Foot-specific pivot params: compare left/right foot params to select optimal one (NEW logic)
	// 脚部特定折返参数：对比左右脚参数，选择最优姿势（新增逻辑）
	
#if 1 // NEW
	
	// Left Foot (LF) pivot params: filter for left foot selection
	// 左脚（LF）折返参数：筛选左脚相关配置
	FChooserFilterParameters ChooserFilterParams_Pivot_LF = GetChooserFilterParameters(ELocomotionStatus::PIVOT, FChooserFootPositionSelection(true, -1));
	const FLocomotionParams* LocomotionParams_LF = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Pivot_LF) ;

	// Right Foot (RF) pivot params: filter for right foot selection
	// 右脚（RF）折返参数：筛选右脚相关配置
	FChooserFilterParameters ChooserFilterParams_Pivot_RF = GetChooserFilterParameters(ELocomotionStatus::PIVOT, FChooserFootPositionSelection(true, 1));
	const FLocomotionParams* LocomotionParams_RF = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Pivot_RF);

	// Compare base/LF/RF params, select optimal one (updates theSearchPosition)
	// 对比基础/左脚/右脚参数，选择最优运动参数（更新theSearchPosition）
	theLocomotionParams = ComparePose({ theLocomotionParams, LocomotionParams_LF, LocomotionParams_RF }, theSearchPosition);

	CurrentChooserFileterParam = theLocomotionParams ==  LocomotionParams_LF ? ChooserFilterParams_Pivot_LF : ChooserFilterParams_Pivot_RF;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();
#endif

	// Validate final selected locomotion params (must have valid montage/config)
	// 验证最终选中的运动参数（需包含有效蒙太奇/配置）
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动参数无效，步态：%s, 朝向方向：%s"),*CurrentGait.GetTagName().ToString(),
		   *UVMM_Library::GetAngleDirectionString(InFaceDirection)
		   );

		return false;
	}

	// Create skill parameter group (associate DA data with selected params index)
	// 创建技能参数组（关联运动DA数据与选中参数的索引）
	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, theLocomotionParams->Index);

	// Set Montage Params
	// 获取蒙太奇播放参数：
	float thePlayRate = theLocomotionParams->PlayRate; // 从DA配置获取的播放速率
	float theStartPosition = FMath::Max(theLocomotionParams->StartPosition, theSearchPosition); // 取参数默认起始位置与最优搜索位置的最大值（确保播放位置正确）

	// Set trajectory status (for subsequent logic to recognize pivot state)
	// 设置轨迹状态（供后续逻辑识别当前为折返状态）
	TrajectoryGait = CurrentGait; // 缓存当前步态到轨迹数据
	TrajectoryLocomotionStatus = ELocomotionStatus::PIVOT; // 标记轨迹状态为折返

	// Clear existing montage bind events for pivot (avoid duplicate events)
	// 清理折返蒙太奇已有的绑定事件（避免重复事件触发）
	// Note: Forced to true (original condition: LocomotionStatus == PIVOT)
	// 注：当前强制清理（原始条件为“当前运动状态是折返”）
	if (true/*LocomotionStatus == ELocomotionStatus::PIVOT*/)
	{
		UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());
	}

	// Adjust start position if current state is START/STOP (blend time compensation)
	// 若当前状态是起步/停止，调整蒙太奇起始位置（补偿淡入/淡出时间）
	if (LocomotionStatus == ELocomotionStatus::START)
	{
		if (FAnimMontageInstance* theStartMontageInstance = UVMM_MontageLibrary::GetMontageInstance(GetAnimInstanceFromActorInfo(), StartMontage))
		{
			// Note: Original logic commented out (reserved for future blend time adjustment)
			// 注：原始调整逻辑已注释（为后续淡入时间补偿预留）
			//theStartPosition += theStartMontageInstance->GetBlendTime() * theStartMontageInstance->GetWeight();
		}
	}
	else if (LocomotionStatus == ELocomotionStatus::STOP)
	{
		if (FAnimMontageInstance* theStopMontageInstance = UVMM_MontageLibrary::GetMontageInstance(GetAnimInstanceFromActorInfo(), StopMontage))
		{
			// Add stop montage's blend time (weight-adjusted) to start position (avoid cut-off)
			// 将停止蒙太奇的混出时间（按权重调整）加入起始位置（避免动画截断）
			theStartPosition += theStopMontageInstance->GetBlendTime() * theStopMontageInstance->GetWeight();
		}
	}

	// Play the skill params
	// 播放折返的蒙太奇
	UAnimMontage* thePlayMontage = nullptr;
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::PIVOT, theSkillParamsGroup, thePlayMontage, thePlayRate, theStartPosition);
	if (MontageLocalID == INDEX_NONE)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：播放折返蒙太奇失败，本地ID无效")
		   );
		
		// Reset invalid trajectory state (avoid residual state)
		// 重置无效的轨迹状态（避免残留状态影响后续逻辑
		TrajectoryGait.Reset();
		TrajectoryLocomotionStatus.Reset();
		return false;
	}
	
	// Add motion warping target (ensure character rotates to desired direction during pivot)
	// 添加运动扭曲目标（确保折返过程中角色旋转至期望方向）
	if (AvatarCharacter)
	{
		if (UMotionWarpingComponent* WarpingComponent = AvatarCharacter->MotionWarpingComponent)
		{
			FMotionWarpingTarget WarpingTarget;
			WarpingTarget.Name = "Locomotion"; // 与动画通知中的扭曲目标名保持一致
			WarpingTarget.Location = AvatarCharacter->GetActorLocation(); // 使用角色当前位置
			WarpingTarget.Rotation = GetDesiredInputRotation(); // 扭曲至期望输入旋转
			TargetPivotRotation = WarpingTarget.Rotation; // 缓存折返目标旋转（供后续检查使用）

			/*UKismetSystemLibrary::DrawDebugArrow(this, WarpingTarget.Location, WarpingTarget.Location + WarpingTarget.Rotation.Vector() * 100.f, 100.f, FLinearColor::Yellow, 5.f, 2.f);*/

			// Update warping target (create if not exist, overwrite if exist)
			// 更新扭曲目标（不存在则创建，存在则覆盖）
			WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
		}
	}

	// Reset trajectory status (response montage blend out, avoid residual state)
	// 重置轨迹状态（响应蒙太奇淡出，避免残留状态）
	TrajectoryGait.Reset();
	TrajectoryLocomotionStatus.Reset();

	// Cache pivot-related data (for subsequent logic/state checks)
	// 缓存折返相关数据（供后续逻辑/状态检查使用）
	PivotMontage = thePlayMontage; // 缓存当前播放的折返蒙太奇
	LocomotionMontages.Add(ELocomotionStatus::PIVOT, {thePlayMontage, MontageLocalID}); // 添加到运动蒙太奇映射表
	ResponsePivotTime = FPlatformTime::Seconds(); // 记录折返触发时间（供间隔检查使用）
	ActivatedInputDirection = theMovementComp->InputDirection; // 缓存触发时的输入方向
	SetLocomotionStatus(theLocomotionParams->LocomotionStatus); // 更新当前运动状态

	// Output debug log with montage playback information

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("响应并播放折返动画成功, [运动状态] %s,  [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(GetLocomotionStatus()).ToString(),
	   *GetNameSafe(thePlayMontage),
	   MontageLocalID,
	   *ChooserFilterParams_Pivot.RotationMode.ToString(),
	   *ChooserFilterParams_Pivot.Stance.ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Pivot.AngleDirection).ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Pivot.InputDirection).ToString()
	   );


	// Always cache the current movement direction, it will be used for the comparison of the next frame
    //LastMovementDirectionAsPivot = theMovementComp->GetMovementDirection();

	// Reset last movement direction (ensure next direction check is accurate)
	// 重置上一次移动方向（确保下一次方向检查准确）
	theMovementComp->ResetMovementDirection();

	// Return the result
	return MontageLocalID != INDEX_NONE;
}

#pragma endregion


#pragma region Stop

void UVMM_GameplayAbility_Locomotion::OnAutoStopTimerEvent()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Check the movement component is valid
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (theMovementComp == nullptr)
	{
		World->GetTimerManager().ClearTimer(AutoStopTimerHandle);
		return;
	}
	
	// Check the avatar character is valid
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(theMovementComp->GetCharacterOwner());
	if (AvatarCharacter == nullptr)
	{
		return;
	}

	if (theMovementComp->HasPlayerInput())
	{
		World->GetTimerManager().ClearTimer(AutoStopTimerHandle);
		return;
	}

	if (!LocomotionData)
	{
		World->GetTimerManager().ClearTimer(AutoStopTimerHandle);
		return;
	}

	const float RotationCurveValue = GetRotationAlphaCuvre(GetLocomotionMontage());
	if (RotationCurveValue < LocomotionData->ResponseStopIntervalCurveAlpha)
	{
		return;
	}

	// Get current movement data
	const FGameplayTag CurrentGait = theMovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	const EAngleDirection theMoveFootDirection = GetDesiredInputDirection();
	const ECardinalDirection theMoveDirection = theMovementComp->GetAdjustMovementCardinalDirection();
	const ECardinalDirection theLastMoveDirection = theMovementComp->GetAdjustLastMovementCardinalDirection();


	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("尝试进入停步, 原因: 响应延迟停步回调; 当前角色信息: [运动状态] %s, [旋转模式] %s,  [姿态] %s, [步态] %s, [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
	   *theMovementComp->CharacterBase->CurrentRotationModeGameplayTag.GetTagLeafName().ToString(),
	   *theMovementComp->CharacterBase->CurrentStanceGameplayTag.GetTagLeafName().ToString(),
	   *theMovementComp->CharacterBase->GetCurrentGaitGameplayTag().ToString(),
	   *UEnum::GetDisplayValueAsText(theMovementComp->MovementDirection).ToString(),
	   *UEnum::GetDisplayValueAsText(theMovementComp->InputDirection).ToString()
	   );

	ResponseMovementStop(CurrentGait, theLastMoveDirection);

	World->GetTimerManager().ClearTimer(AutoStopTimerHandle);
}


/**
 * Triggers movement stop logic: validates components, calculates stop-related data (foot index, stop section), retrieves optimal stop animation parameters, plays stop montage, and binds early blend-out events.
 * 触发移动停止逻辑：验证组件有效性、计算停止相关数据（脚部索引、停止分段）、获取最优停止动画参数、播放停止蒙太奇并绑定提前淡出事件
 * @param InGait Gait gameplay tag for the stop animation (matches the gait before stopping). 停止动画对应的步态标签（与停止前的步态一致）
 * @param InDirection Cardinal movement direction before stopping (e.g., forward, backward). 停止前的基本移动方向（如前、后）
 * @return True if stop montage is successfully played; false otherwise. 若停止蒙太奇成功播放则返回true；否则返回false
 */
bool UVMM_GameplayAbility_Locomotion::ResponseMovementStop(const FGameplayTag& InGait, const ECardinalDirection& InDirection)
{
	// --------------------------
	// 1. Validate core components
	// --------------------------

	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// Get and validate animation instance 
	// 获取并验证动画实例
 	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("警告：动画实例无效，无法触发停止"));
		return false;
	}
	
	// Get and validate Neon movement component (provides input/playback state)
	// 获取并验证Neon运动组件
	UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!theMovementComp)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：Neon角色运动组件无效"));
		return false;
	}

	// Validate locomotion DA data (core config for stop parameters)
	// 验证运动DA数据
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动数据（LocomotionData）无效"));
		return false;
	}

	// Validate animation chooser if chooser table is enabled in DA
	// 若DA启用选择器表，则验证动画选择器有效性
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：DA启用选择器表，但AnimationChooser无效"));
		return false;
	}

	// Check if DA config allows stop step (configurable in DA)
	// 检查DA配置是否允许停止动作（在DA中配置）
	if (!LocomotionData->CanResponseStopStep())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：DA配置不允许停止（CanResponseStopStep返回false）"));
		return false;
	}

	// --------------------------
	// 2. Calculate stop-related data
	// --------------------------

	// 2.1 Determine foot index (used for stop animation alignment)
	// 2.1 计算脚部索引（用于停止动画对齐）
	
	int32 theFootIndex = 1;	// 默认脚部索引（1=右）
	FVector2f theLastRatePositionData;	// X=播放速率，Y=上一个运动蒙太奇的播放位置
	UAnimMontage* theLastMontage = GetLocomotionMontage();	// 获取上一个播放的运动蒙太奇
	// Check if last montage is playing and get its rate/position
	// 检查上一个蒙太奇是否在播放，并获取其速率/位置
	const bool bHasPlayingLastMontage = UVMM_MontageLibrary::GetMontagePlayRatePosition(AnimInstance, theLastMontage, theLastRatePositionData.X, theLastRatePositionData.Y, false);
	if (bHasPlayingLastMontage)
	{
		// Search the curve data
		bool bHasCurveData = false;
		// Get foot position curve value from last montage (to determine current foot)
		// 从上个蒙太奇获取脚部位置曲线值（判断当前支撑脚）
		const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(theLastMontage, LocomotionData->GetFootPositionCurveName(), theLastRatePositionData.Y, bHasCurveData);

		// Convert curve value to foot index if curve data exists
		// 若曲线数据存在，将曲线值转换为脚部索引（整数映射）
		if (bHasCurveData)
		{
			theFootIndex = FMath::TruncToInt(theCurveValue);
		}
	}

	// 2.2 Determine stop section (Normal/Immediate; affects animation playback)
	// 2.2 确定停止分段（正常/立即；影响动画播放方式）
	
	const EInputDirection StopDirection = theMovementComp->LastInputDirection;	// 停止前的输入方向	
	ELocomotionStopSection StopSection = ELocomotionStopSection::Normal;	// 默认：正常停止

	// Use Immediate stop if current state is START and montage is in early phase
	// 若当前状态为起步，且蒙太奇处于早期阶段（权重不足/位置靠前），使用立即停止
	if (LocomotionStatus == ELocomotionStatus::START)
	{
		if (FAnimMontageInstance* ActivatedMontageInstance = UVMM_MontageLibrary::GetMontageInstance(AnimInstance, GetLocomotionMontage()))
		{
			// Immediate stop condition: montage weight not full OR position ≤ 0.3s
			// 立即停止条件：蒙太奇权重未达满值 或 播放位置≤0.3秒
			if (!FAnimWeight::IsFullWeight(ActivatedMontageInstance->GetWeight()) || ActivatedMontageInstance->GetPosition() <= 0.3f)
			{
				StopSection = ELocomotionStopSection::Immediate;
			}
		}
	}

	// --------------------------
	// 3. Get optimal stop parameters
	// --------------------------
	
	// Base stop parameters (no specific foot selection)
	// 基础停止参数（不指定特定脚部）
	FChooserFilterParameters ChooserFilterParams_Stop = GetChooserFilterParameters(ELocomotionStatus::STOP, FChooserFootPositionSelection());
	const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Stop) ;

	CurrentChooserFileterParam = ChooserFilterParams_Stop;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();
	
	float theSearchPosition = 0.f; // 从姿势对比得到的最优播放位置

	// Foot-specific stop parameters (compare left/right to select optimal pose; NEW logic)
	// 脚部特定停止参数（对比左右脚选择最优姿势；新增逻辑）
#if 1 // NEW
	
	// Left Foot (LF) stop params: filter for left foot (-1 = left foot flag)
	// 左脚（LF）停止参数：筛选左脚配置（-1=左脚标记）
	FChooserFilterParameters ChooserFilterParams_Stop_LF = GetChooserFilterParameters(ELocomotionStatus::STOP, FChooserFootPositionSelection(true, -1));
	const FLocomotionParams* LF_PARAMS = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Stop_LF) ;

	// Right Foot (RF) stop params: filter for right foot (1 = right foot flag)
	// 右脚（RF）停止参数：筛选右脚配置（1=右脚标记）
	FChooserFilterParameters ChooserFilterParams_Stop_RF = GetChooserFilterParameters(ELocomotionStatus::STOP, FChooserFootPositionSelection(true, 1));
	const FLocomotionParams* RF_PARAMS = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Stop_RF);

	// Compare base/LF/RF params and select optimal one (updates theSearchPosition)
	// 对比基础/左脚/右脚参数，选择最优运动参数（更新theSearchPosition）
	theLocomotionParams = ComparePose({ theLocomotionParams, LF_PARAMS, RF_PARAMS}, theSearchPosition);
	
	CurrentChooserFileterParam = theLocomotionParams ==  LF_PARAMS ? ChooserFilterParams_Stop_LF : ChooserFilterParams_Stop_RF;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();
	
#endif

	// Validate final stop parameters (must have valid animation asset)
	// 验证最终停止参数（必须包含有效的动画资源）
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{

		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("警告：停步参数无效, [运动状态] %s, [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
		   *ChooserFilterParams_Stop.RotationMode.ToString(),
		   *ChooserFilterParams_Stop.Stance.ToString(),
		   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.AngleDirection).ToString(),
		   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.InputDirection).ToString()
		   );

		return false;
	}

	// Create skill parameter group (associate DA data with params index)
	// 创建技能参数组（关联DA数据与参数索引）
	const FVirtualSkillParamsGroup theSkillParamsGroup(LocomotionData, theLocomotionParams->Index);

	// Calculate montage start position: max of default start & optimal search position
	// 计算蒙太奇起始位置：取默认起始位置与最优搜索位置的最大值
	float thePlayRate = theLocomotionParams->PlayRate;
	float theStartPosition = FMath::Max(theLocomotionParams->StartPosition, theSearchPosition);

	// Adjust start position using meta data (for early stop in START/PIVOT state)
	// 利用元数据调整起始位置（针对起步/折返状态的早期停止）
	if (bHasPlayingLastMontage)
	{
		switch (LocomotionStatus)
		{
			case ELocomotionStatus::START:
			case ELocomotionStatus::PIVOT:
				// Use meta start position if last montage is in early phase (<0.4s)
				// 若上个蒙太奇处于早期阶段（<0.4秒），使用元数据起始位置（动态速度适配）
				if (theLastRatePositionData.Y < 0.4f) // Should calculate dynamic speed
				{
					if (theLocomotionParams->MetaStartPosition.Num() > 0)
					{
						theStartPosition = FMath::Max(theStartPosition, theLocomotionParams->MetaStartPosition[0]);
					}
				}
				break;
		}
	}

	// Clear existing bind events for current locomotion montage (avoid duplicate callbacks)
	// 清理当前运动蒙太奇的绑定事件（防止重复回调）

	// Note: Forced to true (original condition: LocomotionStatus == STOP)
	// 注：当前强制清理（原始条件为“当前运动状态是停止”）

	if (true/*LocomotionStatus == ELocomotionStatus::STOP*/)
	{
		UVMM_MontageLibrary::ClearMontageBindEvent(GetAnimInstanceFromActorInfo(), GetLocomotionMontage());
	}

	// --------------------------
	// 5. Play stop montage
	// --------------------------
	
	// Play the skill params
	// 播放停步蒙太奇
	UAnimMontage* thePlayMontage = nullptr;
	const int32 MontageLocalID = PlaySkillMontage(ELocomotionStatus::STOP, theSkillParamsGroup, thePlayMontage, thePlayRate, theStartPosition);

	// If montage play fails, return early
	// 若蒙太奇播放失败，提前返回
	if (MontageLocalID == INDEX_NONE)
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：播放停止蒙太奇失败，本地ID %d 无效, [运动状态] %s, [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "),MontageLocalID,
		   *UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
		   *ChooserFilterParams_Stop.RotationMode.ToString(),
		   *ChooserFilterParams_Stop.Stance.ToString(),
		   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.AngleDirection).ToString(),
		   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.InputDirection).ToString()
		   );

		return false;
	}

	// --------------------------
	// 6. Debug log & state cache
	// --------------------------

	// Cache stop-related data (for subsequent state checks)
	// 缓存停止相关数据（供后续状态检查使用）
	JumpLandGait = FGameplayTag::EmptyTag;	// 清除跳跃着陆步态标签（避免残留状态影响停止逻辑）
	StopMontage = thePlayMontage;	// 缓存当前播放的停止蒙太奇
 	LocomotionMontages.Add(ELocomotionStatus::STOP, {thePlayMontage, MontageLocalID});	// 添加到运动蒙太奇映射表
	SetLocomotionStatus(theLocomotionParams->LocomotionStatus);	// 更新当前运动状态

	// Bind event to respond to early stop blend-out (supports quick input response)
	// 绑定提前停止淡出事件（支持快速输入响应）
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent && EarlyStopBlendOutTags.IsValid())
	{
		// Bind new early blend-out event
		// 绑定新的提前淡出事件
		EarlyStopBlendOutEventHandle = theAbilityComponent->AddGameplayEventTagContainerDelegate(EarlyStopBlendOutTags, FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &UVMM_GameplayAbility_Locomotion::OnEarlyStopBlendOutEvent));
	}
	
	// Output debug log with montage playback information

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("响应并播放停步动画成功,  [运动状态] %s,  [播放蒙太奇] %s,  [蒙太奇本地ID] %d,  [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "),*GetNameSafe(thePlayMontage),
	   *UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
	   MontageLocalID,
	   *ChooserFilterParams_Stop.RotationMode.ToString(),
	   *ChooserFilterParams_Stop.Stance.ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.AngleDirection).ToString(),
	   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.InputDirection).ToString()
	   );


	// Return success (montage local ID is valid)
	// 返回成功（蒙太奇本地ID有效）
	return MontageLocalID != INDEX_NONE;
}

void UVMM_GameplayAbility_Locomotion::OnEarlyStopBlendOutEvent(FGameplayTag InEventTag, const FGameplayEventData* InPayload)
{
	// Remove the event bind
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (theAbilityComponent)
	{
		theAbilityComponent->RemoveGameplayEventTagContainerDelegate(EarlyStopBlendOutTags, EarlyStopBlendOutEventHandle);
	}

	// Response movement direction
	if (UNeonCharacterMovementComponentBase* theMovementComp = GetVirtualCharacterMovementComponentFromActorInfo())
	{
		if (!theMovementComp->HasPlayerInput())
		{
			// Check the animation instance is valid
			UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo();
			if (theAnimInstance == nullptr)
			{
				return;
			}

			// Stop the montage
			UVMM_MontageLibrary::MontageStop(theAnimInstance, StopMontage);
		}
	}
}

/**
 * Calculates the acceptable radius for locomotion stop (combines root motion size and blending motion size).
 * 计算移动停步的可接受半径（根运动平移大小 + 混合运动大小之和）
 * @return Acceptable stop radius (positive value = valid; -1.f = invalid). 停步可接受半径（正值有效；-1.f无效）
 */
float UVMM_GameplayAbility_Locomotion::GetAcceptableRadius(bool bIsMaxDist)
{
	// --------------------------
	// 1. 核心组件与数据校验
	// --------------------------

	// Get and validate Neon character instance
	// 获取并验证Neon角色实例
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：角色实例无效（转换为ANeonCharacterBase失败）"));
		return false;
	}
	
	// Get and validate animation instance 
	// 获取并验证动画实例
	UAnimInstance* AnimInstance = GetAnimInstanceFromActorInfo();
	if (AnimInstance == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("警告：动画实例无效，无法触发停止"));
		return -1.f;
	}
	
	// Get and validate Neon movement component (provides input/playback state)
	// 获取并验证Neon运动组件
	UNeonCharacterMovementComponentBase* MovementComp = GetVirtualCharacterMovementComponentFromActorInfo();
	if (!MovementComp)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Error, TEXT("退出原因：Neon角色运动组件无效"));
		return false;
	}
	
	// Validate locomotion DA data (core config for stop parameters)
	// 验证运动DA数据
	if (LocomotionData == nullptr)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：运动数据（LocomotionData）无效"));
		return -1.f;
	}

	// Check if DA config allows stop step (configurable in DA)
	// 检查DA配置是否允许停止动作（在DA中配置）
	if (!LocomotionData->CanResponseStopStep())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("退出原因：DA配置不允许停止（CanResponseStopStep返回false）"));
		return -1.f;
	}

	// --------------------------
	// 2. 停步参数计算和验证
	// --------------------------
	
    // Base stop parameters (no specific foot selection)
    // 基础停止参数（不指定特定脚部）
    FChooserFilterParameters ChooserFilterParams_Stop = GetChooserFilterParameters(ELocomotionStatus::STOP, FChooserFootPositionSelection());
    const FLocomotionParams* theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Stop) ;

	CurrentChooserFileterParam = ChooserFilterParams_Stop;
	CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();

	// Optimal playback position obtained from pose comparison (initialized to 0.f)
	// 从姿态对比中获取的最优播放位置（初始化为0.f
    float theSearchPosition = 0.f; 

    // Foot-specific stop parameters (compare left/right to select optimal pose; NEW logic)
    // 脚部特定停止参数（对比左右脚选择最优姿势；新增逻辑）
#if 1 // NEW
    
    // Left Foot (LF) stop params: filter for left foot (-1 = left foot flag)
    // 左脚（LF）停止参数：筛选左脚配置（-1=左脚标记）
    FChooserFilterParameters ChooserFilterParams_Stop_LF = GetChooserFilterParameters(ELocomotionStatus::STOP, FChooserFootPositionSelection(true, -1));
    const FLocomotionParams* LF_PARAMS = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Stop_LF) ;

    // Right Foot (RF) stop params: filter for right foot (1 = right foot flag)
    // 右脚（RF）停止参数：筛选右脚配置（1=右脚标记）
    FChooserFilterParameters ChooserFilterParams_Stop_RF = GetChooserFilterParameters(ELocomotionStatus::STOP, FChooserFootPositionSelection(true, 1));
    const FLocomotionParams* RF_PARAMS = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams_Stop_RF);

    // Compare base/LF/RF params and select optimal one (updates theSearchPosition)
    // 对比基础/左脚/右脚参数，选择最优运动参数（更新theSearchPosition）
    theLocomotionParams = ComparePose({ theLocomotionParams, LF_PARAMS, RF_PARAMS}, theSearchPosition);
	
	CurrentChooserFileterParam = theLocomotionParams ==  LF_PARAMS ? ChooserFilterParams_Stop_LF : ChooserFilterParams_Stop_RF;
    CurrentChooserFileterParam.ChooserName = LocomotionData->AnimationChooser.GetName();
#endif
	
	// Validate final stop parameters (must have valid animation asset)
	// 验证最终停止参数（必须包含有效的动画资源）
	if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	{

	NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Verbose, TEXT("警告：停步参数无效, [运动状态] %s, [旋转模式] %s,  [姿态] %s,  [角度方向] %s,  [输入方向] %s "),*UEnum::GetDisplayValueAsText(LocomotionStatus).ToString(),
		   *ChooserFilterParams_Stop.RotationMode.ToString(),
		   *ChooserFilterParams_Stop.Stance.ToString(),
		   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.AngleDirection).ToString(),
		   *UEnum::GetDisplayValueAsText(ChooserFilterParams_Stop.InputDirection).ToString()
		   );

		return -1.f;
	}

	// --------------------------
	// 5. 可接受半径计算
	// --------------------------
	
	const float theStartPosition = FMath::Max(theLocomotionParams->StartPosition, theSearchPosition);		// 计算最终起始位置：取默认起始位置与最优搜索位置的最大值
	const FTransform MotionTransform = UMotionWarpingUtilities::ExtractRootMotionFromAnimation(theLocomotionParams->Asset, theStartPosition, theLocomotionParams->Asset->GetPlayLength());	// 从停步动画中提取根运动（起始位置到动画结束）
	const float MotionSize = MotionTransform.GetTranslation().Size();	// 计算根运动平移大小（根运动的移动距离）
	const float BlendingMotionSize = MovementComp->Velocity.Size() * theLocomotionParams->BlendIn.GetBlendTime();	// 计算混合运动大小（速度 × 混入时间 = 混合期间的移动距离）
	return MotionSize + BlendingMotionSize;		// 可接受半径 = 根运动大小 + 混合运动大小（停步总移动距离）
}

#pragma endregion

#pragma region Foot Position
int32 UVMM_GameplayAbility_Locomotion::GetFootPosition()
{
	// Calculate the foot index
	int32 theFootIndex = 1;

	// Check the animation instance is valid
	UVMM_AnimInstance* theAnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo());
	if (theAnimInstance == nullptr)
	{
		return theFootIndex;
	}

	// Calculate the active locomotion montage foot position curve value
	FVector2f theLastRatePositionData;

	UAnimMontage* theLastMontage = GetLocomotionMontage();
	const bool bHasPlayingLastMontage = UVMM_MontageLibrary::GetMontagePlayRatePosition(theAnimInstance, theLastMontage, theLastRatePositionData.X, theLastRatePositionData.Y, false);
	if (bHasPlayingLastMontage)
	{
		// Search the curve data
		bool bHasCurveData = false;
		const float theCurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(theLastMontage, LocomotionData->GetFootPositionCurveName(), theLastRatePositionData.Y, bHasCurveData);

		// If has the curve data, we should convert to foot position
		if (bHasCurveData)
		{
			theFootIndex = FMath::TruncToInt(theCurveValue);
		}
	}

	// Return the result
	return theFootIndex;
}
#pragma endregion

void UVMM_GameplayAbility_Locomotion::OnLocomotionStateUpdate(ACharacter* Character)
{
	ResetSameLocomotionStatus(LocomotionStatus);

	ClearRelaxed();
}

void UVMM_GameplayAbility_Locomotion::OnExternalMontageStartedvent(UAnimMontage* InMontage)
{
	// Early out if montage is invalid
	// 如果蒙太奇无效则提前返回
	if (!InMontage)
	{
		return;
	}

	// Ignore if this is our own locomotion montage
	// 如果是自身的移动蒙太奇则忽略
	if (InMontage == GetLocomotionMontage())
	{
		return;
	}

	// Clear relaxed state when external montage starts
	// 当外部蒙太奇开始时清除放松状态
	ClearRelaxed();
}

void UVMM_GameplayAbility_Locomotion::OnExternalMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted)
{
	// Early out if montage is invalid
	// 如果蒙太奇无效则提前返回
	if (!InMontage)
	{
		return;
	}
	
	// Ignore if this is our own locomotion montage
	// 如果是自身的移动蒙太奇则忽略
	if (InMontage == GetLocomotionMontage())
	{
		return;
	}

	// Handle different locomotion states when external montage blends out
	// 当外部蒙太奇混合淡出时处理不同的移动状态
	switch (LocomotionStatus)
	{
		case ELocomotionStatus::IDLEBREAKS:
			// Try to enter relaxed state after idle breaks
			// 在 idle breaks 状态后尝试进入放松状态
			TryEnterRelaxed();
			break;

			// Add other locomotion status cases here as needed
			// 根据需要在此处添加其他移动状态的处理
		default:
			break;
	}
}


UAnimNotify_StartMovingTimer::UAnimNotify_StartMovingTimer(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor::Red;
	bShouldFireInEditor = false;
#endif // WITH_EDITORONLY_DATA
}

FString UAnimNotify_StartMovingTimer::GetNotifyName_Implementation() const
{
	return FString("Start Moving Timer");
}

void UAnimNotify_StartMovingTimer::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance());
	if (!AnimInstance)
	{
		return;
	}

	// Reset Moving Start Time, If Current Gait Mode Not Equal Last Gait Mode
	// 这里的设计是满足运动状态不改变的情况下，而只改变步态时的进行数值重置
	if (GaitMode != AnimInstance->GetMovementGaitMode())
	{
		AnimInstance->SetMovingAccumulateTime(0.f);
		AnimInstance->SetMovementGaitMode(GaitMode);
	}
}