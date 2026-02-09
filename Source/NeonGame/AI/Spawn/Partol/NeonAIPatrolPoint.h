// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "FlexPatrol/Public/FlexPatrolPoint.h"
#include "NeonAIPatrolPoint.generated.h"

UCLASS(BlueprintType, CollapseCategories, ClassGroup = (PatrolActors, PatrolActors), meta = (Category = "PatrolActors"))
class NEONGAME_API ANeonAIPatrolPoint : public AFlexPatrolPoint
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Spawn")
	FVector K2_FindRandomPoint() const;
};
