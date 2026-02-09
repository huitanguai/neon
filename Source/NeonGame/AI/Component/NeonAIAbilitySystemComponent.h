#pragma once

#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/Cost/LyraAbilityCost.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilityTypes.h"
#include "GameFramework/Character.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilitySettings.h"
#include "TimerManager.h"
#include "NeonAIAbilitySystemComponent.generated.h"

UCLASS()
class UNeonAIAbilitySystemComponent : public ULyraAbilitySystemComponent, public INeonObjectPoolInterface
{
	GENERATED_BODY()

public:
	// 添加技能运行时覆盖信息
	UFUNCTION(BlueprintCallable)
	bool AddAbilityRuntimeOverrideInfo(const FGameplayAbilitySpecHandle& SpecHandle, const FNeonAIAbilityRuntimeOverrideInfo& OverrideInfo);

	// 清除技能运行时覆盖信息
	UFUNCTION(BlueprintCallable)
	bool ClearAbilityRuntimeOverrideInfo(const FGameplayAbilitySpecHandle& SpecHandle);

	UFUNCTION(BlueprintCallable)
	bool HasAbilityRuntimeOverrideInfo(const FGameplayAbilitySpecHandle& SpecHandle) const;

	UFUNCTION(BlueprintCallable)
	FNeonAIAbilityRuntimeOverrideInfo GetAbilityRuntimeOverrideInfo(const FGameplayAbilitySpecHandle& SpecHandle) const;

	virtual void NotifyAbilityActivated(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability) override;

	virtual void NotifyAbilityFailed(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability, const FGameplayTagContainer& FailureReason) override;

	virtual void NotifyAbilityEnded(FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability, bool bWasCancelled) override;

	void OnAbilityPriorityActivated(UGameplayAbility* Ability);

	void OnAbilityPriorityEnded(UGameplayAbility* Ability);

	virtual int32 HandleGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload) override;

	UFUNCTION(BlueprintCallable, Category = "AbilityPriority")
	bool CanActivateAbilityPriorityCheck(const FGameplayTagContainer& InAbilityDefaultTags) const;

	UFUNCTION(BlueprintCallable, Category = "AbilityPriority")
	ENeonAIAbilityPriorityRule GetActivateAbilityPriorityRule(const FGameplayTagContainer& InAbilityDefaultTags) const;

	UFUNCTION(BlueprintCallable, Category = "AbilityPriority")
	FGameplayTagContainer	GetCurrentAbilityPriorityTags() const { return CurrentAbilityPriorityTag;}

	UFUNCTION(BlueprintCallable, Category = "AbilityPriority")
	FGameplayTagContainer	GetCurrentWaitingAbilityPriorityTags() const { return WaitingAbilityPriorityTag; }

	UFUNCTION(BlueprintCallable, Category = "AbilityPriority")
	void ResetCurrentWaitingAbilityPriorityTags() { CurrentAbilityPriorityTag = FGameplayTagContainer::EmptyContainer; }

	UFUNCTION(BlueprintCallable, Category = "AbilityPriority")
	void UseWaitingAbilityPriorityTags() { CurrentAbilityPriorityTag = WaitingAbilityPriorityTag; }


private:
	bool TryActivateCachedWaitingAbility();
	void CacheWaitingAbility(const FGameplayAbilitySpecHandle& Handle, const FGameplayTagContainer& Tags, const FGameplayEventData* EventData);
	void ClearWaitingAbilityCache();
	void ScheduleWaitingAbilityRetry();
	void OnWaitingAbilityRetry();

	
protected:
	// INeonObjectPoolInterface begin
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	// INeonObjectPoolInterface end

protected:
	// 技能运行时覆盖信息
	UPROPERTY(Transient, BlueprintReadWrite)
	TMap<FGameplayAbilitySpecHandle, FNeonAIAbilityRuntimeOverrideInfo> AbilityRuntimeOverrideInfos;

	// 当前拥有有效优先级类型的技能Tag
	FGameplayTagContainer CurrentAbilityPriorityTag;
	
	// 等待池中挂起的技能（仅一席），用于在当前技能结束后立即重试
	FGameplayAbilitySpecHandle CachedAbilityPriorityHandle;
	FGameplayEventData CachedAbilityPriorityEventData;
	bool bHasCachedAbilityPriorityEventData = false;
	int32 CachedAbilityPriorityRetriesRemaining = 0;

	FGameplayTagContainer WaitingAbilityPriorityTag;


	// 技能缓冲拥有有效优先级类型的技能Tag
	FGameplayTagContainer CachedAbilityPriorityTag;

	FTimerHandle CachedAbilityRetryTimerHandle;
	TMap<FGameplayAbilitySpecHandle, FGameplayEventData> PendingAbilityEventDataMap;

#pragma region API Extend
public:
	UFUNCTION(BlueprintCallable)
	UGameplayAbility* GetActiveAbilityBySpecHandle(const FGameplayAbilitySpecHandle& SpecHandle) const;

	UFUNCTION(BlueprintCallable)
	bool RandomGetAbilitySpecHandleByTags(const FGameplayTagContainer& AbilityTags, FGameplayAbilitySpecHandle& OutHandle) const;

	UFUNCTION(BlueprintCallable)
	bool GetAbilitySpecHandleByClass(TSubclassOf<UGameplayAbility> AbilityClass, FGameplayAbilitySpecHandle& OutHandle) const;

	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer GetAbilityTagsBySpecHandle(const FGameplayAbilitySpecHandle& SpecHandle) const;

	UFUNCTION(BlueprintCallable)
	bool TryActivateAbilityAndReturnInstancedAbility(FGameplayAbilitySpecHandle AbilityToActivate, bool bAllowRemoteActivation, UGameplayAbility*& OutInstancedAbility, const FGameplayEventData& EventData);

	UFUNCTION(BlueprintCallable)
	bool IsAbilitySpecHandleValid(const FGameplayAbilitySpecHandle& SpecHandle) const;
#pragma endregion 

private:
	void ResetPoolingState(const ENeonPoolingRequestType PoolingRequestType);
};
