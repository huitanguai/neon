// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/TargetData/LyraGameplayAbilityTargetData_SingleTargetHit.h"
#include "GameplayAbilityTargetData_Preplace.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FGameplayAbilityTargetData_Preplace : public FGameplayAbilityTargetData_SingleTargetHit
{
	GENERATED_USTRUCT_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	FRotator Rotation;

	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(const FHitResult& HitResult,const FRotator& Rotation);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FGameplayAbilityTargetData_Preplace::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FGameplayAbilityTargetData_Preplace> : public TStructOpsTypeTraitsBase2<FGameplayAbilityTargetData_Preplace>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
