// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAITerritoryActor.h"

#include "BlueprintNodeHelpers.h"
#include "NeonAITerritorySubsystem.h"


// Sets default values
ANeonAITerritoryActor::ANeonAITerritoryActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bHasK2_OnConstruction = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnConstruction"), *this, *StaticClass());
	bHasK2_InTerritory = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_InTerritory"), *this, *StaticClass());
	bHasK2_InLeashTerritory = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_InLeashTerritory"), *this, *StaticClass());
}

// Called when the game starts or when spawned
void ANeonAITerritoryActor::BeginPlay()
{
	Super::BeginPlay();

	if (UNeonAITerritorySubsystem* TerritorySubsystem = UNeonAITerritorySubsystem::Get(this))
	{
		TerritorySubsystem->RegisterTerritoryActorToSubsystem(this);
	}
}

void ANeonAITerritoryActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (UNeonAITerritorySubsystem* TerritorySubsystem = UNeonAITerritorySubsystem::Get(this))
	{
		TerritorySubsystem->UnRegisterTerritoryActorToSubsystem(this);
	}
}

// Called every frame
void ANeonAITerritoryActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANeonAITerritoryActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (bHasK2_OnConstruction)
	{
		K2_OnConstruction();
	}
}

bool ANeonAITerritoryActor::InTerritory(AActor* TargetActor) const
{
	if (bHasK2_InTerritory)
	{
		return K2_InTerritory(TargetActor);
	}
	
	return false;
}

bool ANeonAITerritoryActor::InLeashTerritory(AActor* TargetActor) const
{
	if (bHasK2_InLeashTerritory)
	{
		return K2_InLeashTerritory(TargetActor);
	}
	
	return false;
}

#if WITH_EDITOR
bool ANeonAITerritoryActor::K2_IsSelectedInEditor() const
{
	return IsSelectedInEditor();
}
#endif

