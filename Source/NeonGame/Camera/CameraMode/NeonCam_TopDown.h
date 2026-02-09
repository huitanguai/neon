// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraManager/NeonCameraMode.h"

#include "NeonCam_TopDown.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCam_TopDown : public UNeonCameraMode
{
	GENERATED_BODY()

public:
	virtual void UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime, struct FTViewTarget& OutVT) override;
	virtual void OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode) override;
	
	
	UFUNCTION(BlueprintCallable)
	void RotationYawFollowController(bool Enable);
	
	UFUNCTION(BlueprintCallable)
	void AddCameraArmLengthInput(float Value);
protected:
	// 摄像机视野角度
	UPROPERTY(EditAnywhere)
	float TopDownFOV = 90.f;

	// 摄像机臂长
	UPROPERTY(EditDefaultsOnly,Category = "Config")
	float ArmLength = 800.f;
	UPROPERTY(EditDefaultsOnly,Category = "Config")
	float MinArmLength = 400.f;
	UPROPERTY(EditDefaultsOnly,Category = "Config")
	float MaxArmLength = 1200.f;	
	UPROPERTY(EditDefaultsOnly,Category = "Config")
	float ArmChangeSpeed = 1200.f;	
	
	UPROPERTY(EditDefaultsOnly,Category = "Config")
	float ArmLerpSpeed = 2.f;	
	
	// 与地面的夹角（度）
	UPROPERTY(EditAnywhere,Category = "Config")
	float PitchAngle = 45.f;
private:
	UPROPERTY()
	bool bRotationYawFollowController = false;
	UPROPERTY(Transient)
	float CurrentCameraArmLength;
	
	UPROPERTY(Transient)
	float TargetCameraArmLength;
	
	UPROPERTY(Transient)
	FRotator LastControllerRotation;
	
	
};
