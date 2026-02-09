// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
//#include "Animation/AnimCurveTypes.h"
#include "Camera/CameraManager/NeonCam_ThirdPerson.h"
#include "NeonCam_Skill_Slash.generated.h"




USTRUCT(BlueprintType)
struct FSlashSkillCameraConfig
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Config")
	TObjectPtr<UCurveFloat> FOVCurve;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Config")
	TObjectPtr<UCurveFloat> ArmLengthCurve;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Config")
	TObjectPtr<UCurveVector> SocketOffsetLoc;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Config")
	TObjectPtr<UCurveVector> TargetOffsetLoc;
};
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCam_Skill_Slash : public UNeonCam_ThirdPerson
{
	GENERATED_BODY()

public:
	
	UPROPERTY(EditDefaultsOnly, Category = "Skill|Config")
	FSlashSkillCameraConfig ChargeCompleteConfig;
	
	
	virtual void UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime, struct FTViewTarget& OutVT) override;

	virtual void OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode) override;

	virtual void OnRemovedFromStack() override;
	
	virtual void CameraShakeNotify(FTimerHandle& TimerHandle,ECameraEffectType EffectType,UCurveBase* Curve,float TimeStamp) override;

private:
	float CurrentTime = 0.f;
};
