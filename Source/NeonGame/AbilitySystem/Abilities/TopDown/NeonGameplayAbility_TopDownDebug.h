// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility.h"
#include "NeonGameplayAbility_TopDownDebug.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_TopDownDebug : public UNeonGameplayAbility
{
	GENERATED_BODY()
	UNeonGameplayAbility_TopDownDebug(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;

};
