// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAbilityActions.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Item/Ability/Interact/InteractAbilityAction/InteractAbilityActionBase.h"
#include "Item/Ability/Interact/InteractAbilityCondition/InteractAbilityConditionBase.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAbilityActions)




bool UInteractAbilityActions::CanStartActions(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	for (auto& i : ConditionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		if (!i->VerifyCondition(Ability, Handle, ActorInfo, ActivationInfo, TriggerEventData))
		{
			return false;
		}
	}
	return true;
}

void UInteractAbilityActions::StartActions(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->StartAction(Ability, Handle, ActorInfo, ActivationInfo, TriggerEventData);
	}
}

void UInteractAbilityActions::EndActions(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->EndAction(Ability, Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	}
}

bool UInteractAbilityActions::CanEndActions(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		if (!i->CanEndAction(Ability, Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled))
		{
			return false;
		}
	}
	return true;
}
