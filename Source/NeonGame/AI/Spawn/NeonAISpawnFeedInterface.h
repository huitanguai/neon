// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "UObject/Interface.h"
#include "NeonAISpawnFeedInterface.generated.h"

class UNeonAISpawnFeedComponent;

/** Base interface for anything acting as a ability calculation source */
UINTERFACE(MinimalAPI, BlueprintType, Category = "Spawn")
class UNeonAISpawnFeedInterface : public UInterface
{
	GENERATED_BODY()
};

class INeonAISpawnFeedInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintAuthorityOnly, Category = "Spawn")
	virtual UNeonAISpawnFeedComponent* GetNeonAISpawnFeedComponent() const = 0;
};
