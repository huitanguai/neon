// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAbilityActionBase.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Abilities/GameplayAbilityTypes.h"




#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAbilityActionBase)



void UInteractAbilityActionBase::StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    StartActionAs(Ability);
}

void UInteractAbilityActionBase::EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    EndActionAs(Ability, bReplicateEndAbility, bWasCancelled);
}

bool UInteractAbilityActionBase::CanEndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    return CanEndActionAs(Ability,  bReplicateEndAbility, bWasCancelled);
}

bool UInteractAbilityActionBase::CanEndActionAs_Implementation(ULyraGameplayAbility* Ability, bool bReplicateEndAbility, bool bWasCancelled)
{
    return true;
}
