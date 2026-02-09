// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "UObject/Object.h"
#include "GameplayAbilityTargetData_TransformAndTime.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FGameplayAbilityTargetData_TransformAndTime : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(BlueprintReadWrite)
	FTransform Transform;

	UPROPERTY(BlueprintReadWrite)
	float Time;

	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(const FTransform& Transform,const float& Time);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FGameplayAbilityTargetData_TransformAndTime::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FGameplayAbilityTargetData_TransformAndTime> : public TStructOpsTypeTraitsBase2<FGameplayAbilityTargetData_TransformAndTime>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
