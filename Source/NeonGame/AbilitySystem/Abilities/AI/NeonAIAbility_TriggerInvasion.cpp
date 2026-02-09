#include "NeonAIAbility_TriggerInvasion.h"

#include "AbilitySystemComponent.h"
#include "NeonAIAbilitySettings.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "AI/NeonAILog.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Delivery/NeonAIDeliverySubsystem.h"
#include "AI/Invasion/NeonAIInvasionSubsystem.h"
#include "AI/StateManage/NeonAIStateManageComponent.h"

UNeonAIAbility_TriggerInvasion::UNeonAIAbility_TriggerInvasion()
	: Super()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;
	ObservedEventTypes = static_cast<int32>(ENeonAIAbilityEventType::Injured);
	TriggerInvasionSuccessTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Event.AI.Invasion.Success"), false));
	bChooseMontagePreActivation = false;
	FAbilityTriggerData& TriggerData = AbilityTriggers.AddDefaulted_GetRef();
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::Type::GameplayEvent;
	TriggerData.TriggerTag = FGameplayTag::RequestGameplayTag(TEXT("Event.AI.Invasion.Trigger"), false);
	bPauseBrain = true;
}

#if WITH_EDITOR
void UNeonAIAbility_TriggerInvasion::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	if (PropertyChangedEvent.Property)
	{
		if (PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UNeonAIAbility_TriggerInvasion, TriggerInvasionSuccessTags))
		{
			ObservedEventTags.AppendTags(TriggerInvasionSuccessTags);
		}

		if (PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UNeonAIAbility_TriggerInvasion, TriggerInvasionCueTag))
		{
			ObservedEventTags.AddTag(TriggerInvasionCueTag);
		}
	}
}
#endif

bool UNeonAIAbility_TriggerInvasion::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	if (ActorInfo && ActorInfo->AvatarActor.IsValid())
	{
		if (const UWorld* World = ActorInfo->AvatarActor->GetWorld())
		{
			if (const UNeonAIInvasionSubsystem* InvasionSubsystem = World->GetSubsystem<UNeonAIInvasionSubsystem>())
			{
				RemainTryTimes = InvasionSubsystem->GetChosenActorMaxTryTriggerInvasionEventTimes();
				return RemainTryTimes > 0;
			}
		}
	}
	return false;
}

void UNeonAIAbility_TriggerInvasion::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	bTryInvasionSuccess = false;
	if (ANeonAICharacter* NeonAI = GetNeonAICharacter())
	{
		if (UNeonAIStateManageComponent* StateManageComponent = NeonAI->GetAIStateManageComponent())
		{
			FStateTreeEvent InvasionEvent(UNeonAIBehaviorSettings::Get()->InvasionEventBeginTag);
			StateManageComponent->SendBehaviorStateTreeEvent(InvasionEvent);
		}
	}
	UNeonAIAbilityBase::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!TryTriggerInvasionEvent(true, ActorInfo))
	{
		K2_EndAbility();
	}
}

void UNeonAIAbility_TriggerInvasion::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (!IsEndAbilityValid(Handle, ActorInfo))
	{
		return;
	}

	// 提前缓存Event数据，避免父类调用中清空
	FGameplayEventData CachedEventData = GetEventData() ? *GetEventData() : FGameplayEventData();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	
	if (UNeonAIInvasionSubsystem* InvasionSubsystem = GetWorld()->GetSubsystem<UNeonAIInvasionSubsystem>())
	{
		if (bTryInvasionSuccess)
		{
			if (CachedEventData.EventTag.IsValid())
			{
				FNeonAIInvasionEventData InvasionEventData;
				InvasionEventData.EventTag = TriggerInvasionEventTag;
				InvasionEventData.Instigator = CachedEventData.Instigator;
				InvasionEventData.Trigger = GetActorInfo().AvatarActor;
				InvasionEventData.Magnitude = CachedEventData.EventMagnitude;
				if (InvasionEventData.Trigger.IsValid())
				{
					InvasionEventData.TriggerTransform = InvasionEventData.Trigger->GetActorTransform();
				}
				if (InvasionEventData.Instigator.IsValid())
				{
					InvasionEventData.InstigatorTransform = InvasionEventData.Instigator->GetActorTransform();
				}
				InvasionSubsystem->OnChosenActorTriggerInvasionEventEnd(true, TEXT("Ability End"), &InvasionEventData);
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("Invasion TriggerEventData is nullptr"));
			}
		}
		else
		{
			InvasionSubsystem->OnChosenActorTriggerInvasionEventEnd(false, TEXT("Ability End"), nullptr);
		}
	}

	if (ANeonAICharacter* NeonAI = GetNeonAICharacter())
	{
		if (UNeonAIStateManageComponent* StateManageComponent = NeonAI->GetAIStateManageComponent())
		{
			FStateTreeEvent InvasionEvent(UNeonAIBehaviorSettings::Get()->InvasionEventEndTag);
			StateManageComponent->SendBehaviorStateTreeEvent(InvasionEvent);
		}
		if (bTryInvasionSuccess && bKillSelfWhenTriggerSuccess)
		{
			if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo())
			{
				if (KillSelfCueTag.IsValid())
				{
					AbilitySystemComponent->ExecuteGameplayCue(KillSelfCueTag);
					NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT(" execute kill self gameplay cue %s"), *KillSelfCueTag.ToString());
				}

				FGameplayTag KillSelfAbilityTriggerTag = UNeonAIAbilitySettings::Get()->KillSelfAbilityTriggerTag;
				FGameplayEventData KillSelfEventData;
				KillSelfEventData.Instigator = NeonAI;
				KillSelfEventData.EventTag = KillSelfAbilityTriggerTag;
				KillSelfEventData.TargetTags.AddTag(KillSelfDamageTypeTag);
				AbilitySystemComponent->HandleGameplayEvent(KillSelfAbilityTriggerTag, &KillSelfEventData);
				NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("Trigger Invasion Success, Kill Self, %s"), *KillSelfAbilityTriggerTag.ToString());
			}
		}
	}

	if (TriggerInvasionCueTag.IsValid())
	{
		if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo_Ensured())
		{
			FGameplayCueParameters CueParameters;

			ASC->RemoveGameplayCue(TriggerInvasionCueTag);
			NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT(" end ability, remove gameplay cue %s"), *TriggerInvasionCueTag.ToString());
		}
	}
	
	bTryInvasionSuccess = false;
}

void UNeonAIAbility_TriggerInvasion::OnAnimMontageTaskReceivedEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	Super::OnAnimMontageTaskReceivedEvent(EventTag, EventData);

	if (TriggerInvasionCueTag.IsValid() && EventTag == TriggerInvasionCueTag)
	{
		if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo_Ensured())
		{
			FGameplayCueParameters CueParameters;

			ASC->AddGameplayCue(TriggerInvasionCueTag, CueParameters);
			NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT(" receive event %s, add gameplay cue %s"), *EventTag.ToString(), *TriggerInvasionCueTag.ToString());
		}
	}
	
	if (TriggerInvasionSuccessTags.HasTagExact(EventTag))
	{
		bTryInvasionSuccess = true;
		if (bEndAbilityImmediatelyWhenTriggerSuccess)
		{
			K2_EndAbility();
		}
	}
}

bool UNeonAIAbility_TriggerInvasion::TryTriggerInvasionEvent(bool bFirstTrigger, const FGameplayAbilityActorInfo* ActorInfo)
{
	if (RemainTryTimes > 0)
	{
		RemainTryTimes--;
		if (!bChooseMontagePreActivation && bFirstTrigger)
		{
			int32 MontageSearchStartIndex = bRandomChooseMontage ? FMath::RandRange(0, GetMontageConfigsNum() - 1) : 0;
			FNeonAIAbilityMontageChooseInputParams InputParams(ActorInfo, GetEventData(), MontageSearchStartIndex);
			FNeonAIAbilityMontageChooseOutputParams OutputParams;
			if (ChooseMontageToPlay(InputParams, OutputParams) == false)
			{
				return false;
			}
		}
		check(LastChosenMontage.IsValid());
		if (const UAnimMontage* AnimMontage = LastChosenMontage.Get())
		{
			if (bFirstTrigger && GetActorInfo().AvatarActor.Get() && GetActorInfo().AvatarActor->GetLocalRole() == ROLE_Authority)
			{
				K2_CommitAbilityCost(false);
			}
			if (!PlayAbilityMontage(AnimMontage))
			{
				NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("%hs, %s, %s, failed %s"), __FUNCTION__, *GetNameSafe(GetNeonAICharacter()), *GetNameSafe(this), *GetNameSafe(AnimMontage));
				K2_EndAbility();
				return false;
			}
			return true;
		}
	}
	return false;
}


void UNeonAIAbility_TriggerInvasion::OnAnimMontageFinishedAbnormally()
{
	if (bHasBlueprintOnAnimMontageFinishedAbnormally)
	{
		K2_OnAnimMontageFinishedAbnormally();
	}

	if (RemainTryTimes > 0)
	{
		const FGameplayAbilityActorInfo ActorInfo = GetActorInfo();
		if (!TryTriggerInvasionEvent(false, &ActorInfo))
		{
			K2_EndAbility();
		}
	}
	else
	{
		K2_EndAbility();
	}
}

void UNeonAIAbility_TriggerInvasion::OnReceivedInjuredEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (bHasBlueprintOnReceivedInjuredEvent)
	{
		K2_OnReceivedInjuredEvent(EventTag, EventData);
	}
	
	FNeonAIConditionQueryDefinition ConditionQuery;
	if (LastChosenMontageSource == ENeonAIAbilityAnimMontageChooseSource::AbilityConfig &&
		LastChosenMontageIndex >= 0 && LastChosenMontageIndex < AbilityMontages.Num())
	{
		ConditionQuery = AbilityMontages[LastChosenMontageIndex].Condition;
	}
	else if (LastChosenMontageSource == ENeonAIAbilityAnimMontageChooseSource::RuntimeOverride && RuntimeOverrideInfo.IsSet() &&
		LastChosenMontageIndex >= 0 && LastChosenMontageIndex < RuntimeOverrideInfo->MontageConfigs.Num())
	{
		ConditionQuery = RuntimeOverrideInfo->MontageConfigs[LastChosenMontageIndex].Condition;
	}
	
	if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{
		if (!UNeonAIBlueprintLibrary::CheckNeonAICondition(AICharacter, GetTargetActor(), ConditionQuery, true))
		{
			NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("%s, %s, condition failed"), *GetNameSafe(AICharacter), *GetNameSafe(this));
			if (MontageTask)
			{
				MontageTask->UnbindAllDelegate();
				MontageTask->TaskOwnerEnded();
				MontageTask = nullptr;

				const FGameplayAbilityActorInfo ActorInfo = GetActorInfo();
				if (!TryTriggerInvasionEvent(false, &ActorInfo))
				{
					K2_EndAbility();
				}
			}
			else
			{
				K2_EndAbility();
			}
		}
	}
}
