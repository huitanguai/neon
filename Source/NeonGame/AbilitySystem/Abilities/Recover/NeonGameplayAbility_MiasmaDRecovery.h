// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility.h"
#include "NeonGameplayAbility_MiasmaDRecovery.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_MiasmaDRecovery : public UNeonGameplayAbility
{
	GENERATED_BODY()

public:
	//御瘴值数据表
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AbilityConfig")
	TObjectPtr<UCurveTable>	MiasmaDCurveTable{ nullptr };
public:
	UFUNCTION(BlueprintCallable)
	float GetCurveData(FName RowName, int32 Lv);
	UFUNCTION(BlueprintCallable)
	float GetGEClassLevel(TSubclassOf<UGameplayEffect> GEClass);
};
