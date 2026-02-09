#include "NeonAIAbilitySystemComponent.h"
#include "AI/NeonAILog.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilityPassiveBase.h" 
#include "TimerManager.h"
#include "Tools/NeonLogSetting.h"

namespace
{
	static constexpr float AbilityPriorityWaitingRetryInterval = 0.1f;
}

bool UNeonAIAbilitySystemComponent::AddAbilityRuntimeOverrideInfo(const FGameplayAbilitySpecHandle& SpecHandle,
	const FNeonAIAbilityRuntimeOverrideInfo& OverrideInfo)
{
	if (!SpecHandle.IsValid() || GetOwnerRole() != ROLE_Authority)
	{
		return false;
	}
	if (!FindAbilitySpecFromHandle(SpecHandle))
	{
		return false;
	}
	if (AbilityRuntimeOverrideInfos.Contains(SpecHandle))
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s, AddAbilityRuntimeOverrideInfo, SpecHandle %s, OverrideInfo %s, already exists"), *GetNameSafe(GetAvatar()), *SpecHandle.ToString(), *OverrideInfo.ToString());
	}

	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, AddAbilityRuntimeOverrideInfo, SpecHandle %s, OverrideInfo %s"), *GetNameSafe(GetAvatar()), *SpecHandle.ToString(), *OverrideInfo.ToString());
	AbilityRuntimeOverrideInfos.FindOrAdd(SpecHandle) = OverrideInfo;
	return true;
}

bool UNeonAIAbilitySystemComponent::ClearAbilityRuntimeOverrideInfo(const FGameplayAbilitySpecHandle& SpecHandle)
{
	if (!SpecHandle.IsValid() || GetOwnerRole() != ROLE_Authority)
	{
		return false;
	}
	if (!FindAbilitySpecFromHandle(SpecHandle))
	{
		return false;
	}
	if (!AbilityRuntimeOverrideInfos.Contains(SpecHandle))
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s, ClearAbilityRuntimeOverrideInfo, SpecHandle %s, not exists"), *GetNameSafe(GetAvatar()), *SpecHandle.ToString());
		return false;
	}
	AbilityRuntimeOverrideInfos.Remove(SpecHandle);
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, ClearAbilityRuntimeOverrideInfo, SpecHandle %s"), *GetNameSafe(GetAvatar()), *SpecHandle.ToString());
	return true;
}

bool UNeonAIAbilitySystemComponent::HasAbilityRuntimeOverrideInfo(const FGameplayAbilitySpecHandle& SpecHandle) const
{
	return AbilityRuntimeOverrideInfos.Contains(SpecHandle);
}

FNeonAIAbilityRuntimeOverrideInfo UNeonAIAbilitySystemComponent::GetAbilityRuntimeOverrideInfo(
	const FGameplayAbilitySpecHandle& SpecHandle) const
{
	if (HasAbilityRuntimeOverrideInfo(SpecHandle))
	{
		return AbilityRuntimeOverrideInfos[SpecHandle];
	}
	return FNeonAIAbilityRuntimeOverrideInfo();
}

void UNeonAIAbilitySystemComponent::NotifyAbilityActivated(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability)
{
	Super::NotifyAbilityActivated(Handle, Ability); 
	if (!Ability->IsA<UNeonAIAbilityPassiveBase>())
	{
		OnAbilityPriorityActivated(Ability);
	}
	// 此时激活成功，不再需要等待重试的缓存事件数据
	PendingAbilityEventDataMap.Remove(Handle);
}

void UNeonAIAbilitySystemComponent::OnAbilityPriorityActivated(UGameplayAbility* Ability)
{
	const ENeonAIAbilityPriorityRule CurentRule = UNeonAIAbilitySettings::GetAbilityPriorityRuleBetweenAbilities(CurrentAbilityPriorityTag, Ability->GetAssetTags());
	if (CurentRule == ENeonAIAbilityPriorityRule::Interupt)
	{
		// 新技能拥有更高优先级，直接替换当前占位
		CurrentAbilityPriorityTag = Ability->GetAssetTags();
		if (CurrentAbilityPriorityTag == WaitingAbilityPriorityTag)
		{
			ResetCurrentWaitingAbilityPriorityTags();
		}
	}
}

void UNeonAIAbilitySystemComponent::NotifyAbilityFailed(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability, const FGameplayTagContainer& FailureReason)
{
	Super::NotifyAbilityFailed(Handle, Ability, FailureReason);

	if (Ability->GetAssetTags() == WaitingAbilityPriorityTag)
	{
		ResetCurrentWaitingAbilityPriorityTags();
	}
	const ENeonAIAbilityPriorityRule CurentRule = UNeonAIAbilitySettings::GetAbilityPriorityRuleBetweenAbilities(CurrentAbilityPriorityTag,Ability->GetAssetTags());
	if (CurentRule == ENeonAIAbilityPriorityRule::Waiting)
	{
		// 当前技能挡住了后来的技能，后者进入等待池；只保留优先级更高的最新等待者
		const ENeonAIAbilityPriorityRule NextRule = UNeonAIAbilitySettings::GetAbilityPriorityRuleBetweenAbilities(CachedAbilityPriorityTag, Ability->GetAssetTags());
		if (NextRule == ENeonAIAbilityPriorityRule::Interupt)
		{
			const FGameplayEventData* EventData = PendingAbilityEventDataMap.Find(Handle);
			CacheWaitingAbility(Handle, Ability->GetAssetTags(), EventData);
			// 等待池只有一个位置，后进入且优先级更高的技能会替代之前的等待者
			NEON_UE_LOG(this, LogNeonAICharacter, Verbose, TEXT("%s, cache waiting ability %s with tags %s"), *GetNameSafe(GetAvatar()), *Handle.ToString(), *CachedAbilityPriorityTag.ToString());
		}
	}
	PendingAbilityEventDataMap.Remove(Handle);
}

void UNeonAIAbilitySystemComponent::NotifyAbilityEnded(FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability, bool bWasCancelled)
{
	Super::NotifyAbilityEnded(Handle, Ability, bWasCancelled);
	OnAbilityPriorityEnded(Ability);
}

void UNeonAIAbilitySystemComponent::OnAbilityPriorityEnded(UGameplayAbility* Ability)
{
	//@FZJ:技能等待池是hold住task，而非结束后再激活
	if (CurrentAbilityPriorityTag == Ability->GetAssetTags())
	{
		if (CurrentAbilityPriorityTag == WaitingAbilityPriorityTag)
		{
			WaitingAbilityPriorityTag = FGameplayTagContainer::EmptyContainer;
		}
		else
		{
			WaitingAbilityPriorityTag = CachedAbilityPriorityTag;
			CachedAbilityPriorityTag = FGameplayTagContainer::EmptyContainer;
		}
		CurrentAbilityPriorityTag = FGameplayTagContainer::EmptyContainer;
			// 缓存的技能不能再激活自身
		/*if (CachedAbilityPriorityHandle == Ability->GetCurrentAbilitySpecHandle())
		{
			return;
		}*/
		
		// 当前技能结束时尝试拉起等待池中的技能，失败则按重试策略继续
		//if (!TryActivateCachedWaitingAbility())
		//{
		//	//ScheduleWaitingAbilityRetry();
		//}
	}
}

bool UNeonAIAbilitySystemComponent::TryActivateCachedWaitingAbility()
{
	if (!CachedAbilityPriorityHandle.IsValid() || GetOwnerRole() != ROLE_Authority)
	{
		return false;
	}

	if (!IsAbilitySpecHandleValid(CachedAbilityPriorityHandle))
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Verbose, TEXT("%s, cached waiting ability handle invalid, drop it"), *GetNameSafe(GetAvatar()));
		ClearWaitingAbilityCache();
		return false;
	}

	if (!CanActivateAbilityPriorityCheck(CachedAbilityPriorityTag))
	{
		// 仍然被现行优先级拦截，继续等待或放弃
		return false;
	}

	bool bHasEventData = bHasCachedAbilityPriorityEventData;
	FGameplayAbilitySpecHandle AbilitySpec = CachedAbilityPriorityHandle;
	FGameplayEventData EventData = CachedAbilityPriorityEventData;

	ClearWaitingAbilityCache();

	UGameplayAbility* InstancedAbility = nullptr;
	bool bActivated = false;
	if (bHasEventData)
	{
		bActivated = TryActivateAbilityAndReturnInstancedAbility(AbilitySpec, /*bAllowRemoteActivation*/false, InstancedAbility, EventData);
	}
	else
	{
		bActivated = TryActivateAbility(AbilitySpec);
	}

	return bActivated;
}

void UNeonAIAbilitySystemComponent::CacheWaitingAbility(const FGameplayAbilitySpecHandle& Handle, const FGameplayTagContainer& Tags, const FGameplayEventData* EventData)
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}

	CachedAbilityPriorityHandle = Handle;
	CachedAbilityPriorityTag = Tags;
	bHasCachedAbilityPriorityEventData = EventData != nullptr;
	if (EventData)
	{
		CachedAbilityPriorityEventData = *EventData;
	}
	const UNeonAIAbilitySettings* Settings = UNeonAIAbilitySettings::Get();
	CachedAbilityPriorityRetriesRemaining = Settings ? FMath::Max(Settings->AbilityPriorityWaitingRetryCount, 0) : 0;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CachedAbilityRetryTimerHandle);
	}
}

void UNeonAIAbilitySystemComponent::ClearWaitingAbilityCache()
{
	CachedAbilityPriorityHandle = FGameplayAbilitySpecHandle();
	CachedAbilityPriorityTag = FGameplayTagContainer::EmptyContainer;
	bHasCachedAbilityPriorityEventData = false;
	CachedAbilityPriorityRetriesRemaining = 0;
	if (UWorld* World = GetWorld())
	{
		// 清除计时器，避免角色回收后仍触发重试
		World->GetTimerManager().ClearTimer(CachedAbilityRetryTimerHandle);
	}
}

void UNeonAIAbilitySystemComponent::ScheduleWaitingAbilityRetry()
{
	if (!CachedAbilityPriorityHandle.IsValid() || CachedAbilityPriorityRetriesRemaining <= 0)
	{
		// 没有重试额度或缓存失效，直接丢弃
		ClearWaitingAbilityCache();
		return;
	}

	if (GetOwnerRole() != ROLE_Authority)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CachedAbilityRetryTimerHandle);
		World->GetTimerManager().SetTimer(CachedAbilityRetryTimerHandle, this, &ThisClass::OnWaitingAbilityRetry, AbilityPriorityWaitingRetryInterval, false);
	}
	else
	{
		ClearWaitingAbilityCache();
	}
}

void UNeonAIAbilitySystemComponent::OnWaitingAbilityRetry()
{
	if (CachedAbilityPriorityRetriesRemaining > 0)
	{
		--CachedAbilityPriorityRetriesRemaining;
	}
	if (!TryActivateCachedWaitingAbility())
	{
		ScheduleWaitingAbilityRetry();
	}
}

int32 UNeonAIAbilitySystemComponent::HandleGameplayEvent(FGameplayTag EventTag, const FGameplayEventData* Payload)
{
	// 参考引擎实现：沿着事件标签父链寻找注册的触发能力并依次尝试激活。
	// 差异点：在 TriggerAbilityFromGameplayEvent 调用前，将传入的 Payload 缓存到 PendingAbilityEventDataMap，
	// 供优先级等待池重试时复用（引擎默认未缓存）。
	int32 TriggeredCount = 0;
	FGameplayTag CurrentTag = EventTag;

	ABILITYLIST_SCOPE_LOCK();
	while (CurrentTag.IsValid())
	{
		if (GameplayEventTriggeredAbilities.Contains(CurrentTag))
		{
			const TArray<FGameplayAbilitySpecHandle>& TriggeredAbilityHandles = GameplayEventTriggeredAbilities[CurrentTag];

			for (const FGameplayAbilitySpecHandle& AbilityHandle : TriggeredAbilityHandles)
			{
				if (Payload)
				{
					PendingAbilityEventDataMap.Remove(AbilityHandle);
					PendingAbilityEventDataMap.Add(AbilityHandle, *Payload);
				}

				if (TriggerAbilityFromGameplayEvent(AbilityHandle, AbilityActorInfo.Get(), EventTag, Payload, *this))
				{
					TriggeredCount++;
				}
			}
		}

		CurrentTag = CurrentTag.RequestDirectParent();
	}
	
	if (FGameplayEventMulticastDelegate* Delegate = GenericGameplayEventCallbacks.Find(EventTag))
	{
		// Make a copy before broadcasting to prevent memory stomping
		FGameplayEventMulticastDelegate DelegateCopy = *Delegate;
		DelegateCopy.Broadcast(Payload);
	}

	// Make a copy in case it changes due to callbacks
	TArray<TPair<FGameplayTagContainer, FGameplayEventTagMulticastDelegate>> LocalGameplayEventTagContainerDelegates = GameplayEventTagContainerDelegates;
	for (TPair<FGameplayTagContainer, FGameplayEventTagMulticastDelegate>& SearchPair : LocalGameplayEventTagContainerDelegates)
	{
		if (SearchPair.Key.IsEmpty() || EventTag.MatchesAny(SearchPair.Key))
		{
			SearchPair.Value.Broadcast(EventTag, Payload);
		}
	}

	return TriggeredCount;
}

bool UNeonAIAbilitySystemComponent::CanActivateAbilityPriorityCheck(const FGameplayTagContainer& InAbilityDefaultTags) const
{
	if (CurrentAbilityPriorityTag.IsEmpty())
	{
		return true;
	}
	const ENeonAIAbilityPriorityRule CurentRule = UNeonAIAbilitySettings::GetAbilityPriorityRuleBetweenAbilities(CurrentAbilityPriorityTag, InAbilityDefaultTags);
	switch (CurentRule)
	{
	case ENeonAIAbilityPriorityRule::Interupt:
		return true;
	}
	return false;
}

ENeonAIAbilityPriorityRule UNeonAIAbilitySystemComponent::GetActivateAbilityPriorityRule(const FGameplayTagContainer& InAbilityDefaultTags) const
{
	return UNeonAIAbilitySettings::GetAbilityPriorityRuleBetweenAbilities(CurrentAbilityPriorityTag, InAbilityDefaultTags);

}

void UNeonAIAbilitySystemComponent::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	ResetPoolingState(PoolingRequestType);
	SetComponentTickEnabled(false);
}

void UNeonAIAbilitySystemComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	NeonPool_ResetTickFromCDO(this, false);
	SetComponentTickEnabled(true);
}

void UNeonAIAbilitySystemComponent::ResetPoolingState(const ENeonPoolingRequestType PoolingRequestType)
{
	if (PoolingRequestType != ENeonPoolingRequestType::Authority)
	{
		return;
	}
	// Cancel every running ability to drop activation groups and prediction handles before the component is reused.
	CancelAllAbilities();

	// Cached input/spec handles are only valid for the previous pawn, so clear them aggressively.
	ClearAbilityInput();
	AbilityBlockInputHeldSpecHandles.Reset();
	FMemory::Memset(ActivationGroupCounts, 0, sizeof(ActivationGroupCounts));

	// Virtual animation skill state has to be reset as well, otherwise new avatars inherit stale montages.
	if (LocallyLocomotionMontageInfo.AnimMontage)
	{
		StopSkillMontage(LocallyLocomotionMontageInfo.LocalID);
	}
	LocallyLocomotionMontageInfo = FLocomotionMontageReplicatedInfo();
	RepLocomotionMontageInfo = FLocomotionMontageReplicatedInfo();
	SkillParamsGroup = FVirtualSkillParamsGroup();

	// Minimal replication cues are not cleared by RemoveAllGameplayCues, purge them explicitly.
	MinimalReplicationGameplayCues.RemoveAllCues();
	MinimalReplicationGameplayCues.GameplayCues.Reset();

	// Runtime overrides, gameplay effects and loose tags must be reset on the server so new AI don't inherit buffs/debuffs.
	AbilityRuntimeOverrideInfos.Reset();
	RemoveActiveEffects(FGameplayEffectQuery(), -1);
	RemoveAllGameplayCues();
	ResetTagMap();

	// 清理技能优先级状态，避免复用池对象时携带旧的当前/等待技能
	CurrentAbilityPriorityTag = FGameplayTagContainer::EmptyContainer;
	CachedAbilityPriorityHandle = FGameplayAbilitySpecHandle();
	CachedAbilityPriorityTag = FGameplayTagContainer::EmptyContainer;
	bHasCachedAbilityPriorityEventData = false;
	CachedAbilityPriorityRetriesRemaining = 0;
	PendingAbilityEventDataMap.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CachedAbilityRetryTimerHandle);
	}

	// Make sure we no longer block abilities via tags or input bindings.
	BlockedAbilityTags = FGameplayTagCountContainer();

	TArray<uint8>& BlockedBindings = GetBlockedAbilityBindings_Mutable();
	for (uint8& BindingCount : BlockedBindings)
	{
		BindingCount = 0;
	}
}

#pragma region API Extend

UGameplayAbility* UNeonAIAbilitySystemComponent::GetActiveAbilityBySpecHandle(
	const FGameplayAbilitySpecHandle& SpecHandle) const
{
	if (SpecHandle.IsValid())
	{
		FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(SpecHandle);
		if (!Spec)
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s called with invalid Handle"), *GetNameSafe(GetAvatar()));
			return nullptr;
		}
		if (Spec->Ability && Spec->Ability->IsActive())
		{
			return Spec->Ability;
		}
	}
	return nullptr;
}

bool UNeonAIAbilitySystemComponent::RandomGetAbilitySpecHandleByTags(
	const FGameplayTagContainer& AbilityTags, FGameplayAbilitySpecHandle& OutHandle) const
{
	TArray<FGameplayAbilitySpec*> AbilitiesToActivate;
	GetActivatableGameplayAbilitySpecsByAllMatchingTags(AbilityTags, AbilitiesToActivate);

	const uint32 Count = AbilitiesToActivate.Num();

	if (Count == 0)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s No matching Ability for %s"), *GetNameSafe(GetAvatar()), *AbilityTags.ToStringSimple());
		return false;
	}

	const FGameplayAbilitySpec* Spec = AbilitiesToActivate[FMath::RandRange(0, Count - 1)];
	if (!Spec)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s Spec is nullptr"), *GetNameSafe(GetAvatar()));
		return false;
	}
	OutHandle = Spec->Handle;
	return true;
}

bool UNeonAIAbilitySystemComponent::GetAbilitySpecHandleByClass(TSubclassOf<UGameplayAbility> AbilityClass,
	FGameplayAbilitySpecHandle& OutHandle) const
{
	if (!IsValid(AbilityClass))
	{
		return false;
	}
	for (const FGameplayAbilitySpec& Spec : ActivatableAbilities.Items)
	{
		if (Spec.Ability && Spec.Ability->GetClass() == AbilityClass)
		{
			OutHandle = Spec.Handle;
			return true;
		}
	}
	return false;
}

FGameplayTagContainer UNeonAIAbilitySystemComponent::GetAbilityTagsBySpecHandle(
	const FGameplayAbilitySpecHandle& SpecHandle) const
{
	if (SpecHandle.IsValid())
	{
		FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(SpecHandle);
		if (!Spec || !Spec->Ability)
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s called with invalid Handle"), *GetNameSafe(GetAvatar()));
			return FGameplayTagContainer();
		}
		return Spec->Ability->GetAssetTags();
	}
	return FGameplayTagContainer();
}

bool UNeonAIAbilitySystemComponent::TryActivateAbilityAndReturnInstancedAbility(
	FGameplayAbilitySpecHandle AbilityToActivate, bool bAllowRemoteActivation, UGameplayAbility*& OutInstancedAbility, const FGameplayEventData& EventData)
{
	FGameplayTagContainer FailureTags;
	FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(AbilityToActivate);
	if (!Spec)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("TryActivateAbility called with invalid Handle"));
		return false;
	}

	// don't activate abilities that are waiting to be removed
	if (Spec->PendingRemove || Spec->RemoveAfterActivation)
	{
		return false;
	}

	UGameplayAbility* Ability = Spec->Ability;

	if (!Ability)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("TryActivateAbility called with invalid Ability"));
		return false;
	}

	const FGameplayAbilityActorInfo* ActorInfo = AbilityActorInfo.Get();

	// make sure the ActorInfo and then Actor on that FGameplayAbilityActorInfo are valid, if not bail out.
	if (ActorInfo == nullptr || !ActorInfo->OwnerActor.IsValid() || !ActorInfo->AvatarActor.IsValid())
	{
		return false;
	}

		
	const ENetRole NetMode = ActorInfo->AvatarActor->GetLocalRole();

	// This should only come from button presses/local instigation (AI, etc).
	if (NetMode == ROLE_SimulatedProxy)
	{
		return false;
	}

	bool bIsLocal = AbilityActorInfo->IsLocallyControlled();

	// Check to see if this a local only or server only ability, if so either remotely execute or fail
	if (!bIsLocal && (Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalOnly || Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalPredicted))
	{
		if (bAllowRemoteActivation)
		{
			ClientTryActivateAbility(AbilityToActivate);
			return true;
		}

		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("Can't activate LocalOnly or LocalPredicted ability %s when not local."), *Ability->GetName());
		return false;
	}

	if (NetMode != ROLE_Authority && (Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::ServerOnly || Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::ServerInitiated))
	{
		if (bAllowRemoteActivation)
		{
			if (Ability->CanActivateAbility(AbilityToActivate, ActorInfo, nullptr, nullptr, &FailureTags))
			{
				// No prediction key, server will assign a server-generated key
				CallServerTryActivateAbility(AbilityToActivate, Spec->InputPressed, FPredictionKey());
				return true;
			}
			else
			{
				NotifyAbilityFailed(AbilityToActivate, Ability, FailureTags);
				return false;
			}
		}

		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("Can't activate ServerOnly or ServerInitiated ability %s when not the server."), *Ability->GetName());
		return false;
	}

	// 缓存触发数据，便于等待池重试时复用同一份数据
	PendingAbilityEventDataMap.Remove(AbilityToActivate);
	PendingAbilityEventDataMap.Add(AbilityToActivate, EventData);

	return InternalTryActivateAbility(AbilityToActivate, FPredictionKey(), &OutInstancedAbility, nullptr, EventData.TargetData.Num() ? &EventData : nullptr);
}

bool UNeonAIAbilitySystemComponent::IsAbilitySpecHandleValid(const FGameplayAbilitySpecHandle& SpecHandle) const
{
	if (SpecHandle.IsValid())
	{
		if (FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(SpecHandle))
		{
			return true;
		}
	}
	return false;
}

#pragma endregion
