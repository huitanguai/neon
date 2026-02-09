// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAITerritoryDebugComponent.h"
#include "NeonAISubTerritoryConfigInstance.h"
#include "NeonAITerritoryActor.h"
#include "Engine/World.h"


// Sets default values for this component's properties
UNeonAITerritoryDebugComponent::UNeonAITerritoryDebugComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

#if WITH_EDITORONLY_DATA
	bTickInEditor = true;
#endif
	// ...
}


// Called when the game starts
void UNeonAITerritoryDebugComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UNeonAITerritoryDebugComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

#if WITH_EDITOR
	if (GetWorld() == nullptr)
	{
		return;
	}

	const bool bAllowDebug = (GetWorld()->WorldType == EWorldType::PIE || GetWorld()->WorldType == EWorldType::Editor);

	if (!bAllowDebug)
	{
		return;
	}
	
	ANeonAITerritoryActor* AITerritoryActor = GetOwner<ANeonAITerritoryActor>();

	if (AITerritoryActor == nullptr)
	{
		return;
	}

	for (UNeonAISubTerritoryConfigInstance* ConfigInstance : AITerritoryActor->TerritoryConfig.SubTerritoryConfigInstances)
	{
		if (!IsValid(ConfigInstance))
		{
			continue;
		}

		ConfigInstance->CallDebug(AITerritoryActor, DeltaTime);
	}
#endif
	
	// ...
}

