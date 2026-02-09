#include "RootMotion/AI/VMM_GameplayAbility_AI_Locomotion_Base.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
//#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "RootMotion/VMM_Library.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "RootMotion/VMM_PoseSearchLibrary.h"
#include "RootMotion/VMM_CurveLibrary.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Tools/NeonLogSetting.h"
#include "MotionWarpingComponent.h"

UVMM_GameplayAbility_AI_Locomotion_Base::UVMM_GameplayAbility_AI_Locomotion_Base(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ReplicationPolicy = EGameplayAbilityReplicationPolicy::ReplicateYes;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

bool UVMM_GameplayAbility_AI_Locomotion_Base::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：技能AvatarCharacter无效"));
		return false;
	}

	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：技能父类激活失败"));
		return false;
	}

	// --- migrate full ResponseMovementStart logic from original AILocomotion ---

	// Validate owner / movement / anim instance
	

	UNeonAICharacterMovementComponent* theMovementComp = GetAICharacterMovementCompSafe();
	if (!theMovementComp)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：技能Movement无效"));
		return false;
	}

	// Validate locomotion data through anim instance
	UVMM_AnimInstance* VmmAnimInstance = GetAnimInstanceFromActorInfo_Safe();
	if (!VmmAnimInstance)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：技能VmmAnimInstance无效"));
		return false;
	}

	const UVMM_LocomotionData* LocomotionData = VmmAnimInstance->GetLocomotionData();
	if (!LocomotionData)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：技能LocomotionData无效"));
		return false;
	}

	// Check if locomotion data allows start step and chooser is valid
	if (!LocomotionData->CanUseChooserTableLocomotionData())
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：技能没有有效的CHT"));
		return false;
	}

	for (FAnimMontageInstance* theMontageInstance : VmmAnimInstance->MontageInstances)
	{
		// Block if montage instance is invalid (prevent null reference crash)
		// 存在无效蒙太奇实例时直接禁止变更（避免空指针崩溃）
		if (theMontageInstance == nullptr)
		{
			NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：检测到无效的蒙太奇实例"));
			return false;
		}
	}

	if (CanResponseMovement() == false)
	{
		NEON_UE_LOG(AvatarCharacter, LogNeonVMM, Warning, TEXT("退出原因：技能被ActivationBlockedTags阻止"));
		return false;
	}

	//// Build chooser filter params using extracted helper
	//ChooserFilterParams = GetChooserFilterParameters(FChooserFootPositionSelection());

	//// Evaluate params via chooser
	//theLocomotionParams = UVMM_Library::EvaluateChooserLocomotionParams(LocomotionData->AnimationChooser, ChooserFilterParams);
	//
	//if (theLocomotionParams == nullptr || !theLocomotionParams->IsValid())
	//{
	//	return false;
	//}
	//只要参数有效，就说明动画找到，激活技能理应成功，如果播放动画失败，那将代表一些其他未知的错误
	return true;
}


bool UVMM_GameplayAbility_AI_Locomotion_Base::CanResponseMovement() const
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

#pragma region BaseFunc

void UVMM_GameplayAbility_AI_Locomotion_Base::EndStateAbilitySuccessfully()
{
	const FGameplayAbilitySpecHandle Handle = GetCurrentAbilitySpecHandle();
	const FGameplayAbilityActorInfo* Info = GetCurrentActorInfo();
	const FGameplayAbilityActivationInfo ActInfo = GetCurrentActivationInfo();

	ClearMontageBindEvents();

	EndAbility(Handle, Info, ActInfo, true, false);

}

void UVMM_GameplayAbility_AI_Locomotion_Base::ClearMontageBindEvents()
{
	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo_Safe();
	if (theAnimInstance)
	{
		UVMM_MontageLibrary::ClearMontageBindEvent(theAnimInstance, GetAbilityLocomotionMontage());
		theAnimInstance->OnMontageStarted.RemoveAll(this);
		theAnimInstance->OnMontageBlendingOut.RemoveAll(this);
	}
}

void UVMM_GameplayAbility_AI_Locomotion_Base::EndStateAbilityFailed()
{
	NEON_UE_LOG(GetAvatarActorFromActorInfo(), LogNeonVMM, Error, TEXT("%s 退出原因：技能释放失败，不应该触发"),*GetName());
	if(UNeonAICharacterMovementComponent* MovementComp = GetAICharacterMovementCompSafe())
	{
		MovementComp->RevertMovementInput();
	}
	EndStateAbilitySuccessfully();
}

UNeonMonster_AnimInstance* UVMM_GameplayAbility_AI_Locomotion_Base::GetAnimInstanceFromActorInfo_Safe() const
{
	if (!ensure(CurrentActorInfo))
	{
		return nullptr;
	}
	if (CurrentActorInfo->AnimInstance.IsValid())
	{
		return Cast<UNeonMonster_AnimInstance>(CurrentActorInfo->AnimInstance.Get());
	}
	if (UAbilitySystemComponent* ASC = CurrentActorInfo->AbilitySystemComponent.Get())
	{
		return ASC->AbilityActorInfo.IsValid() ? Cast<UNeonMonster_AnimInstance>(ASC->AbilityActorInfo->GetAnimInstance()): nullptr;
	}
	return nullptr;
}

UAbilitySystemComponent* UVMM_GameplayAbility_AI_Locomotion_Base::GetAbilitySystemComponentFromActorInfo_Safe() const
{
	if (!ensure(CurrentActorInfo))
	{
		return nullptr;
	}
	return CurrentActorInfo->AbilitySystemComponent.Get();
}

UMovementComponent* UVMM_GameplayAbility_AI_Locomotion_Base::GetMovementComponentFromActorInfo_Safe() const
{
	if (!ensure(CurrentActorInfo))
	{
		return nullptr;
	}
	return CurrentActorInfo->MovementComponent.Get();
}

UNeonAICharacterMovementComponent* UVMM_GameplayAbility_AI_Locomotion_Base::GetAICharacterMovementCompSafe() const
{
	return Cast<UNeonAICharacterMovementComponent>(GetMovementComponentFromActorInfo_Safe());
}

void UVMM_GameplayAbility_AI_Locomotion_Base::SetOwnerLocomotionStatus() const
{
	if (UVMM_AnimInstance* VmmInst = GetAnimInstanceFromActorInfo_Safe())
	{
		{
			VmmInst->SetLocomotionStatus(LocomotionStatus);
		}
	}
}

ELocomotionStatus UVMM_GameplayAbility_AI_Locomotion_Base::GetOwnerLocomotionStatus() const
{
	if (UVMM_AnimInstance* VmmInst = GetAnimInstanceFromActorInfo_Safe())
	{
		return VmmInst->GetLocomotionStatus();
	}
	return LocomotionStatus;
}

FRotator UVMM_GameplayAbility_AI_Locomotion_Base::GetDesiredInputRotation() const
{
	// Try to get avatar actor from actor info
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (AvatarCharacter == nullptr)
	{
		return FRotator::ZeroRotator;
	}

	// Get actor eyes view point (location + rotation)
	FVector theEyeLoc;
	FRotator theEyeRot;
	AvatarCharacter->GetActorEyesViewPoint(theEyeLoc, theEyeRot);

	// Avatar rotation
	const FRotator theAvatarRotation = AvatarCharacter->GetActorRotation();

	// Local view rotation defaults to eye rot (will be adjusted for non-pivotal mode)
	FRotator theLocalViewRotation = theEyeRot;

	// Input rotation (used for pivotal rotation mode)
	FRotator theInputRotation = FRotator::ZeroRotator;
	if (AvatarCharacter && AvatarCharacter->IsPivotalRotationMode4GameplayTag())
	{
		if (auto* theMovementComp = Cast<UNeonCharacterMovementComponentBase>(AvatarCharacter->GetMovementComponent()))
		{
			theInputRotation = theMovementComp->GetAdjustMovementRotation();
		}
	}
	else
	{
		// For non-pivotal mode, compute view relative to actor rotation
		theLocalViewRotation = UKismetMathLibrary::NormalizedDeltaRotator(theEyeRot, theAvatarRotation);
	}

	// Remove pitch/roll and normalize
	theLocalViewRotation.Pitch = 0.f;
	theLocalViewRotation.Roll = 0.f;
	theLocalViewRotation.Normalize();

	// Final desired input rotation: combine movement input rotation (if any) with local view rotation
	const FRotator theDesiredInputRotation = theInputRotation.IsZero() ? theLocalViewRotation : (FQuat(theInputRotation) * FQuat(theLocalViewRotation)).Rotator();

	return theDesiredInputRotation;
}

EAngleDirection UVMM_GameplayAbility_AI_Locomotion_Base::GetDesiredInputDirection(FRotator* OutRotation) const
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

int32 UVMM_GameplayAbility_AI_Locomotion_Base::PlaySkillMontage(const ELocomotionStatus Status, const FVirtualSkillParamsGroup& InSkillParamsGroup, UAnimMontage*& OutPlayMontage, float InPlayRate, float InStartPosition)
{
	ULyraAbilitySystemComponent* theAbilityComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Safe());
	if (theAbilityComponent == nullptr)
	{
		return INDEX_NONE;
	}

	// compose montage info (reuse project's FLocomotionMontageReplicatedInfo)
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

	// For now, no future data
	theMontageInfo.FutureDataAsset = nullptr;

	UAnimInstance* theAnimInstance = GetAnimInstanceFromActorInfo_Safe();
	if (!theAnimInstance)
	{
		return INDEX_NONE;
	}

	UAnimMontage* LocomotionMontage = theAbilityComponent->PlaySkillMontage(theMontageInfo);

	if (LocomotionMontage)
	{
		//MontageBlendOutDelegate.BindUObject(this, &UVMM_GameplayAbility_AI_Locomotion_Base::OnAnimSkillMontageBlendOutEvent, Status);
		//theAnimInstance->Montage_SetBlendingOutDelegate(MontageBlendOutDelegate, LocomotionMontage);

		MontageBlendEndedDelegate.BindUObject(this, &UVMM_GameplayAbility_AI_Locomotion_Base::OnAnimSkillMontageBlendEndedEvent);
		theAnimInstance->Montage_SetEndDelegate(MontageBlendEndedDelegate, LocomotionMontage);
		theAnimInstance->OnMontageStarted.AddUniqueDynamic(this, &ThisClass::OnMontageStartedCallback);
		theAnimInstance->OnMontageBlendingOut.AddUniqueDynamic(this, &ThisClass::OnMontageBlendingOutStarted);
		
		ActivateDataAsset = InSkillParamsGroup.DataAsset;
	}

	OutPlayMontage = LocomotionMontage;
	return LocomotionMontage ? theMontageInfo.LocalID : INDEX_NONE;
}

void UVMM_GameplayAbility_AI_Locomotion_Base::ClearMontageBindEvent(UAnimMontage* InMontage)
{
	if (UAnimInstance* AnimInst = GetAnimInstanceFromActorInfo_Safe())
	{
		UVMM_MontageLibrary::ClearMontageBindEvent(AnimInst, InMontage);
	}
}

void UVMM_GameplayAbility_AI_Locomotion_Base::OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted)
{
	// Default no-op
}

void UVMM_GameplayAbility_AI_Locomotion_Base::OnMontageBlendOutTransition(UAnimMontage* InMontage, bool bInterrupted)
{
}


void UVMM_GameplayAbility_AI_Locomotion_Base::OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus)
{
	/*if (GetOwnerLocomotionStatus() == LocomotionStatus)
	{
		OnMontageBlendOut(InMontage, bInterrupted);
	}*/
}

void UVMM_GameplayAbility_AI_Locomotion_Base::OnAnimSkillMontageBlendEndedEvent(UAnimMontage* InMontage, bool bInterrupted)
{
}

void UVMM_GameplayAbility_AI_Locomotion_Base::OnMontageStartedCallback(UAnimMontage* MontageToPlay)
{

}

void UVMM_GameplayAbility_AI_Locomotion_Base::OnMontageBlendingOutStarted(UAnimMontage* InMontage, bool bInterrupted)
{
	//不是自己的Montage不要处理
	if (GetOwnerLocomotionStatus() == LocomotionStatus && 
		InMontage == GetAbilityLocomotionMontage())
	{
		OnMontageBlendOut(InMontage, bInterrupted);
	}
}
/*
 * Extracted GetChooserFilterParameters: this is adapted from original VMM_GameplayAbility_Locomotion implementation.
 * It depends on UVMM_AnimInstance and NeonCharacterBase for many values.
 */
FChooserFilterParameters UVMM_GameplayAbility_AI_Locomotion_Base::GetChooserFilterParameters(FChooserFootPositionSelection InFootPositionSelection) const
{
	FChooserFilterParameters OutChooserFilterParameters = FChooserFilterParameters();

	// AnimInstance (UVMM_AnimInstance)
	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetAnimInstanceFromActorInfo_Safe());
	if (AnimInstance == nullptr)
	{
		return OutChooserFilterParameters;
	}

	// Avatar character
	ANeonCharacterBase* AvatarCharacter = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (!AvatarCharacter)
	{
		return OutChooserFilterParameters;
	}

	// Movement component
	UNeonAICharacterMovementComponent* MovementComp = GetAICharacterMovementCompSafe();
	if (!MovementComp)
	{
		return OutChooserFilterParameters;
	}

	// Landing type (default)
	ELandingType LandingType = ELandingType::MAX;

	// FootIndex: if assigned use it, otherwise fallback to StartFootIndex or 0
	int32 FootIndex = 0;
	if (InFootPositionSelection.bIsAssignPostion)
	{
		FootIndex = InFootPositionSelection.FootIndex;
	}
	else
	{
		// Best-effort fallback: prefer StartFootIndex if set, else 0
		FootIndex = StartFootIndex;
	}

	// Special handling per locomotion status to override foot / landing selection
	switch (LocomotionStatus)
	{
	case ELocomotionStatus::START:
		FootIndex = StartFootIndex;
		break;
	case ELocomotionStatus::JUMPMOBILELAND:
	case ELocomotionStatus::JUMPLAND:
		LandingType = MovementComp->DetermineLandingType();
		break;
	default:
		// keep computed FootIndex
		break;
	}

	// Determine Current Gait depending on status
	FGameplayTag CurrentGait = MovementComp->CharacterBase->GetCurrentGaitGameplayTag();
	switch (LocomotionStatus)
	{
	case ELocomotionStatus::IDLEBREAKS:
	case ELocomotionStatus::TURNINPLACE:
		CurrentGait = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle();
		break;

	case ELocomotionStatus::GAITTRANSITION:
		CurrentGait = MovementComp->CharacterBase->GetLastGaitGameplayTag();
		break;

	default:
		CurrentGait = MovementComp->CharacterBase->GetCurrentGaitGameplayTag();
		break;
	}

	// AngleDirection
	EAngleDirection AngleDirection = EAngleDirection::MAX;
	if (LocomotionStatus == ELocomotionStatus::TRANSITION)
	{
		FRotator TargetRotation = AvatarCharacter->IsTargetedRotationMode4GameplayTag() ? AvatarCharacter->GetControlRotation() : GetDesiredInputRotation();
		TargetRotation.Roll = 0.f;
		TargetRotation.Pitch = 0.f;
		const FRotator EyeRotation = UKismetMathLibrary::NormalizedDeltaRotator(TargetRotation, AvatarCharacter->GetActorRotation());
		AngleDirection = UVMM_Library::GetAngleDirectionType(EyeRotation.Yaw);
	}
	else if (LocomotionStatus == ELocomotionStatus::START)
	{
		AngleDirection = GetDesiredInputDirection();
		// When forward and foot index indicates a specific support foot, prefer forward-left/right variants
		if (FootIndex != 0 && MovementComp->GetAdjustMovementCardinalDirection() == ECardinalDirection::Forward && GetDesiredInputDirection() <= EAngleDirection::ForwardRF)
		{
			AngleDirection = FootIndex < 0 ? EAngleDirection::ForwardLF : EAngleDirection::ForwardRF;
		}
		// NOTE: original code had additional adjustments for non-forward or targeted rotation modes;
		// kept simplified here to avoid coupling to player-only helper paths.
	}
	else
	{
		AngleDirection = MovementComp->LastMovementDirection;
	}

	// Input Direction adjustments
	EInputDirection InputDirection = MovementComp->InputDirection;
	EInputDirection theAdjustInputDirection = EInputDirection::MAX;
	bool bIsAimToRlx = false;

	switch (LocomotionStatus)
	{
	case ELocomotionStatus::STOP:
		InputDirection = MovementComp->LastInputDirection;
		break;
	default:
		// leave InputDirection as MovementComp->InputDirection (default)
		break;
	}

	// Stop Section (Immediate/Normal): fallback behavior similar to original
	ELocomotionStopSection StopSection = ELocomotionStopSection::Normal;
	/*if (LocomotionStatus == ELocomotionStatus::START)
	{
		if (FAnimMontageInstance* ActivatedMontageInstance = UVMM_MontageLibrary::GetMontageInstance(GetAnimInstanceFromActorInfo_Safe(), GetLocomotionMontage()))
		{
			if (!FAnimWeight::IsFullWeight(ActivatedMontageInstance->GetWeight()) || ActivatedMontageInstance->GetPosition() <= 0.3f)
			{
				StopSection = ELocomotionStopSection::Immediate;
			}
		}
	}*/

	// Target gait transition (use current)
	FGameplayTag TargetGaitTransition = AvatarCharacter->GetCurrentGaitGameplayTag();

	// Has movement input
	bool theHasMovementInput = MovementComp->HasPlayerInput();

	// Is right foot
	bool IsRightFoot = FootIndex > 0;

	// Rotation mode tag
	const FGameplayTag RotationModeTag = AvatarCharacter->GetCurrentRotationModeGameplayTag();

	// Stance tag
	const FGameplayTag StanceTag = AvatarCharacter->GetCurrentStanceGameplayTag();

	// Injured/Severed limb tags - best-effort: if AvatarCharacter is an AI-derived class that exposes them, it would be set; keep empty as safe default
	FGameplayTagContainer InjuredSeveredLimbTags;

	// Custom animated direction (player-only logic preserved as best-effort)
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

	// Compute focal angle between actor and control rotation
	FRotator TargetRotation = AvatarCharacter->GetControlRotation();
	TargetRotation.Roll = 0.f;
	TargetRotation.Pitch = 0.f;
	const FRotator FocalRotation = UKismetMathLibrary::NormalizedDeltaRotator(TargetRotation, AvatarCharacter->GetActorRotation());
	float FocalAngle = FMath::Abs(FocalRotation.Yaw);

	// Populate output filter structure
	OutChooserFilterParameters.OwnerTags = AvatarCharacter->GetLocomotionTags();
	OutChooserFilterParameters.Gait.AddTag(CurrentGait);
	OutChooserFilterParameters.LocomotionStatus = LocomotionStatus;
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

	return OutChooserFilterParameters;
}

void UVMM_GameplayAbility_AI_Locomotion_Base::SetLocomotionMontage(UAnimMontage* InMontage, int32 InLocalID)
{
	if (UNeonMonster_AnimInstance* NeonInst = GetAnimInstanceFromActorInfo_Safe())
	{
		NeonInst->SetLocomotionMontage(LocomotionStatus, InMontage, InLocalID);
	}
	else
	{
		// fallback: do nothing (no local cache)
	}
}

TPair<TObjectPtr<UAnimMontage>, int32> UVMM_GameplayAbility_AI_Locomotion_Base::GetAbilityLocomotionMontagePair() const
{
	if (const UNeonMonster_AnimInstance* NeonInst = GetAnimInstanceFromActorInfo_Safe())
	{
		return NeonInst->GetLocomotionMontagePair(LocomotionStatus);
	}
	return TPair<TObjectPtr<UAnimMontage>, int32>(nullptr, INDEX_NONE);
}

UAnimMontage* UVMM_GameplayAbility_AI_Locomotion_Base::GetLastLocomotionMontage() const
{
	if (const UNeonMonster_AnimInstance* NeonInst = GetAnimInstanceFromActorInfo_Safe())
	{
		return NeonInst->GetLastLocomotionMontage();
	}
	return nullptr;
}

UAnimMontage* UVMM_GameplayAbility_AI_Locomotion_Base::GetAbilityLocomotionMontage() const
{
	TPair<TObjectPtr<UAnimMontage>, int32> Pair = GetAbilityLocomotionMontagePair();
	return Pair.Key.Get();
}

int32 UVMM_GameplayAbility_AI_Locomotion_Base::GetAbilityLocomotionMontageNetworkID() const
{
	TPair<TObjectPtr<UAnimMontage>, int32> Pair = GetAbilityLocomotionMontagePair();
	return Pair.Value;
}