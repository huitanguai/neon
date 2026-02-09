// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"

#include "NeonAIAnimNotifyState_Trample.generated.h"

/**
 * 
 */
class UNeonTrampleTraceComponent;

UCLASS()
class NEONGAME_API UNeonAIAnimNotifyState_Trample : public UAnimNotifyState
{
	GENERATED_BODY()


public:


	UFUNCTION(BlueprintCallable)
	UNeonTrampleTraceComponent* FindComponentByClass_AS(AActor* Actor);
	
		
};
