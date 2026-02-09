// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "NeonLogicFootStepData.generated.h"

class UAkAudioEvent;



/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonLogicFootStepData : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TSoftObjectPtr<UAkAudioEvent> FootStepSound;
	
	UPROPERTY(EditAnywhere, Category = "Interval")
	float WalkStepInterval = 0.4f;
	
	UPROPERTY(EditAnywhere, Category = "Interval")
	float RunStepInterval = 0.32f;
	
	UPROPERTY(EditAnywhere, Category = "Interval")
	float SprintStepInterval = 0.28f;
	
	UPROPERTY(EditAnywhere, Category = "Tag")
	FGameplayTagContainer TagsToBlock;
};
