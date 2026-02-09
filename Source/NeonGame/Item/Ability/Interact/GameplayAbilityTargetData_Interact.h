// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "UObject/Object.h"
#include "InputActionValue.h"
#include "Item/NeonItemDefine.h"
#include "GameplayAbilityTargetData_Interact.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FGameplayAbilityTargetData_Interact : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	EInteractType InteractType{ EInteractType::InteractItem };

	UPROPERTY(BlueprintReadWrite)
	int32 ConfigID{ -1 };

	UPROPERTY(BlueprintReadWrite)
	int64 InteractItemUID{ 0 };

	UPROPERTY(BlueprintReadWrite)
	int32 InteractID{ -1 };

	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(EInteractType InInteractType, int32 InConfigID, int64 InUID, int32 InInteractID);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FGameplayAbilityTargetData_Interact::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FGameplayAbilityTargetData_Interact> : public TStructOpsTypeTraitsBase2<FGameplayAbilityTargetData_Interact>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
