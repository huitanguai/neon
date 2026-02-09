// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "UObject/Object.h"
#include "InputActionValue.h"
#include "RootMotion/VMM_Types.h"

#include "NeonGameplayAbilityTargetData_Dive.generated.h"

class UAnimMontage;
/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_Dive : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(BlueprintReadWrite)
	bool bHasInput;

	UPROPERTY(BlueprintReadWrite)
	FGameplayTag RotationMode4GameplayTag;

	UPROPERTY(BlueprintReadWrite)
	EInputDirection InputDirection;

	UPROPERTY(BlueprintReadWrite)
	EAngleDirection AngleDirection;

	UPROPERTY(BlueprintReadWrite)
	FVector Direction;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UAnimMontage> AnimMontage;

	UPROPERTY(BlueprintReadWrite)
	float FindFloorTime;

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_Dive::StaticStruct();
	}

	FString ToString() const;

	FNeonGameplayAbilityTargetData_Dive& operator=(const FNeonGameplayAbilityTargetData_Dive& Rhs)
	{
		this->bHasInput = Rhs.bHasInput;
		this->RotationMode4GameplayTag = Rhs.RotationMode4GameplayTag;
		this->InputDirection = Rhs.InputDirection;
		this->AngleDirection = Rhs.AngleDirection;
		this->Direction = Rhs.Direction;
		this->AnimMontage = Rhs.AnimMontage;
		this->FindFloorTime = Rhs.FindFloorTime;
		return *this;
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_Dive> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_Dive>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
