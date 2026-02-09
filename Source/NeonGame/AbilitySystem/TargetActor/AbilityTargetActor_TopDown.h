// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilityTargetActor_UltSingleLineTrace.h"
#include "AbilityTargetActor_TopDown.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API AAbilityTargetActor_TopDown : public AGameplayAbilityTargetActor_UltSingleLineTrace
{
	GENERATED_BODY()
public:

	
	AAbilityTargetActor_TopDown();
	virtual FHitResult PerformTrace(AActor* InSourceActor) override;
	virtual void ConfirmTargeting() override;
	virtual void ConfirmTargetingAndContinue() override;
	bool CheckPointIsValid(const FVector& InPoint) const;
	FVector AdjustPointForMinDistance(const FVector& InPoint) const;
public:	
	float MaxRange;
	float MinDistance = 500.0f;
	bool bEnableMinDistanceClamp = false;
	
	TArray<FVector> AllPoint;
	
private:
	FHitResult LastPreviewHitResult;
};
