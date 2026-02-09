// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/Ultimate/NeonSkillGABase_WithEquip.h"
#include "NeonGameplayAbility_GuidedStrikeEmit.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_GuidedStrikeEmit : public UNeonSkillGABase_WithEquip
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_GuidedStrikeEmit(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
