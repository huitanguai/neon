// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "UObject/Interface.h"
#include "NeonAISpawnableInterface.generated.h"

class UObject;

/** Base interface for anything acting as a ability calculation source */
UINTERFACE(MinimalAPI, Blueprintable, Category = "Spawn")
class UNeonAISpawnableInterface : public UInterface
{
	GENERATED_BODY()
};

class INeonAISpawnableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	bool IsActive();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	void SetActive(bool bActive);
};
