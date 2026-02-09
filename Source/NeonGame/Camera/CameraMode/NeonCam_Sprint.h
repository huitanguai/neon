// Fill out your copyright notice in the Description page of Project Settings.

#pragma once


#include "CoreMinimal.h"
#include "Camera/CameraManager/NeonCam_ThirdPerson.h"
#include "NeonCam_Sprint.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCam_Sprint : public UNeonCam_ThirdPerson
{
	GENERATED_BODY()
public:
	virtual void OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode) override;
	virtual void UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime,
						  struct FTViewTarget& OutVT) override;
protected:
	UPROPERTY(EditAnywhere, Category = "Camera")
	TObjectPtr<UCurveFloat> ExtraArmLengthCurve;
	
	virtual FTransform ComputeCameraToWorld(const AActor* ViewTarget, FTransform const& PivotToWorld) override;
private:
	float AccTime = 0.f;
};
