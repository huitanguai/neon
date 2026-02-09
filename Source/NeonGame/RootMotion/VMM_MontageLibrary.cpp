// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_MontageLibrary.h"

#include "VMM_Library.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RootMotion/VMM_CurveLibrary.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSequenceBase.h"

FAnimMontageInstance* UVMM_MontageLibrary::GetMontageInstance(UAnimInstance* InAnimInstance, UAnimMontage* InMontage)
{
	// Always check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return nullptr;
	}

	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return nullptr;
	}

	// Each every montage instance
	for (int i = InAnimInstance->MontageInstances.Num() - 1; i >= 0; --i)
	{
		FAnimMontageInstance* theMontageInstance = InAnimInstance->MontageInstances[i];
		
		// Check the montage instance is valid
		if (theMontageInstance == nullptr)
		{
			return nullptr;
		}

		// Check is equal desired montage
		if (theMontageInstance->Montage == InMontage)
		{
			return theMontageInstance;
		}
	}

	// Failed
	return nullptr;
}

FAnimMontageInstance* UVMM_MontageLibrary::GetMontageInstanceBySlotName(UAnimInstance* InAnimInstance, const FName SlotName)
{
	if (!InAnimInstance)
	{
		return nullptr;
	}

	for (FAnimMontageInstance* MontageInstance : InAnimInstance->MontageInstances)
	{
		if (MontageInstance && MontageInstance->Montage)
		{
			// 遍历Montage中的SlotTrack，判断是否和目标SlotName匹配
			for (const FSlotAnimationTrack& SlotTrack : MontageInstance->Montage->SlotAnimTracks)
			{
				if (SlotTrack.SlotName == SlotName)
				{
					// 找到对应Slot的MontageInstance，返回
					return MontageInstance;
				}
			}
		}
	}

	return nullptr; // 目标Slot没有MontageInstance在播放
}

FAnimMontageInstance* UVMM_MontageLibrary::GetActiveInstanceForMontage(UAnimInstance* InAnimInstance, UAnimMontage* InMontage)
{
	// Always check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return nullptr;
	}

	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return nullptr;
	}

	// Return desired result
	return InAnimInstance->GetActiveInstanceForMontage(InMontage);
}

FAnimMontageInstance* UVMM_MontageLibrary::GetMontageInstance(UAnimInstance* InAnimInstance, UAnimSequenceBase* InAsset, const bool InActiveMontage)
{
	// Check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return nullptr;
	}

	// Check the montage is valid
	if (InAsset == nullptr)
	{
		return nullptr;
	}

	if (InAsset->IsA(UAnimMontage::StaticClass()))
	{
		return InActiveMontage
		? GetActiveInstanceForMontage(InAnimInstance, Cast<UAnimMontage>(InAsset))
		: GetMontageInstance(InAnimInstance, Cast<UAnimMontage>(InAsset));
	}

	for (int32 InstanceIndex = 0; InstanceIndex < InAnimInstance->MontageInstances.Num(); InstanceIndex++)
	{
		FAnimMontageInstance* theMontageInstance = InAnimInstance->MontageInstances[InstanceIndex];
		if (theMontageInstance != nullptr && theMontageInstance->IsValid())
		{
			if (InActiveMontage && !theMontageInstance->IsActive())
			{
				continue;
			}
			for (const FSlotAnimationTrack& Track : theMontageInstance->Montage->SlotAnimTracks)
			{
				for (const FAnimSegment& AnimSegment : Track.AnimTrack.AnimSegments)
				{
					if (AnimSegment.GetAnimReference() == InAsset)
					{
						return theMontageInstance;
					}
				}
			}
		}
	}

	return nullptr;
}

FAnimMontageInstance* UVMM_MontageLibrary::GetMontageInstanceForFirstAsset(UAnimInstance* InAnimInstance,
	const UAnimSequenceBase* Animation)
{
	if (!InAnimInstance || !Animation)
	{
		return nullptr;
	}
	
	for (int i = InAnimInstance->MontageInstances.Num() - 1; i >= 0; --i)
	{
		FAnimMontageInstance* MontageInstance = InAnimInstance->MontageInstances[i];
		if (!MontageInstance || !MontageInstance->IsValid())
		{
			continue;
		}

		const UAnimSequenceBase* FirstAnimReference = MontageInstance->Montage->GetFirstAnimReference();
		if (FirstAnimReference == Animation)
		{
			return MontageInstance;
		}
	}

	return nullptr;
}

void UVMM_MontageLibrary::SetRootMotion(UAnimSequence* InAnimSequence, bool InEnableRootMotion)
{
	if (!InAnimSequence)
	{
		return;
	}

	InAnimSequence->bEnableRootMotion = InEnableRootMotion;
	InAnimSequence->bForceRootLock = !InEnableRootMotion;

#if WITH_EDITOR
	InAnimSequence->PostEditChange();
	InAnimSequence->RefreshCacheData();
	InAnimSequence->MarkPackageDirty();
#endif
}

bool UVMM_MontageLibrary::GetMontageIsPlaying(UAnimInstance* InAnimInstance, UAnimMontage* InMontage, const bool InActiveMontage)
{
	// Check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return false;
	}

	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return false;
	}

	// Return
	if (InActiveMontage)
	{
		const FAnimMontageInstance* theMontageInstance = InAnimInstance->GetActiveInstanceForMontage(InMontage);
		if (theMontageInstance != nullptr)
		{
			return theMontageInstance->IsPlaying();
		}
	}
	else
	{
		// If no Montage reference, use first active one found.
		for (int32 InstanceIndex = 0; InstanceIndex < InAnimInstance->MontageInstances.Num(); InstanceIndex++)
		{
			const FAnimMontageInstance* theMontageInstance = InAnimInstance->MontageInstances[InstanceIndex];
			if (theMontageInstance != nullptr && theMontageInstance->Montage == InMontage)
			{
				return theMontageInstance->IsPlaying();
			}
		}
	}

	return false;
}

float UVMM_MontageLibrary::GetMontagePlayPosition(UAnimInstance* InAnimInstance, UAnimMontage* InMontage, const bool InActiveMontage /*= true*/)
{
	// Check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return 0.f;
	}

	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return 0.f;
	}

	// Return
	if (InActiveMontage)
	{
		const FAnimMontageInstance* theMontageInstance = InAnimInstance->GetActiveInstanceForMontage(InMontage);
		if (theMontageInstance != nullptr)
		{
			return theMontageInstance->GetPosition();
		}
	}
	else
	{
		// If no Montage reference, use first active one found.
		for (int32 InstanceIndex = 0; InstanceIndex < InAnimInstance->MontageInstances.Num(); InstanceIndex++)
		{
			const FAnimMontageInstance* theMontageInstance = InAnimInstance->MontageInstances[InstanceIndex];
			if (theMontageInstance != nullptr && theMontageInstance->Montage == InMontage)
			{
				return theMontageInstance->GetPosition();
			}
		}
	}

	return 0.f;
}

float UVMM_MontageLibrary::GetMontagePlayPositionForAsset(UAnimInstance* InAnimInstance, UAnimSequenceBase* InAsset, const bool InActiveMontage /*= true*/)
{
	// Check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return -1.f;
	}

	// Check the montage is valid
	if (InAsset == nullptr)
	{
		return -1.f;
	}

	for (int32 InstanceIndex = 0; InstanceIndex < InAnimInstance->MontageInstances.Num(); InstanceIndex++)
	{
		const FAnimMontageInstance* theMontageInstance = InAnimInstance->MontageInstances[InstanceIndex];
		if (theMontageInstance != nullptr && theMontageInstance->IsValid())
		{
			if (InActiveMontage && !theMontageInstance->IsActive())
			{
				continue;
			}
			for (const FSlotAnimationTrack& Track : theMontageInstance->Montage->SlotAnimTracks)
			{
				for (const FAnimSegment& AnimSegment : Track.AnimTrack.AnimSegments)
				{
					if (AnimSegment.GetAnimReference() == InAsset)
					{
						return theMontageInstance->GetPosition();
					}
				}
			}
		}
	}

	return -1.f;
}

float UVMM_MontageLibrary::GetMontagePreviousPosition(UAnimInstance* InAnimInstance, UAnimMontage* InMontage, const bool InActiveMontage /*= true*/)
{
	// Check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return 0.f;
	}

	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return 0.f;
	}

	// Return
	if (InActiveMontage)
	{
		const FAnimMontageInstance* theMontageInstance = InAnimInstance->GetActiveInstanceForMontage(InMontage);
		if (theMontageInstance != nullptr)
		{
			return theMontageInstance->GetPreviousPosition();
		}
	}
	else
	{
		// If no Montage reference, use first active one found.
		for (int32 InstanceIndex = 0; InstanceIndex < InAnimInstance->MontageInstances.Num(); InstanceIndex++)
		{
			const FAnimMontageInstance* theMontageInstance = InAnimInstance->MontageInstances[InstanceIndex];
			if (theMontageInstance != nullptr && theMontageInstance->Montage == InMontage)
			{
				return theMontageInstance->GetPreviousPosition();
			}
		}
	}

	return 0.f;
}

bool UVMM_MontageLibrary::GetMontagePlayRatePosition(UAnimInstance* InAnimInstance, UAnimMontage* InMontage, float& OutPlayRate, float& OutPlayPosition, const bool InActiveMontage /*= true*/)
{
	// Check the desired montage instance is valid
	FAnimMontageInstance* theMontageInstance = InActiveMontage ? GetActiveInstanceForMontage(InAnimInstance, InMontage) : GetMontageInstance(InAnimInstance, InMontage);
	if (theMontageInstance)
	{
		OutPlayRate = theMontageInstance->GetPlayRate();
		OutPlayPosition = theMontageInstance->GetPosition();
		return true;
	}

	// Failed
	OutPlayRate = OutPlayPosition = 0.f;
	return false;
}

bool UVMM_MontageLibrary::GetMontagePlaySection(UAnimInstance* InAnimInstance, UAnimMontage* InMontage, FName& OutSectionName, const bool InActiveMontage /*= true*/)
{
	// Check the desired montage instance is valid
	FAnimMontageInstance* theMontageInstance = InActiveMontage ? GetActiveInstanceForMontage(InAnimInstance, InMontage) : GetMontageInstance(InAnimInstance, InMontage);
	if (theMontageInstance)
	{
		OutSectionName = theMontageInstance->GetCurrentSection();
		return true;
	}

	// INVALID
	return false;
}

float UVMM_MontageLibrary::GetMontageSectionLength(UAnimInstance* InAnimInstance, UAnimMontage* InMontage,
	FName& SectionName, const bool InActiveMontage)
{
	// 参数验证
	if (!IsValid(InAnimInstance) || !IsValid(InMontage))
	{
		return 0.f;
	}

	// 如果需要检查活动的Montage
	if (InActiveMontage)
	{
		// 检查当前Montage是否在播放
		if (!InAnimInstance->Montage_IsPlaying(InMontage))
		{
			return 0.f;
		}
	}

	// 如果没有提供Section名称，使用当前Section
	if (SectionName.IsNone())
	{
		// 获取当前正在播放的Section名称
		SectionName = InAnimInstance->Montage_GetCurrentSection(InMontage);
        
		// 如果仍然没有有效的Section名称
		if (SectionName.IsNone())
		{
			return 0.f;
		}
	}

	// 验证Section是否存在
	int32 SectionIndex = InMontage->GetSectionIndex(SectionName);
	if (SectionIndex == INDEX_NONE)
	{
		return 0.f;
	}
	
	return InMontage->GetSectionLength(SectionIndex);
}

bool UVMM_MontageLibrary::GetSpecificSectionProgress(UAnimInstance* InAnimInstance, UAnimMontage* InMontage,
	FName SectionName, float& OutProgress, bool bConsiderBlendTime)
{
	OutProgress = 0.0f;
        
	if (!IsValid(InAnimInstance) || !IsValid(InMontage))
	{
		return false;
	}

	// 获取当前位置
	float CurrentTime = InAnimInstance->Montage_GetPosition(InMontage);

	// 获取混合时间
	float BlendOutTime = 0.f;
	if (bConsiderBlendTime)
	{
		BlendOutTime = InMontage->GetBlendOutArgs().BlendTime;
	}
        
	// 获取指定Section的时间范围
	float StartTime = 0.f;
	float EndTime = 0.f;
	int32 SectionIndex = InMontage->GetSectionIndex(SectionName);
        
	if (SectionIndex != INDEX_NONE)
	{
		InMontage->GetSectionStartAndEndTime(SectionIndex, StartTime, EndTime);

		// 考虑混合时间影响
		if (bConsiderBlendTime && BlendOutTime > 0.f)
		{
			EndTime -= BlendOutTime;
		}
		
		float SectionLength = EndTime - StartTime;
                
		// 检查当前时间是否在这个Section范围内
		if (CurrentTime >= StartTime && CurrentTime <= EndTime && SectionLength > 0.0f)
		{
			OutProgress = (CurrentTime - StartTime) / SectionLength;
			OutProgress = FMath::Clamp(OutProgress, 0.0f, 1.0f);
			return true;
		}	
		
	}
        
	return false;
}

bool UVMM_MontageLibrary::GetMontagePlayNextSection(UAnimInstance* InAnimInstance, UAnimMontage* InMontage, FName& OutSectionName, FName& OutNextSectionName, const bool InActiveMontage /*= true*/)
{
	// Check the desired montage instance is valid
	FAnimMontageInstance* theMontageInstance = InActiveMontage ? GetActiveInstanceForMontage(InAnimInstance, InMontage) : GetMontageInstance(InAnimInstance, InMontage);
	if (theMontageInstance)
	{
		OutSectionName = theMontageInstance->GetCurrentSection();
		OutNextSectionName = theMontageInstance->GetNextSection();
		return true;
	}

	// INVALID
	return false;
}

float UVMM_MontageLibrary::GetMontageBlendWeight(UAnimInstance* InAnimInstance, UAnimMontage* InMontage, const bool InActiveMontage /*= true*/)
{
	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return 0.f;
	} 

	// Check the montage instance is valid
	FAnimMontageInstance* theMontageInstance = GetMontageInstance(InAnimInstance, InMontage);
	if (theMontageInstance == nullptr)
	{
		return 0.f;
	}

	// Check the desired weight is valid
	if (theMontageInstance->GetDesiredWeight() == 0.f)
	{
		if (theMontageInstance->IsStopped())
		{
			return theMontageInstance->GetWeight();
		}
		return 0.f;
	}

	// Return the weight
	return theMontageInstance->GetWeight() / theMontageInstance->GetDesiredWeight();
}

float UVMM_MontageLibrary::GetMontageWeight(UAnimInstance* InAnimInstance, UAnimMontage* InMontage,
	const bool InActiveMontage)
{
	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return 0.f;
	} 

	// Check the montage instance is valid
	FAnimMontageInstance* theMontageInstance = GetMontageInstance(InAnimInstance, InMontage);
	if (theMontageInstance == nullptr)
	{
		return 0.f;
	}
	
	// Return the weight
	return theMontageInstance->GetWeight();
}

bool UVMM_MontageLibrary::HasPlayingMontages(UAnimInstance* InAnimInstance, TArray<UAnimMontage*> InMontages, const bool InActiveMontage, int32& OutCount)
{
	OutCount = 0;
	if (InActiveMontage)
	{
		// If no Montage reference, use first active one found.
		for (int32 InstanceIndex = 0; InstanceIndex < InAnimInstance->MontageInstances.Num(); InstanceIndex++)
		{
			const FAnimMontageInstance* theMontageInstance = InAnimInstance->MontageInstances[InstanceIndex];
			if (theMontageInstance != nullptr && theMontageInstance->IsActive())
			{
				if (InMontages.Contains(theMontageInstance->Montage))
				{
					++OutCount;
				}
			}
		}
	}
	else
	{
		// If no Montage reference, use first active one found.
		for (int32 InstanceIndex = 0; InstanceIndex < InAnimInstance->MontageInstances.Num(); InstanceIndex++)
		{
			const FAnimMontageInstance* theMontageInstance = InAnimInstance->MontageInstances[InstanceIndex];
			if (theMontageInstance != nullptr)
			{
				if (InMontages.Contains(theMontageInstance->Montage))
				{
					++OutCount;
				}
			}
		}
	}

	// Return the result
	return OutCount > 0;
}

void UVMM_MontageLibrary::PushDisableRootMotion(UAnimInstance* InAnimInstance, UAnimMontage* InMontage)
{
	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return;
	}

	// Check the montage instance is valid
	FAnimMontageInstance* theMontageInstance = GetMontageInstance(InAnimInstance, InMontage);
	if (theMontageInstance == nullptr)
	{
		return;
	}

	// Disable
	theMontageInstance->PushDisableRootMotion();
	//InAnimInstance->ClearMontageInstanceReferences(*theMontageInstance);
}

bool UVMM_MontageLibrary::MontageStop(UAnimInstance* InAnimInstance, UAnimMontage* InMontage, float InBlendOutTime /*= -1.f*/, bool bInterrupt /*= true*/)
{
	// Always check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return false;
	}

	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return false;
	}

	// Calculate the blend out time
	InBlendOutTime = InBlendOutTime >= 0.f ? InBlendOutTime : InMontage->BlendOut.GetBlendTime();

	// Check the desired montage instance is valid
	FAnimMontageInstance* theMontageInstance = GetActiveInstanceForMontage(InAnimInstance, InMontage);
	if (theMontageInstance == nullptr)
	{
		return false;
	}

	// Success
	theMontageInstance->Stop(FAlphaBlend(InMontage->BlendOut, InBlendOutTime), bInterrupt);
	return true;
}

void UVMM_MontageLibrary::SetMontageDesiredWeight(UAnimInstance* InAnimInstance, UAnimMontage* InMontage, float Weight)
{
	// Check the desired montage instance is valid
	FAnimMontageInstance* theMontageInstance = GetActiveInstanceForMontage(InAnimInstance, InMontage);
	if (theMontageInstance == nullptr)
	{
		return;
	}

	theMontageInstance->SetDesiredWeight(Weight);
}

void UVMM_MontageLibrary::SetMontagePlayRate(UAnimInstance* AnimInstance, UAnimMontage* InMontage, float PlayRate)
{
	// Check the desired montage instance is valid
	FAnimMontageInstance* theMontageInstance = GetActiveInstanceForMontage(AnimInstance, InMontage);
	if (theMontageInstance == nullptr)
	{
		return;
	}

	theMontageInstance->SetPlayRate(PlayRate);
}

void UVMM_MontageLibrary::SetMontageBlendTime(UAnimMontage* InMontage, const bool InBlendOut, const float InBlendTime)
{
	// Check the montage is valid
	if (InMontage == nullptr)
	{
		return;
	}

	// Initialize
	InBlendOut ? InMontage->BlendOut.SetBlendTime(InBlendTime) : InMontage->BlendIn.SetBlendTime(InBlendTime);
}

void UVMM_MontageLibrary::MatchingMontageBlendRemainingTime(UAnimInstance* InAnimInstance, UAnimMontage* InLastMontage, UAnimMontage* InNextMontage)
{
	// Check the next montage is valid
	if (InNextMontage == nullptr)
	{
		return;
	}

	// Check the last montage instance is valid
	FAnimMontageInstance* theLastMontageInstance = GetMontageInstance(InAnimInstance, InLastMontage);
	if (theLastMontageInstance == nullptr)
	{
		return;
	}

	// Calculate the remaining time
	const float theLastBlendTimeRemaining = theLastMontageInstance->GetBlendTime() * (theLastMontageInstance->GetWeight() - theLastMontageInstance->GetDesiredWeight());

	// Matching blend in data
	InNextMontage->BlendIn.SetBlendTime(FMath::Max(0.2f, theLastBlendTimeRemaining));
	InNextMontage->BlendIn.SetBlendOption(InLastMontage->BlendOut.GetBlendOption());
}

UAnimMontage* UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(UObject* InWorldContextObject, const FAnimSkillParams* InSkillParams)
{
	// If the montage asset is valid, we always return the asset
	if (InSkillParams->Montage != NULL)
	{
		return InSkillParams->Montage;
	}

	// Check the param asset is valid
	UAnimSequenceBase* theAnimAsset = InSkillParams->Asset;
	if (theAnimAsset == nullptr || !theAnimAsset->GetSkeleton())
	{
		UE_LOG(LogVirtualMotionMatching, VeryVerbose, TEXT("UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage, Invalid asset."));
		return nullptr;
	}
	USkeleton* theAssetSkeleton = theAnimAsset->GetSkeleton();

	// If the asset is montage, we always return the result
	if (theAnimAsset->StaticClass() == UAnimMontage::StaticClass())
	{
		UE_LOG(LogVirtualMotionMatching, VeryVerbose, TEXT("UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage, Always montage asset."));
		return Cast<UAnimMontage>(theAnimAsset);
	}

	// Check the montage slots name is valid
	if (InSkillParams->MontageSlotsName.Num() == 0)
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage, Invalid montage slots data."));
		return nullptr;
	}

	// Check the montage slots name is valid
	if (!theAnimAsset->CanBeUsedInComposition())
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage, This animation isn't supported to play as montage."));
		return nullptr;
	}

	// Create unique montage reference
	FName theMontageName = MakeUniqueObjectName(/*InWorldContextObject*/GetTransientPackage(), UAnimMontage::StaticClass(), FName(*theAnimAsset->GetName()));
	UAnimMontage* theNewMontage = NewObject<UAnimMontage>(/*InWorldContextObject*/GetTransientPackage(), theMontageName);

	// Initialize the skeleton
	theNewMontage->SetSkeleton(theAssetSkeleton);

	const float SequenceLength = UVMM_CurveLibrary::GetSequenceLength(theAnimAsset);

	// Initialize the animation track data
	FSlotAnimationTrack& NewTrack = theNewMontage->SlotAnimTracks[0];
	NewTrack.SlotName = InSkillParams->MontageSlotsName[0];
	FAnimSegment NewSegment;
	NewSegment.SetAnimReference(theAnimAsset);
	NewSegment.AnimStartTime = InSkillParams->TimeRange.X > 0.f ? FMath::Max(0.f, InSkillParams->TimeRange.X) : 0.f;
	NewSegment.AnimEndTime = InSkillParams->TimeRange.Y > 0.f ? FMath::Min(SequenceLength, InSkillParams->TimeRange.Y) : SequenceLength;
	NewSegment.AnimPlayRate = 1.f;
	NewSegment.StartPos = 0.f;
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	theNewMontage->SetCompositeLength(NewSegment.GetLength());
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	NewTrack.AnimTrack.AnimSegments.Add(NewSegment);

	// Initialize composite section
	FCompositeSection& theCompositeSection = theNewMontage->CompositeSections.AddDefaulted_GetRef();
	theCompositeSection.SectionName = TEXT("Default");
	theCompositeSection.Link(theAnimAsset, NewSegment.StartPos);

	theCompositeSection.SetTime(0.0f);
	if (InSkillParams->bLooping)
	{
		theCompositeSection.NextSectionName = theCompositeSection.SectionName;
	}

	// add new section
	theNewMontage->BlendIn = InSkillParams->BlendIn;
	theNewMontage->BlendOut = InSkillParams->BlendOut;
	theNewMontage->BlendOutTriggerTime = InSkillParams->BlendOutTriggerTime;

	// Create all montage slot track
	for (int32 SlotIndex = 1; SlotIndex < InSkillParams->MontageSlotsName.Num(); SlotIndex++)
	{
		int32 NewSlot = theNewMontage->SlotAnimTracks.AddDefaulted(1);
		theNewMontage->SlotAnimTracks[NewSlot] = NewTrack;
	}

	// Return the result
	return theNewMontage;
}

UAnimMontage* UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(UObject* InWorldContextObject, const FLocomotionMontageReplicatedInfo& InMontageInfo)
{
	const FLocomotionParams* LocomotionParams = InMontageInfo.GetLocomotionParams();
	if (LocomotionParams == nullptr)
	{
		return nullptr;
	}

	UAnimMontage* NewMontage = InMontageInfo.AnimMontage ? InMontageInfo.AnimMontage.Get(): CreateSlotAnimationAsDynamicMontage(InWorldContextObject, LocomotionParams);
	if (!NewMontage)
	{
		return nullptr;
	}

	if (InMontageInfo.BlendTime >= 0.f)
	{
		NewMontage->BlendIn.SetBlendTime(InMontageInfo.BlendTime);
	}

	// Return the result
	return NewMontage;
}

void UVMM_MontageLibrary::DebugMontageInstances(UAnimInstance* InAnimInstance)
{
	// Always check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return;
	}

	if (InAnimInstance->MontageInstances.IsEmpty())
	{
		return;
	}

	UKismetSystemLibrary::PrintString(InAnimInstance, TEXT(""));
	FString thePrintString = FString::Printf(TEXT("UVMM_MontageLibrary::DebugMontageInstances: %d"), GFrameCounter);
	UKismetSystemLibrary::PrintString(InAnimInstance, thePrintString);

	// Each every montage instance
	for (FAnimMontageInstance* theMontageInstance : InAnimInstance->MontageInstances)
	{
		if (theMontageInstance && theMontageInstance->Montage)
		{
			FString theNewPrintString = FString::Printf(TEXT("Frame: %d, Montage:%s, Pos: %f, Rate: %f, Weight: %f")
				, GFrameCounter, *theMontageInstance->Montage->GetName(), theMontageInstance->GetPosition()
				, theMontageInstance->GetPlayRate(), theMontageInstance->GetWeight());
			UKismetSystemLibrary::PrintString(InAnimInstance, theNewPrintString);
		}
	}
	UKismetSystemLibrary::PrintString(InAnimInstance, TEXT(""));
}

bool UVMM_MontageLibrary::CompareMontageAnimAssets(UAnimMontage* MontageA, UAnimMontage* MontageB)
{
	if (!MontageA || !MontageB)
	{
		return false;
	}

	if (MontageA->SlotAnimTracks.IsEmpty() || MontageB->SlotAnimTracks.IsEmpty())
	{
		return false;
	}

	if (MontageA->SlotAnimTracks[0].AnimTrack.AnimSegments.IsEmpty() || 
		MontageB->SlotAnimTracks[0].AnimTrack.AnimSegments.IsEmpty())
	{
		return false;
	}

	return MontageA->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference() ==
		   MontageB->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference();
}

#pragma region Montage Event
void UVMM_MontageLibrary::ClearMontageBindEvent(UAnimInstance* InAnimInstance, UAnimMontage* InMontage)
{
	// Check the montage instance is valid
	FAnimMontageInstance* theMontageInstance = GetMontageInstance(InAnimInstance, InMontage);
	if (theMontageInstance == nullptr)
	{
		return;
	}
	theMontageInstance->OnMontageBlendingOutStarted.Unbind();
	theMontageInstance->OnMontageBlendingOutStarted = nullptr;
	theMontageInstance->OnMontageEnded.Unbind();
	theMontageInstance->OnMontageEnded = nullptr;
}

void UVMM_MontageLibrary::ClearMontageBindOutEvent(UAnimInstance* InAnimInstance, UAnimMontage* InMontage)
{
	// Check the montage instance is valid
	FAnimMontageInstance* theMontageInstance = GetMontageInstance(InAnimInstance, InMontage);
	if (theMontageInstance == nullptr)
	{
		return;
	}

	theMontageInstance->OnMontageBlendingOutStarted.Unbind();
	theMontageInstance->OnMontageBlendingOutStarted = nullptr;
}

void UVMM_MontageLibrary::ClearMontageBindEndedEvent(UAnimInstance* InAnimInstance, UAnimMontage* InMontage)
{
	// Check the montage instance is valid
	FAnimMontageInstance* theMontageInstance = GetMontageInstance(InAnimInstance, InMontage);
	if (theMontageInstance == nullptr)
	{
		return;
	}

	theMontageInstance->OnMontageEnded.Unbind();
	theMontageInstance->OnMontageEnded = nullptr;
}
#pragma endregion