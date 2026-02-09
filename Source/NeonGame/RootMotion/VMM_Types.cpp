// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_Types.h"

#include "AbilitySystemComponent.h"
#include "TimerManager.h"
#include "VMM_AnimInstance.h"
#include "VMM_Library.h"
#include "Animation/AnimInstance.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "Engine/AssetManager.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"
#include "Base/Character/NeonCharacterBase.h"

DEFINE_LOG_CATEGORY(LogVirtualMotionMatching);
DEFINE_LOG_CATEGORY(LogVMM_CoreLogic);
DEFINE_LOG_CATEGORY(LogVMM_START);
DEFINE_LOG_CATEGORY(LogVMM_MOVING);
DEFINE_LOG_CATEGORY(LogVMM_CIRCLE);
DEFINE_LOG_CATEGORY(LogVMM_STOP);
DEFINE_LOG_CATEGORY(LogVMM_GAITTRANSITION);
DEFINE_LOG_CATEGORY(LogVMM_PIVOT);
DEFINE_LOG_CATEGORY(LogVMM_TRANSITION);
DEFINE_LOG_CATEGORY(LogVMM_TURNINPLACE);
DEFINE_LOG_CATEGORY(LogVMM_IDLEBREAKS);
DEFINE_LOG_CATEGORY(LogVMM_JUMP);

/*-----------------------------------------------------------------------------
	FVirtualSkillParamsGroup implementation.
-----------------------------------------------------------------------------*/

const FAnimSkillParams* FVirtualSkillParamsGroup::GetSkillParams() const
{
	if (DataAsset && DataAsset->CanUseChooserTableLocomotionData())
	{
		FChooserFilterParameters ChooserFilterParameters;
		return UVMM_Library::GetChooserLocomotionParamsByIndex(DataAsset->AnimationChooser,ChooserFilterParameters, ParamsIndex);
	}
	
	return nullptr;
}

const FLocomotionParams* FLocomotionMontageReplicatedInfo::GetLocomotionParams() const
{
	if (DataAsset && DataAsset->CanUseChooserTableLocomotionData())
	{
		FChooserFilterParameters ChooserFilterParameters;
		return UVMM_Library::GetChooserLocomotionParamsByIndex(DataAsset->AnimationChooser,ChooserFilterParameters, ParamsIndex);
	}

	return nullptr;
}

FString FLocomotionMontageReplicatedInfo::ToString() const
{
	if (DataAsset->CanUseChooserTableLocomotionData())
	{
		const FLocomotionParams* Params = GetLocomotionParams();
		const UAnimSequenceBase* Asset = Params ? Params->Asset : nullptr;

		return FString::Printf(TEXT("ID: %d, ChooserTable: %s, Asset: %s, Index: %d"), LocalID, *DataAsset->AnimationChooser.GetName(), *GetNameSafe(Asset), ParamsIndex);
	}
	
	const FLocomotionParams* Params = GetLocomotionParams();
	const UAnimSequenceBase* Asset = Params ? Params->Asset : nullptr;

	return FString::Printf(TEXT("ID: %d, Data: %s, Asset: %s, Index: %d, Stop: %d"), LocalID, *GetNameSafe(DataAsset), *GetNameSafe(Asset), ParamsIndex, IsStopped);
}

void FSetCurveValueParam::Notify(UAnimInstance* AnimInstance) const
{
	if (AnimInstance)
	{
		for (const auto& Pair : CurveValues)
		{
			AnimInstance->OverrideCurveValue(Pair.Key, Pair.Value);
		}
	}
}

void FLerpAnimWeightParam::Notify(UAnimInstance* AnimInstance) const
{
	if (auto* VMMAnimInstance = Cast<UVMM_AnimInstance>(AnimInstance))
	{
		VMMAnimInstance->LerpAnimLayerWeight(AnimLayerWeight);
	}
}

void FSetCustomPoseParam::Notify(UAnimInstance* AnimInstance) const
{
	if (auto* VMMAnimInstance = Cast<UVMM_AnimInstance>(AnimInstance))
	{
		VMMAnimInstance->SetCustomBasePose(CustomBasePose);
		VMMAnimInstance->SetCustomAimOffset(CustomAimOffset);
	}
}

void FAddGameplayTagsParam::Notify(UAnimInstance* AnimInstance) const
{
	if (auto* VMMAnimInstance = Cast<UVMM_AnimInstance>(AnimInstance))
	{
		if (VMMAnimInstance->CharacterOwner)
		{
			if (UAbilitySystemComponent* ASC = VMMAnimInstance->CharacterOwner->GetAbilitySystemComponent())
			{
				ASC->AddLooseGameplayTags(Tags);
				// Check World is Valid
				if (UWorld* World = AnimInstance->GetWorld())
				{
					FGameplayTagContainer RemoveTags = Tags;
					TWeakObjectPtr<UAbilitySystemComponent> WeakThis = ASC;
					World->GetTimerManager().SetTimerForNextTick([WeakThis, RemoveTags]
						{
							if (WeakThis.IsValid())
							{
								WeakThis->RemoveLooseGameplayTags(RemoveTags);
							}
						});
					return;
				}
			}
		}
	}
}

UAnimSequence* FLocomotionParams::GetSearchAsset() const
{
	if (SearchAsset)
	{
		return SearchAsset;
	}
	else
	{
		return Cast<UAnimSequence>(Asset);
	}
}
