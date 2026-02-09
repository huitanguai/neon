// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "NeonGameplayAbilityTargetData_Transform.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_Transform : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(BlueprintReadWrite)
	FTransform Transform;

	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(const FTransform& Transform);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_Transform::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_Transform> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_Transform>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
