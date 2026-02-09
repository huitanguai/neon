// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "NeonGameplayAbility_Replaceable_ChargeAttack.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Replaceable_ChargeAttack : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()

protected:
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};
