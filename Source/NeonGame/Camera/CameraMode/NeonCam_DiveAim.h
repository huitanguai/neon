// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraManager/NeonCam_ThirdPerson.h"
#include "NeonCam_DiveAim.generated.h"

class UCurveVector;

UCLASS()
class NEONGAME_API UNeonCam_DiveAim : public UNeonCam_ThirdPerson
{
	GENERATED_BODY()

public:
	virtual void OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode) override;
	virtual void OnRemovedFromStack() override;

	virtual void UpdateCamera(AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime,
	                          FTViewTarget& OutVT) override;

protected:
	virtual FTransform GetBaseCameraToPivot(const AActor* ViewTarget) override;

	UPROPERTY(EditAnywhere, Category = "Camera|DiveAim")
	TObjectPtr<UCurveVector> AdditiveSocketOffsetCurve;

	UPROPERTY(EditAnywhere, Category = "Camera|DiveAim", meta = (ClampMin = "0.0"))
	float AdditiveSocketOffsetInterpSpeed = 10.f;

	UPROPERTY(EditAnywhere, Category = "Camera|DiveAim", meta = (ClampMin = "0.0"))
	float MinHorizontalSpeedForOffset = 10.f;

private:
	FVector CurrentAdditiveSocketOffset = FVector::ZeroVector;
	bool bHasAdditiveSocketOffset = false;
};

