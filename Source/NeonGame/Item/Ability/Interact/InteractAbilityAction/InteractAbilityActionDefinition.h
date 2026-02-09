// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "InteractAbilityActionDefinition.generated.h"



class UObject;
class UInteractAbilityConditions;
class UInteractAbilityActions;

UCLASS(Blueprintable)
class NEONGAME_API UInteractAbilityConditionAndActions : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced)
	TObjectPtr<UInteractAbilityConditions> Conditions{ nullptr };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced)
	TObjectPtr<UInteractAbilityActions> Actions{ nullptr };
};

UCLASS(Blueprintable)
class NEONGAME_API UInteractAbilityActionDefinition : public UObject
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, meta = (DisplayName = "配置"))
	TMap<int32, TObjectPtr<UInteractAbilityActions>> Actions;
};
