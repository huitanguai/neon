// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "InteractConditionDefinition.generated.h"



class UObject;
class UInteractConditionBase;

UCLASS(Blueprintable, EditInlineNew)
class NEONGAME_API UInteractConditionDefinition : public UObject
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced)
	TArray<TObjectPtr<UInteractConditionBase>> ConditionList;
};


UCLASS(Blueprintable)
class NEONGAME_API UInteractConditionDefinitions : public UObject
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, Category = Display, meta = (ShowOnlyInnerProperties))
	TMap<int32, TObjectPtr<UInteractConditionDefinition>> Config;
};
