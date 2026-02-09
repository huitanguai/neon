// Fill out your copyright notice in the Description page of Project Settings.


#include "Destroyable/NeonChaosCacheManager.h"

#include "GeometryCollection/GeometryCollectionComponent.h"


ANeonChaosCacheManager::ANeonChaosCacheManager()
{
}

void ANeonChaosCacheManager::AddObservedComponent(UPrimitiveComponent* Component, const FName& InCacheName, bool InbIsSimulating)
{
	FindOrAddObservedComponent(Component, InCacheName, InbIsSimulating);
}

void ANeonChaosCacheManager::BeginPlay()
{
	Super::BeginPlay();
	// Initialize base on the blueprint setting
	if (GeometryCollectionComponent)
	{
		AddObservedComponent(GeometryCollectionComponent, CacheName);
	}
}
