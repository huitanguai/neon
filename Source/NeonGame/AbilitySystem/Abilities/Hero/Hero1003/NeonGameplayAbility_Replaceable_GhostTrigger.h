// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "NeonGameplayAbility_Replaceable_GhostTrigger.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Replaceable_GhostTrigger : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void GetGhostTriggerConfig(float& AlertSuppressionDistance, float& ThreatImmunityDistance);
	
};
