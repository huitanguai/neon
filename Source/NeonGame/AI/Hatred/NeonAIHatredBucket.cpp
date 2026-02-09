#include "NeonAIHatredBucket.h"

#include "GameplayCueNotifyTypes.h"
#include "NeonAIHatredScoreInstance.h"
#include "AI/NeonAILog.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Tools/NeonLogSetting.h"

void FNeonAIHatredBucket::Initialize(UNeonAIHatredComponent* InHatredComponent, ENeonAIHatredBucketType InType)
{
	if (InHatredComponent)
	{
		HatredComponentPtr = InHatredComponent;
		Type = InType;
		NEON_UE_LOG(nullptr, LogNeonAIHatred, Log, TEXT("%s, HatredBucket Initialize, BucketType: %d"), *HatredComponentPtr->GetOwner()->GetName(), Type);
	}
}

void FNeonAIHatredBucket::Tick(const float DeltaTime)
{
	CachedHighestHatredScoreInstance = nullptr;
	
	for (auto& [Tag, HatredTagInstances] : HatredScoreMap)
	{
		for (auto It = HatredTagInstances.CreateIterator(); It; ++It)
		{
			if (It.Value().IsValidInstance() && !It.Value().IsExpired())
			{
				if (It.Value().ShouldTick())
				{
					It.Value().Tick(DeltaTime);
				}

				// 缓存当前最高的仇恨分数实例
				if (It.Value().IsValidHatredTarget(ENeonAIEnemyDetectionMode::Perceived, true))
				{
					if (CachedHighestHatredScoreInstance == nullptr || 
						It.Value().HatredScore > CachedHighestHatredScoreInstance->HatredScore || 
						// 优先选超过识别线的目标，再选超过感知线的目标
						(It.Value().IsOverIdentifyValue() && !CachedHighestHatredScoreInstance->IsOverIdentifyValue()))
					{
						CachedHighestHatredScoreInstance = &It.Value();
					}
				}
			}
			else
			{
				// 销毁单个HatredInstance实例，通知AI仇恨交互结束
				It.Value().NotifyInteractionCompleted();
				It.RemoveCurrent();
			}
		}
	}
}

FNeonAIHatredScoreInstance* FNeonAIHatredBucket::GetOrCreateHatredScoreInstance(const FGameplayTag& HatredTag,
	AActor* TargetActor, const bool bCanCreate)
{
	if (IsValidBucket())
	{
		if (const UNeonAIHatredCalculateInfo* HatredCalculateInfo = HatredComponentPtr->GetHatredCalculateInfo(HatredTag))
		{
			if (ensureMsgf(HatredCalculateInfo->BuckType == Type, TEXT("HatredTag: %s, HatredBucketType: %d != HatredCalculateInfo.BucketType: %d"), *HatredTag.ToString(), Type, HatredCalculateInfo->BuckType))
			{
				if (HatredCalculateInfo->IsTargetActorMatch(TargetActor))
				{
					TMap<TObjectKey<AActor>, FNeonAIHatredScoreInstance>& HatredTagInstances = HatredScoreMap.FindOrAdd(HatredTag);
					
					if (bCanCreate && !HatredTagInstances.Contains(TargetActor))
					{
						HatredTagInstances.Add(TargetActor).Initialize(HatredComponentPtr.Get(), HatredCalculateInfo, HatredTag, TargetActor);
					}
					
					return HatredTagInstances.Find(TargetActor);
				}
			}
		}
		else
		{
			NEON_UE_LOG(nullptr, LogNeonAIHatred, Error, TEXT("%s, HatredBucket GetOrCreateHatredScoreInstance, HatredTag: %s not found"), *HatredComponentPtr->GetOwner()->GetName(), *HatredTag.ToString());
		}
	}
	return nullptr;
}

bool FNeonAIHatredBucket::RemoveHatredScoreInstance(const FGameplayTag& HatredTag, AActor* TargetActor)
{
	if (IsValidBucket())
	{
		if (const UNeonAIHatredCalculateInfo* HatredCalculateInfo = HatredComponentPtr->GetHatredCalculateInfo(HatredTag))
		{
			if (ensureMsgf(HatredCalculateInfo->BuckType == Type, TEXT("HatredTag: %s, HatredBucketType: %d != HatredCalculateInfo.BucketType: %d"), *HatredTag.ToString(), Type, HatredCalculateInfo->BuckType))
			{
				TMap<TObjectKey<AActor>, FNeonAIHatredScoreInstance>& HatredTagInstances = HatredScoreMap.FindOrAdd(HatredTag);
				
				if (HatredTagInstances.Contains(TargetActor))
				{
					HatredTagInstances[TargetActor].NotifyInteractionCompleted();
					HatredTagInstances.Remove(TargetActor);
					return true;
				}
			}
		}
		else
		{
			NEON_UE_LOG(nullptr, LogNeonAIHatred, Error, TEXT("%s, HatredBucket RemoveHatredScoreInstance, HatredTag: %s not found"), *HatredComponentPtr->GetOwner()->GetName(), *HatredTag.ToString());
		}
	}
	return false;
}

FNeonAIHatredScoreInstance* FNeonAIHatredBucket::GetHighestHatredScoreInstance(
	bool bCheckPerceived, bool bCheckIdentify) const
{
	if (IsValidBucket())
	{
		float HighestHatredValue = FLT_MIN;
		FNeonAIHatredScoreInstance* HighestHatredScoreInstance = nullptr;
		for (auto& [Tag, HatredScoreInstances] : HatredScoreMap)
		{
			for (auto& [TargetActor, HatredScoreInstance] : HatredScoreInstances)
			{
				if (HatredScoreInstance.IsValidInstance() && HatredScoreInstance.IsActive() && HatredScoreInstance.HatredScore > HighestHatredValue)
				{
					if ((!bCheckPerceived || HatredScoreInstance.IsOverPerceivedValue()) && (!bCheckIdentify || HatredScoreInstance.IsOverIdentifyValue()))
					{
						HighestHatredValue = HatredScoreInstance.HatredScore;
						HighestHatredScoreInstance = const_cast<FNeonAIHatredScoreInstance*>(&HatredScoreInstance);
					}
				}
			}
		}
		
		return HighestHatredScoreInstance;
	}
	return nullptr;
}

FNeonAIHatredScoreInstance* FNeonAIHatredBucket::GetTargetHighestHatredScoreInstanceWithTag(const AActor* TargetActor,
	const FGameplayTagContainer& Tags, bool bCheckPerceived, bool bCheckIdentify) const
{
	if (IsValidBucket())
	{
		float HighestHatredValue = FLT_MIN;
		FNeonAIHatredScoreInstance* HighestHatredScoreInstance = nullptr;
		for (const auto& Tag : Tags)
		{
			if (HatredScoreMap.Contains(Tag))
			{
				if (HatredScoreMap[Tag].Contains(TargetActor))
				{
					if (auto* TestHatredScoreInstance = &HatredScoreMap[Tag][TargetActor])
					{
						if (TestHatredScoreInstance->IsValidInstance() && TestHatredScoreInstance->IsActive() && TestHatredScoreInstance->HatredScore > HighestHatredValue)
						{
							if ((!bCheckPerceived || TestHatredScoreInstance->IsOverPerceivedValue()) && (!bCheckIdentify || TestHatredScoreInstance->IsOverIdentifyValue()))
							{
								HighestHatredValue = TestHatredScoreInstance->HatredScore;
								HighestHatredScoreInstance = const_cast<FNeonAIHatredScoreInstance*>(TestHatredScoreInstance);
							}
						}
					}
				}
			}
		}
		return HighestHatredScoreInstance;
	}
	return nullptr;
}

FNeonAIHatredScoreInstance* FNeonAIHatredBucket::GetTargetHighestHatredScoreInstance(const AActor* TargetActor,
	bool bCheckPerceived, bool bCheckIdentify) const
{
	if (IsValidBucket())
	{
		float HighestHatredValue = FLT_MIN;
		FNeonAIHatredScoreInstance* HighestHatredScoreInstance = nullptr;
		for (auto& [Tag, HatredScoreInstances] : HatredScoreMap)
		{
			if (HatredScoreInstances.Contains(TargetActor))
			{
				auto& HatredScoreInstance = HatredScoreInstances[TargetActor];
				if (HatredScoreInstance.IsValidInstance() && HatredScoreInstance.IsActive() && HatredScoreInstance.HatredScore > HighestHatredValue)
				{
					if ((!bCheckPerceived || HatredScoreInstance.IsOverPerceivedValue()) && (!bCheckIdentify || HatredScoreInstance.IsOverIdentifyValue()))
					{
						HighestHatredValue = HatredScoreInstance.HatredScore;
						HighestHatredScoreInstance = const_cast<FNeonAIHatredScoreInstance*>(&HatredScoreInstance);
					}
				}
			}
		}
		return HighestHatredScoreInstance;
	}
	return nullptr;
}

TArray<AActor*> FNeonAIHatredBucket::GetValidHatredActors(const FGameplayTag& HatredTag, const ENeonAIEnemyDetectionMode DetectionMode) const
{
	TSet<AActor*> ValidHatredActors;
	if (HatredTag.IsValid())
	{
		if (HatredScoreMap.Contains(HatredTag))
		{
			const auto& HatredTagInstances = HatredScoreMap[HatredTag];
			for (const auto& InstancePair : HatredTagInstances)
			{
				const FNeonAIHatredScoreInstance& HatredInstance = InstancePair.Value;
				if (HatredInstance.IsValidHatredTarget(DetectionMode, true))
				{
					ValidHatredActors.Add(HatredInstance.TargetActor.Get());
				}
			}
		}
		return ValidHatredActors.Array();
	}
	for (const auto& [Tag, HatredTagInstances] : HatredScoreMap)
	{
		for (const auto& InstancePair : HatredTagInstances)
		{
			const FNeonAIHatredScoreInstance& HatredInstance = InstancePair.Value;
			if (HatredInstance.IsValidHatredTarget(DetectionMode, true))
			{
				ValidHatredActors.Add(HatredInstance.TargetActor.Get());
			}
		}
	}
	return ValidHatredActors.Array();
}

bool FNeonAIHatredBucket::HasValidHatredActor(const FGameplayTag& HatredTag, const ENeonAIEnemyDetectionMode DetectionMode) const
{
	if (HatredTag.IsValid())
	{
		if (HatredScoreMap.Contains(HatredTag))
		{
			const auto& HatredTagInstances = HatredScoreMap[HatredTag];
			for (const auto& InstancePair : HatredTagInstances)
			{
				const FNeonAIHatredScoreInstance& HatredInstance = InstancePair.Value;
				if (HatredInstance.IsValidHatredTarget(DetectionMode))
				{
					return true;
				}
			}
		}
		return false;
	}
	for (const auto& [Tag, HatredTagInstances] : HatredScoreMap)
	{
		for (const auto& InstancePair : HatredTagInstances)
		{
			const FNeonAIHatredScoreInstance& HatredInstance = InstancePair.Value;
			if (HatredInstance.IsValidHatredTarget(DetectionMode))
			{
				return true;
			}
		}
	}
	return false;
}

bool FNeonAIHatredBucket::IsActorBeingHatred(const AActor* Actor, const FGameplayTag& HatredTag,
	const ENeonAIEnemyDetectionMode DetectionMode) const
{
	if (IsValid(Actor))
	{
		if (HatredTag.IsValid())
		{
			if (HatredScoreMap.Contains(HatredTag))
			{
				const auto& HatredTagInstances = HatredScoreMap[HatredTag];
				if (HatredTagInstances.Contains(Actor))
				{
					return HatredTagInstances[Actor].IsValidHatredTarget(DetectionMode);
				}
			}
		}
		else
		{
			for (const auto& [Tag, HatredTagInstances] : HatredScoreMap)
			{
				if (HatredTagInstances.Contains(Actor))
				{
					if (HatredTagInstances[Actor].IsValidHatredTarget(DetectionMode))
					{
						return true;
					}
				}
			}
		}
	}
	return false;
}

TArray<AActor*> FNeonAIHatredBucket::CollectAllActorInBucket() const
{
	TSet<AActor*> ActorSet;
	for (const auto& [HatredTag, HatredTagInstanceMap] : HatredScoreMap)
	{
		for (const auto& [ActorKey, HatredInstance] : HatredTagInstanceMap)
		{
			if (AActor* Actor = ActorKey.ResolveObjectPtr())
			{
				ActorSet.Add(Actor);
			}
		}
	}
	return ActorSet.Array();
}

FString FNeonAIHatredBucket::GetDebugString() const
{
	FString DebugInfo = TEXT("");
	for (const auto& HatredTagInstances : HatredScoreMap)
	{
		if (!HatredTagInstances.Value.IsEmpty())
		{
			const FGameplayTag& HatredTag = HatredTagInstances.Key;
			DebugInfo += FString::Printf(TEXT("  HatredTag: %s\n"), *HatredTag.ToString());

			for (const auto& InstancePair : HatredTagInstances.Value)
			{
				const AActor* TargetActor = InstancePair.Key.ResolveObjectPtr();
				const FNeonAIHatredScoreInstance& HatredInstance = InstancePair.Value;

				DebugInfo += HatredInstance.GetDebugString();
			}
		}
	}
	return DebugInfo;
}
