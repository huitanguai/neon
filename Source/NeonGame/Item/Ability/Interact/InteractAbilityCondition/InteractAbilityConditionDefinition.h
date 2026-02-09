// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "InteractAbilityConditionDefinition.generated.h"

class UInteractAbilityConditions;

UCLASS(Blueprintable)
class NEONGAME_API UInteractAbilityConditionDefinition : public UObject
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, Category = Display)
	TMap<int32, TObjectPtr<UInteractAbilityConditions>> Config;
};
