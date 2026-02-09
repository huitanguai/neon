// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraManager/NeonCam_ThirdPerson.h"
#include "NeonCam_Jump.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCam_Jump : public UNeonCam_ThirdPerson
{
	GENERATED_BODY()
	virtual void ProcessPivotToWorld(FTransform& InPivotToWorld, float DeltaTime) override;
	
	virtual void OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode) override;
	
	UPROPERTY()
	FVector CurrentLocation;

	UPROPERTY(EditAnywhere, Category = "Camera|Lag", meta = (ClampMin = "0.0"))
	float MaxLagDistance = 20.0f;

	UPROPERTY(EditAnywhere, Category = "Camera|Lag", meta = (ClampMin = "0.0"))
	float InterpSpeed = 5.0f;
};
