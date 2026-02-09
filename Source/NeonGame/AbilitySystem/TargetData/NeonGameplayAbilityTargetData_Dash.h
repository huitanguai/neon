// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "UObject/Object.h"
#include "InputActionValue.h"
#include "NeonGameplayAbilityTargetData_Dash.generated.h"

class UAnimMontage;
/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_Dash : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	FVector Direction;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UAnimMontage> AnimMontage;

	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(FVector Dir, UAnimMontage* Montage);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_Dash::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_Dash> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_Dash>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
