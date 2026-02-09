// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFramework/Actor.h"
#include "NeonBoxContainSpawnPoint.generated.h"

UCLASS(Blueprintable,BlueprintType)
class NEONGAME_API ANeonBoxContainSpawnPoint : public AActor
{
	GENERATED_BODY()
	
public:	
	ANeonBoxContainSpawnPoint();

	void OnConstruction(const FTransform& Transform) override;


	UFUNCTION(BlueprintImplementableEvent)
	void OnConstructionAs(const FTransform& Transform);
};
