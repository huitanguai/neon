// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "UNeonGameplayAbility_Water.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class NEONGAME_API UUNeonGameplayAbility_Water : public ULyraGameplayAbility
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable)
	float GetWaterDepth(){ return WaterDepth;}
protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
	
	UFUNCTION(BlueprintImplementableEvent, Category = "WaterGA")
	void ActivateAbilityWaterGA();
	
	UPROPERTY(BlueprintReadWrite)
	float WaterDepth;
};
