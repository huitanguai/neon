// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIOverloadCapabilityInstance.h"
#include "AbilitySystemComponent.h"
#include "BlueprintNodeHelpers.h"
#include "AI/Character/NeonAICharacter.h"
#include "Perception/AIPerceptionComponent.h"

TMap<FName, FNeonAIOverloadCapabilitySharedData> UNeonAIOverloadCapabilityInstance::OverloadCapabilitySharedDataMap;

UNeonAIOverloadCapabilityInstance::UNeonAIOverloadCapabilityInstance()
{
	bHasK2_OnProcessOverloadCapability = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnEnableOverloadCapability"), *this, *StaticClass());
	bHasK2_OnDisableOverloadCapability = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnDisableOverloadCapability"), *this, *StaticClass());
	bHasK2_OnSyncHatred = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnSyncHatred"), *this, *StaticClass());
	bHasK2_OnSyncPerception = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnSyncPerception"), *this, *StaticClass());
}

void UNeonAIOverloadCapabilityInstance::EnableOverloadCapability(AActor* InProcessAI) const
{
	if (bHasK2_OnProcessOverloadCapability)
	{
		K2_OnEnableOverloadCapability(InProcessAI);
	}
}

void UNeonAIOverloadCapabilityInstance::DisableOverloadCapability(AActor* InProcessAI) const
{
	if (bHasK2_OnDisableOverloadCapability)
	{
		K2_OnDisableOverloadCapability(InProcessAI);
	}
}

void UNeonAIOverloadCapabilityInstance::SyncHatred(AActor* InProcessAI, const FActorPerceptionUpdateInfo& UpdateInfo) const
{
	// 防止重复同步
	if (UpdateInfo.Stimulus.StimulusModifyTag == TEXT("Event.AI.Stimulus.SyncPerception"))
	{
		return;
	}
	
	if (bHasK2_OnSyncHatred)
	{
		K2_OnSyncHatred(InProcessAI, UpdateInfo);
	}
}

void UNeonAIOverloadCapabilityInstance::SyncPerception(AActor* InProcessAI, const FActorPerceptionUpdateInfo& UpdateInfo) const
{
	// 防止重复同步
	if (UpdateInfo.Stimulus.StimulusModifyTag == TEXT("Event.AI.Stimulus.SyncPerception"))
	{
		return;
	}
	
	if (bHasK2_OnSyncPerception)
	{
		K2_OnSyncPerception(InProcessAI, UpdateInfo);
	}
}

FInstancedStruct UNeonAIOverloadCapabilityInstance::GetSharedDataStructType_Implementation() const
{
	return FInstancedStruct();
}

FInstancedStruct UNeonAIOverloadCapabilityInstance::GetSharedData(AActor* InProcessAI, const FName& DataID) const
{
	if (FNeonAIOverloadCapabilitySharedData* SharedDataStruct = OverloadCapabilitySharedDataMap.Find(DataID))
	{
		if (SharedDataStruct->ContainsDataActors.Contains(InProcessAI))
		{
			return  SharedDataStruct->SharedData;
		}
	}
	
	return FInstancedStruct();
}

void UNeonAIOverloadCapabilityInstance::JoinSharedData(AActor* InProcessAI, const FName& DataID) const
{
	if (FNeonAIOverloadCapabilitySharedData* SharedDataStruct = OverloadCapabilitySharedDataMap.Find(DataID))
	{
		SharedDataStruct->ContainsDataActors.Add(InProcessAI);
	}
	else
	{
		FNeonAIOverloadCapabilitySharedData SharedData;
		SharedData.SharedData = GetSharedDataStructType();
		SharedData.ContainsDataActors.Add(InProcessAI);
		OverloadCapabilitySharedDataMap.Add(DataID, SharedData);
	}
}

void UNeonAIOverloadCapabilityInstance::ExitSharedData(AActor* InProcessAI, const FName& DataID) const
{
	if (FNeonAIOverloadCapabilitySharedData* SharedDataStruct = OverloadCapabilitySharedDataMap.Find(DataID))
	{
		for (TSet<TWeakObjectPtr<AActor>>::TIterator Itr(SharedDataStruct->ContainsDataActors); Itr; ++Itr)
		{
			if (!Itr->IsValid())
			{
				Itr.RemoveCurrent();
			}
		}
		
		SharedDataStruct->ContainsDataActors.Remove(InProcessAI);
		
		if (SharedDataStruct->ContainsDataActors.Num() == 0)
		{
			OverloadCapabilitySharedDataMap.Remove(DataID);
		}
	}
}

void UNeonAIOverloadCapabilityInstance::SetSharedData(AActor* InProcessAI,  const FName& DataID, FInstancedStruct SharedData) const
{
	if (!GetSharedDataStructType().IsValid())
	{
		return;
	}
	
	if (GetSharedDataStructType().StaticStruct() != SharedData.StaticStruct())
	{
		return;
	}
	
	if (FNeonAIOverloadCapabilitySharedData* SharedDataStruct = OverloadCapabilitySharedDataMap.Find(DataID))
	{
		if (SharedDataStruct->ContainsDataActors.Contains(InProcessAI))
		{
			SharedDataStruct->SharedData = SharedData;
		}
	}
}
