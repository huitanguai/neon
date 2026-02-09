// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAbilityConditionBase.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Abilities/GameplayAbilityTypes.h"



#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAbilityConditionBase)


bool UInteractAbilityConditionBase::VerifyCondition(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	return VerifyConditionAs(Ability);
}

bool UInteractAbilityConditionBase::VerifyConditionAs_Implementation(ULyraGameplayAbility* Ability)
{
	return true;
}
