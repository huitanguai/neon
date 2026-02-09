#pragma once

#include "CoreMinimal.h"
#include "NeonAIHatredCommon.h"
#include "NeonAIHatredFactor.h"
#include "Perception/AIPerceptionTypes.h"
#include "NeonAIHatredScoreInstance.generated.h"

class UNeonAIHatredComponent;

USTRUCT(BlueprintType)
struct FNeonAIHatredScoreInstance
{
	GENERATED_BODY()
	
	static FNeonAIHatredScoreContext MakeContext(const FNeonAIHatredScoreInstance* Instance, const FAISenseID& SenseID, const float DeltaTime, const float OldScore, const
	                                             FGameplayTag& StimulusTag);
	FNeonAIHatredScoreInstance();
	~FNeonAIHatredScoreInstance();

	void Initialize(UNeonAIHatredComponent* InHatredComponent, const UNeonAIHatredCalculateInfo* Info, const FGameplayTag& InHatredTag, AActor*
	                InTargetActor);
	void Deinitialize();

	void BindPerceivedDelegate();
	void UnBindPerceivedDelegate();

	// 通知AI交互组件感知与仇恨相关结束
	void NotifyInteractionCompleted();
	
	void OnPerceptionInfoUpdate(const FActorPerceptionUpdateInfo& UpdateInfo);

	void OnHatredPerceivedEvent(const FGameplayTag EventTag, const FNeonAIHatredPerceivedEventData& HatredEventData);

	float CalculateAndCacheHatredFactor(UNeonAIHatredFactorBase* HatredFactor, float DeltaTime);

	float CalculateTotalHatredScore();

	// 更新仇恨的感知状态
	void UpdatePerceivedState(const float DeltaTime);

	// 更新广播的仇恨值感知状态
	void UpdateBroadcastPerceivedState(const float DeltaTime);

	bool WasAnyStimulusSuccessfullySensed() const;
	bool WasAnySenseBlocked() const;
	bool WasAnyPerceptionInfoUpdated() const;
	bool WasAnySenseSuccessfullySensed() const;

	const FNeonAIHatredCachedStimulusInfo* GetSpecialCachedStimulusInfo(const FAISenseID& SenseID,
	                                                                    const FGameplayTag& StimulusTag) const;

	void UpdateCachedStimulusInfoWhenSenseModify(const FAISenseID& SenseID, FName ModifyTagName);

	void SetTriggerEventTimeThreshold(const float Threshold);

	bool IsValidInstance() const { return HatredInfoPtr.IsValid() && HatredComponent.IsValid(); }
	bool IsExpired() const;
	bool IsActive() const { return bActive; }
	bool ShouldTick() const;
	void Tick(const float DeltaTime);
	void SetIsHighestScoreTarget(bool IsHighestScoreTarget) { bHighestScoreTarget = IsHighestScoreTarget; }
	
	bool IsFactorInfoUpdated(UNeonAIHatredFactorBase* Factor) const;
	bool IsHighestScoreTarget() const { return bHighestScoreTarget; }
	bool IsOverPerceivedValue() const { return bOverPerceivedValue; }
	bool IsOverIdentifyValue() const { return bOverIdentifyValue; }

	bool IsValidHatredTarget(const ENeonAIEnemyDetectionMode DetectionMode, bool bCheckTargetValid = true) const;

	void CalcHatredFactorExecutionOrder();

	double GetLastSuccessfulSenseTimeStamp() const { return LastSuccessfulSenseTimeStamp; }

	FString GetDebugString() const;

	FGameplayTag HatredTag;

	// 当前的仇恨值
	UPROPERTY()
	float HatredScore = 0.f;

	// 用于广播的仇恨值，用于通知其他AI
	UPROPERTY()
	float BroadcastHatredScore = 0.f;

	UPROPERTY(Transient)
	TWeakObjectPtr<UNeonAIHatredComponent> HatredComponent = nullptr;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> TargetActor = nullptr;

	FVector TargetLocation = FAISystem::InvalidLocation;

	UPROPERTY(Transient)
	TWeakObjectPtr<const UNeonAIHatredCalculateInfo> HatredInfoPtr = nullptr;

	float CreateTimeStamp = 0.f;

	float LastPerceptionInfoUpdateTimeStamp = 0.f;
	
	FVector LastKnownLocation = FAISystem::InvalidLocation;
	
private:
	FDelegateHandle OnHatredPerceivedDelegateHandle;

	// TODO 优化下存储，不要在多个Instance中存储相同数据
	// 特定数据需要在Instance中存储，比如同一个感知通道内的不同种类信息，需要仇恨端独立管理并计算失效时间
	TMap<FAISenseID, TMap<FGameplayTag, FNeonAIHatredCachedStimulusInfo>> CachedStimulusInfo;

	struct FSenseObservedTagInfo
	{
		FGameplayTagContainer ObservedTags;
		uint8 bHasNoneTagObservedFactor : 1;
	};
	TMap<FAISenseID, FSenseObservedTagInfo> SenseToObservedTags;

	TArray<uint8> StimulusUpdateFlags;

	TMap<TObjectKey<UNeonAIHatredFactorBase>, FNeonAIHatredFactorRuntimeData> HatredFactorRuntimeDatas;

	float TotalHatredFactorWeight = 1.f;

	// Performance Tuning
	float TimeUntilNextUpdate = 0.f;
	float AccumulatedDeltaTime = 0.f;
	
	float TriggerPerceivedTimeThreshold = 0.f;
	float TriggerIdentifyTimeThreshold = 0.f;
	// 感知到的累积时间
	float AccumulatedPerceivedTime = 0.f;
	// 识别到的累积时间
	float AccumulatedIdentifyTime = 0.f;

	// 广播的感知到的累积时间
	float BroadcastAccumulatedPerceivedTime = 0.f;
	// 广播的识别到的累积时间
	float BroadcastAccumulatedIdentifyTime = 0.f;

	TArray<int32> HatredFactorExecutionOrders;

	// 上次认为感知有效的时间戳，是否开启Tick会影响此数据
	double LastSuccessfulSenseTimeStamp = -1.f;
	
	uint8 bInitialized : 1;
	uint8 bActive : 1;
	uint8 bEnableTick : 1;
	uint8 bHasPerceptionInfoUpdated : 1;
	uint8 bHighestScoreTarget : 1;
	uint8 bOverPerceivedValue : 1;
	uint8 bOverIdentifyValue : 1;
	// 广播的仇恨值是否超过感知值
	uint8 bBroadcastScoreOverPerceivedValue : 1;
	// 广播的仇恨值是否超过识别值
	uint8 bBroadcastScoreOverIdentifyValue : 1;
	uint8 bHasCachedStimulusInfo : 1;
	uint8 bAllSenseBlocked : 1;
};