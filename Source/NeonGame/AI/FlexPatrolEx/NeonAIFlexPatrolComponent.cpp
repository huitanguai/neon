// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIFlexPatrolComponent.h"


// Sets default values for this component's properties
UNeonAIFlexPatrolComponent::UNeonAIFlexPatrolComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	//PrimaryComponentTick.bCanEverTick = false;

	// ...
}

void UNeonAIFlexPatrolComponent::SetFirstZone(class AFlexPatrolZone* NewFirstZone)
{
	this->FirstZone = NewFirstZone;
}

AFlexPatrolZone* UNeonAIFlexPatrolComponent::GetFirstZone() const
{
	return this->FirstZone;
}

