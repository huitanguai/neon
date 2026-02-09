// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "UObject/Object.h"
#include "InputActionValue.h"
#include "RootMotion/VMM_Types.h"

#include "NeonGameplayAbilityTargetData_Prone.generated.h"

class UAnimMontage;
/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_Prone : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(BlueprintReadWrite)
	bool bIsDive2Prone = false;
	
	UPROPERTY(BlueprintReadWrite)
	EInputDirection DiveInputDirection;

	UPROPERTY(BlueprintReadWrite)
	EAngleDirection DiveAngleDirection;

	UPROPERTY(BlueprintReadWrite)
	bool bProne2LandOver = false;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UAnimMontage> AnimMontage;

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_Prone::StaticStruct();
	}

	FNeonGameplayAbilityTargetData_Prone& operator=(const FNeonGameplayAbilityTargetData_Prone& Rhs)
	{
		this->bIsDive2Prone = Rhs.bIsDive2Prone;
		this->DiveInputDirection = Rhs.DiveInputDirection;
		this->DiveAngleDirection = Rhs.DiveAngleDirection;
		this->bProne2LandOver = Rhs.bProne2LandOver;
		this->AnimMontage = Rhs.AnimMontage;
		return *this;
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_Prone> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_Prone>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
