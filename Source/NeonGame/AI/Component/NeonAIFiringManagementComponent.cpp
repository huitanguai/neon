// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonAIFiringManagementComponent.h"

#include "GameFramework/Actor.h"

// Sets default values for this component's properties
UNeonAIFiringManagementComponent::UNeonAIFiringManagementComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
	CurrentFiringStopType = ENeonAIFiringStopType::Immediately;
}


// Called when the game starts
void UNeonAIFiringManagementComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UNeonAIFiringManagementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UNeonAIFiringManagementComponent::StartFire(const FNeonAIFiringConfig& FiringConfig)
{
	if (GetOwner() == nullptr)
	{
		return;
	}

	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	
	CurrentFiringStopType = ENeonAIFiringStopType::Immediately;
	CurrentFiringConfig = FiringConfig;
	OnStartFire(FiringConfig);
}

void UNeonAIFiringManagementComponent::StopFire(ENeonAIFiringStopType StopType)
{
	if (GetOwner() == nullptr)
    {
    	return;
    }

    if (!GetOwner()->HasAuthority())
    {
    	return;
    }
	
	CurrentFiringStopType = StopType;
	OnStopFire(CurrentFiringStopType);
	
	OnAIFiringStop.Broadcast(CurrentFiringStopType);
}
