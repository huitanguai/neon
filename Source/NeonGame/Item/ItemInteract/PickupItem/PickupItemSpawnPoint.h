// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFramework/Actor.h"
#include "PickupItemSpawnPoint.generated.h"

UCLASS(Blueprintable,BlueprintType)
class NEONGAME_API APickupItemSpawnPoint : public AActor
{
	GENERATED_BODY()
	
public:	
	APickupItemSpawnPoint();

	void OnConstruction(const FTransform& Transform) override;


	UFUNCTION(BlueprintImplementableEvent)
	void OnConstructionAs(const FTransform& Transform);
};
