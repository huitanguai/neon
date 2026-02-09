// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "UObject/Object.h"
#include "InputActionValue.h"
#include "RootMotion/VMM_Types.h"
#include "Character/NeonCharacterDefines.h"

#include "NeonGameplayAbilityTargetData_3CSkill.generated.h"

USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_LevelTrap : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(BlueprintReadWrite)
	FLevelTrapInfo LevelTrapInfo;

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_LevelTrap::StaticStruct();
	}

	FNeonGameplayAbilityTargetData_LevelTrap& operator=(const FNeonGameplayAbilityTargetData_LevelTrap& Rhs)
	{
		LevelTrapInfo.Actor = Rhs.LevelTrapInfo.Actor;
		LevelTrapInfo.DTId = Rhs.LevelTrapInfo.DTId;
		LevelTrapInfo.Speed = Rhs.LevelTrapInfo.Speed;
		LevelTrapInfo.isBreakSprint = Rhs.LevelTrapInfo.isBreakSprint;
		LevelTrapInfo.Locomotion_Environment_Tags = Rhs.LevelTrapInfo.Locomotion_Environment_Tags;
		LevelTrapInfo.CameraPostProcess_Tags = Rhs.LevelTrapInfo.CameraPostProcess_Tags;
		return *this;
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_LevelTrap> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_LevelTrap>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};

USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_Rope : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(BlueprintReadWrite)
	FVector RopeLocation;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UAnimMontage> AnimMontage;
	
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_Rope::StaticStruct();
	}

	FNeonGameplayAbilityTargetData_Rope& operator=(const FNeonGameplayAbilityTargetData_Rope& Rhs)
	{	
		return *this;
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_Rope> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_Rope>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};


USTRUCT(BlueprintType)
struct NEONGAME_API FNeonGameplayAbilityTargetData_RopeStepEvent : public FGameplayAbilityTargetData
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY()
	int8 RopeStepEvent = 0;

	UPROPERTY()
	FHitResult HitResult;

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_Rope::StaticStruct();
	}

	FNeonGameplayAbilityTargetData_RopeStepEvent& operator=(const FNeonGameplayAbilityTargetData_RopeStepEvent& Rhs)
	{
		return *this;
	}
};

template<>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_RopeStepEvent> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_RopeStepEvent>
{
	enum
	{
		WithNetSerializer = true	// For now this is REQUIRED for FGameplayAbilityTargetDataHandle net serialization to work
	};
};
