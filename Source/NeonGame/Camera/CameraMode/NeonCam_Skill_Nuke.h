// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraManager/NeonCam_ThirdPerson.h"
#include "NeonCam_Skill_Nuke.generated.h"

USTRUCT(BlueprintType)
struct FNukeSkillCameraConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Config")
	FTransform TargetOffset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Config")
	FTransform SocketOffset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Config")
	float ArmLength = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Config")
	float FOV = 90.0f;
};

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCam_Skill_Nuke : public UNeonCam_ThirdPerson
{
	GENERATED_BODY()

public:
	/** 
	 * 设置蓄力进度，填入百分比
	 * @param Progress - 蓄力百分比
	 */
	UFUNCTION(BlueprintCallable)
	void SetChargeProgress(float Progress);

	UPROPERTY(EditDefaultsOnly, Category = "Skill|Config")
	FNukeSkillCameraConfig ChargeCompleteConfig;

protected:
	// TargetOffset
	virtual FTransform GetPivotToViewTarget(const AActor* ViewTarget) override;

	// Socket offset + ArmLength
	virtual FTransform GetCameraToPivot(const AActor* ViewTarget) override;

	// FOV
	virtual float ComputeFinalFOV(const AActor* ViewTarget) const override;

	// Base Socket offset
	virtual FTransform GetBaseCameraToPivot(const AActor* ViewTarget) override;

private:
	float ChargeProgress;
};
