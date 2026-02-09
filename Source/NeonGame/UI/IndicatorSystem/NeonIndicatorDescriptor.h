// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UI/IndicatorSystem/IndicatorDescriptor.h"
#include "NeonIndicatorDescriptor.generated.h"

class APlayerState;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonIndicatorDescriptor : public UIndicatorDescriptor
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable)
	APlayerState* GetOwningPlayerState() const { return OwningPlayerState; }

	UFUNCTION(BlueprintCallable)
	void SetOwningPlayerState(APlayerState* InPlayerState)
	{
		OwningPlayerState = InPlayerState;
	}

	UFUNCTION(BlueprintCallable)
	float GetIndicatorRange() const { return IndicatorRange; }

	UFUNCTION(BlueprintCallable)
	void SetIndicatorRange(float InRange)
	{
		IndicatorRange = InRange;
	}

	UFUNCTION(BlueprintCallable)
	FSlateBrush GetBrush() const { return Brush; }

	UFUNCTION(BlueprintCallable)
	void SetBrush(FSlateBrush InBrush)
	{
		Brush = InBrush;
	}

private:
	UPROPERTY()
	TObjectPtr<APlayerState> OwningPlayerState = nullptr;

	UPROPERTY()
	float IndicatorRange = 0.0f;

	FSlateBrush Brush;
	
};
