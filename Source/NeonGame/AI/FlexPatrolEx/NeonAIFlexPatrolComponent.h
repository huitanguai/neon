// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "FlexPatrol/Public/FlexPatrolComponent.h"
#include "NeonAIFlexPatrolComponent.generated.h"

UCLASS(Blueprintable)
class NEONGAME_API UNeonAIFlexPatrolComponent : public UFlexPatrolComponent
{
	GENERATED_BODY()

public:
	UNeonAIFlexPatrolComponent();
	
	UFUNCTION(BlueprintCallable, Category = "FlexPatrol")
	void SetFirstZone(class AFlexPatrolZone* NewFirstZone);

	UFUNCTION(BlueprintCallable, Category = "FlexPatrol")
	class AFlexPatrolZone* GetFirstZone() const;
};
