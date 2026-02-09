// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAISubTerritoryConfigInstance.h"

#include "BlueprintNodeHelpers.h"

UNeonAISubTerritoryConfigInstance::UNeonAISubTerritoryConfigInstance()
{
	bHasK2_InSubTerritory = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_InSubTerritory"), *this, *StaticClass());
	bHasK2_InLeashSubTerritory = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_InLeashSubTerritory"), *this, *StaticClass());
}

bool UNeonAISubTerritoryConfigInstance::InSubTerritory(const ANeonAITerritoryActor* TerritoryActor, AActor* TargetActor) const
{
	if (bHasK2_InSubTerritory)
	{
		return K2_InSubTerritory(TerritoryActor, TargetActor);
	}

	return false;
}

bool UNeonAISubTerritoryConfigInstance::InLeashSubTerritory(const ANeonAITerritoryActor* TerritoryActor, AActor* TargetActor) const
{
	if (bHasK2_InLeashSubTerritory)
	{
		return K2_InLeashSubTerritory(TerritoryActor, TargetActor);
	}

	return false;
}


FVector UNeonAISubTerritoryConfigInstance::GetTerritoryOriginLocation_Implementation(const ANeonAITerritoryActor* TerritoryActor) const
{
	return FVector::ZeroVector;
}

float UNeonAISubTerritoryConfigInstance::GetTerritoryRange_Implementation() const
{
	return 0.f;
}

float UNeonAISubTerritoryConfigInstance::GetTerritoryLeashRange_Implementation() const
{
	return 0.f;
}


#if WITH_EDITOR
void UNeonAISubTerritoryConfigInstance::CallDebug(ANeonAITerritoryActor* TerritoryActor, float DeltaTime)
{
	K2_CallDebug(TerritoryActor, DeltaTime);
}
#endif
