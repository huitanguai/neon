// Copyright Epic Games, Inc. All Rights Reserved.


#include "PickupItemSpawnPoint.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(PickupItemSpawnPoint)


// Sets default values
APickupItemSpawnPoint::APickupItemSpawnPoint()
{
}

void APickupItemSpawnPoint::OnConstruction(const FTransform& Transform)
{
	OnConstructionAs(Transform);
}
