#pragma once

#include "CoreMinimal.h"
#include "NeonAIHatredCommon.h"
#include "AI/NeonAICommon.h"
#include "NeonAIHatredScoreInstance.h"
#include "NeonAIHatredBucket.generated.h"

class UNeonAIHatredComponent;

USTRUCT()
struct FNeonAIHatredBucket
{
	GENERATED_BODY()
	
	ENeonAIHatredBucketType Type = ENeonAIHatredBucketType::Max;

	void Initialize(UNeonAIHatredComponent* InHatredComponent, ENeonAIHatredBucketType InType);
	bool IsValidBucket() const { return HatredComponentPtr.IsValid(); };

	void Tick(const float DeltaTime);

	FNeonAIHatredScoreInstance* GetOrCreateHatredScoreInstance(const FGameplayTag& HatredTag, AActor* TargetActor, bool bCanCreate = true);
	bool RemoveHatredScoreInstance(const FGameplayTag& HatredTag, AActor* TargetActor);

	// TODO 补充形成Mutable与Const版本查询函数
	FNeonAIHatredScoreInstance* GetHighestHatredScoreInstance(bool bCheckPerceived = true, bool bCheckIdentify = true) const;
	
	FNeonAIHatredScoreInstance* GetTargetHighestHatredScoreInstanceWithTag(const AActor* TargetActor, const FGameplayTagContainer& Tags, bool bCheckPerceived = true, bool bCheckIdentify = true) const;

	FNeonAIHatredScoreInstance* GetTargetHighestHatredScoreInstance(const AActor* TargetActor, bool bCheckPerceived = true, bool bCheckIdentify = true) const;

	// 获取Tick时缓存的最高分数仇恨分数实例
	FNeonAIHatredScoreInstance* GetCachedHighestHatredScoreInstance() const
	{
		return CachedHighestHatredScoreInstance;
	}

	TArray<AActor*> GetValidHatredActors(const FGameplayTag& HatredTag = FGameplayTag::EmptyTag, ENeonAIEnemyDetectionMode DetectionMode =
		                                       ENeonAIEnemyDetectionMode::Recognized) const;

	bool HasValidHatredActor(const FGameplayTag& HatredTag = FGameplayTag::EmptyTag, ENeonAIEnemyDetectionMode DetectionMode =
		                         ENeonAIEnemyDetectionMode::Recognized) const;

	bool IsActorBeingHatred(const AActor* Actor, const FGameplayTag& HatredTag = FGameplayTag::EmptyTag, ENeonAIEnemyDetectionMode DetectionMode =
		               ENeonAIEnemyDetectionMode::Recognized) const;
	
	TArray<AActor*> CollectAllActorInBucket() const;

	FString GetDebugString() const;
	
private:
	TWeakObjectPtr<UNeonAIHatredComponent> HatredComponentPtr;
	TMap<FGameplayTag, TMap<TObjectKey<AActor>, FNeonAIHatredScoreInstance>> HatredScoreMap;

	FNeonAIHatredScoreInstance* CachedHighestHatredScoreInstance = nullptr;
};
