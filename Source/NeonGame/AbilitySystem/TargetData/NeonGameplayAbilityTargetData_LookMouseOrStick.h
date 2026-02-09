// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "UObject/Object.h"
#include "InputActionValue.h"
#include "NeonGameplayAbilityTargetData_LookMouseOrStick.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_LookMouseOrStick : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	FVector InputMove;

	UPROPERTY(BlueprintReadWrite)
	EInputActionValueType InputMoveType;  

	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(FVector InInputMove, EInputActionValueType InInputMoveType);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_LookMouseOrStick::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_LookMouseOrStick> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_LookMouseOrStick>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
