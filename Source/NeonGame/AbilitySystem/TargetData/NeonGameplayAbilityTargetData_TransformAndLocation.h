// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilityTargetData_Preplace.h"
#include "UObject/ObjectMacros.h"
#include "NeonGameplayAbilityTargetData_TransformAndLocation.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_TransformAndLocation : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(BlueprintReadWrite)
	FTransform Transform;

	UPROPERTY(BlueprintReadWrite)
	FVector TargetLocation;

	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(const FTransform& Transform, const FVector& Location);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_TransformAndLocation::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_TransformAndLocation> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_TransformAndLocation>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
