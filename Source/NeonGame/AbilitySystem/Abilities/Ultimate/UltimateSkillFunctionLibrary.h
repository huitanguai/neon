// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UltimateSkillFunctionLibrary.generated.h"

class UNeonUltimateLaunchPolicyBase;
/**
 * 
 */
UCLASS(Blueprintable)
class NEONGAME_API UUltimateSkillFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable,Category = "Ultimate")
	static UNeonUltimateLaunchPolicyBase* GetLaunchPolicyInstanceByHandle(const FTrainLaunchPolicyInstanceHandle& InstanceHandle);
	UFUNCTION(BlueprintPure,Category = "Ultimate")
	static bool IsValidInstanceHandle(const FTrainLaunchPolicyInstanceHandle& InstanceHandle);

	
	
	UFUNCTION(BlueprintPure,Category = "Ultimate")
	static bool PreCanActiveAbilityByClass(AActor* TargetActor, TSubclassOf<UGameplayAbility> AbilityClass);
	
};
