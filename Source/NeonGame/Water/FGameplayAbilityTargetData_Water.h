#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "UObject/Object.h"
#include "InputActionValue.h"
#include "FGameplayAbilityTargetData_Water.generated.h"

USTRUCT(BlueprintType)
struct FGameplayAbilityTargetData_Water : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	float WaterDepth{-1};
	
	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(float InWaterDepth);
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FGameplayAbilityTargetData_Water::StaticStruct();
	}
};

template<>
struct TStructOpsTypeTraits<FGameplayAbilityTargetData_Water> : public TStructOpsTypeTraitsBase2<FGameplayAbilityTargetData_Water>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
