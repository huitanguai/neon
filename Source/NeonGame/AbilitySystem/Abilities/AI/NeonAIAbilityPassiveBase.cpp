#include "NeonAIAbilityPassiveBase.h"

#include "AbilitySystemComponent.h"
#include "AI/Condition/ConditionEvent/NeonAIConditionEventBase.h"
#include "AI/Component/NeonAIAbilitySystemComponent.h" 
UNeonAIAbilityPassiveBase::UNeonAIAbilityPassiveBase()
{
	bPauseBrain = false;
	// 被动技能不在正常激活时检查技能优先级
	bCheckAbilityPriority = false;
	bPauseBrainWhenPassiveActive = false;
	IsTickOnBegin = true;
	TickRate = 0.1f;
	bActivePassive = false;
	ActivationPolicy = ELyraAbilityActivationPolicy::OnSpawn;
	bCheckTargetActor = false;
}

void UNeonAIAbilityPassiveBase::PostLoad()
{
	Super::PostLoad();
}

#if WITH_EDITOR
void UNeonAIAbilityPassiveBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	if (PropertyChangedEvent.Property)
	{
		if (PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UNeonAIAbilityMontageBase, GetAbilityTags()))
		{
			ActivationOwnedTags.AppendTags(GetAssetTags());
		}
	}
}

#endif

bool UNeonAIAbilityPassiveBase::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                   const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                   const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	// 跳过基类中目标与目标交互组件检测
	return ULyraGameplayAbility::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonAIAbilityPassiveBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonAIAbilityPassiveBase::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UNeonAIAbilityPassiveBase::OnTick(float DeltaTime)
{
	if (IsActivePassive())
	{
		if (!OnTick_Passive(DeltaTime))
		{
			EndAbility_Passive();
		}
	}
	else if (CanActivateAbility_Passive())
	{
		ActivateAbility_Passive();
	}
	return Super::OnTick(DeltaTime);
}

bool UNeonAIAbilityPassiveBase::CanActivateAbility_Passive()
{
	if (IsActive() && !IsActivePassive())
	{
		const FGameplayAbilityActorInfo* ActorInfo = CurrentActorInfo;
		if (!TargetCheckPass(GetCurrentAbilitySpecHandle(), ActorInfo, nullptr, nullptr))
		{
			return false;
		}
		if (UAbilitySystemComponent* ASC = ActorInfo && ActorInfo->AbilitySystemComponent.IsValid() ? ActorInfo->AbilitySystemComponent.Get() : nullptr)
		{
			if (!DoesAbilitySatisfyTagRequirements(*ASC))
			{
				return false;
			}

			if (UNeonAIAbilitySystemComponent* AIAbilitySystem = Cast<UNeonAIAbilitySystemComponent>(ASC))
			{
				if (!AIAbilitySystem->CanActivateAbilityPriorityCheck(GetAssetTags()))
				{
					return false;
				}
			}
			const float CurrentTimeStamp = GetWorld()->GetTimeSeconds();
			bool bCoolDownPass = LastPassiveAbilityActivateTimeStamp < 0.f || (CurrentTimeStamp - LastPassiveAbilityActivateTimeStamp) >= PassiveAbilityCoolDown;
			return bCoolDownPass;
		}
	}
	return false;
}

bool UNeonAIAbilityPassiveBase::ActivateAbility_Passive()
{
	if (IsActive() && !IsActivePassive())
	{
		bActivePassive = true;
		LastPassiveAbilityActivateTimeStamp = GetWorld()->GetTimeSeconds();
		if (bPauseBrainWhenPassiveActive)
		{
			PauseBrain();
		}
		if (UNeonAIAbilitySystemComponent* AIAbilitySystem = Cast<UNeonAIAbilitySystemComponent>(CurrentActorInfo->AbilitySystemComponent))
		{
			AIAbilitySystem->OnAbilityPriorityActivated(this); 
		}
		return true;
	}
	return false;
}

bool UNeonAIAbilityPassiveBase::EndAbility_Passive()
{
	if (IsActive() && IsActivePassive())
	{
		bActivePassive = false;
		
		if (bHasPausedBrain)
		{
			ResumeBrain();
		}

		if (UNeonAIAbilitySystemComponent* AIAbilitySystem = Cast<UNeonAIAbilitySystemComponent>(CurrentActorInfo->AbilitySystemComponent))
		{
			AIAbilitySystem->OnAbilityPriorityEnded(this);
		}
		return true;
	}
	return false;
}

bool UNeonAIAbilityPassiveBase::OnTick_Passive(float DeltaTime)
{
	return false;
}
