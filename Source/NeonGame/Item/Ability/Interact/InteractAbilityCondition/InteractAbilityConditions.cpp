// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAbilityConditions.h"
#include "GameplayAbilitySpecHandle.h"
#include "InteractAbilityConditionBase.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAbilityConditions)


bool UInteractAbilityConditions::VerifyCondition(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	return true;
}
