// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainBase.h"
#include "UObject/Object.h"
#include "CustomUltimateTrainCameraLogicBase.generated.h"

class ANeonMissileCameraRig;
/**
 * 
 */
UCLASS(BlueprintType,Blueprintable)
class NEONGAME_API UCustomUltimateTrainCameraLogicBase : public UObject
{
	
	GENERATED_BODY()
	friend class ANeonMissileCameraRig;
	
	void Init(ANeonMissileCameraRig* InCameraRigActor);

protected:
	UFUNCTION(BlueprintNativeEvent, Category = "Camera|Animation")
	void OnCalculatedCameraTransform(float CurrentTime,FTransform& PreCameraTransform);
	UFUNCTION(BlueprintPure)
	FTrainLaunchPolicyInstanceHandle GetOwnerPolicyInstanceHandle()const;
	
private:
	TWeakObjectPtr<ANeonMissileCameraRig> CameraRigActor;
	
};
