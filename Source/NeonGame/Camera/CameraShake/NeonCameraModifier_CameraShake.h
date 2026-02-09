// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Engine/Classes/Camera/CameraModifier_CameraShake.h"
#include "NeonCameraModifier_CameraShake.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCameraModifier_CameraShake : public UCameraModifier_CameraShake
{
	GENERATED_BODY()
public:
	UNeonCameraModifier_CameraShake(const FObjectInitializer& ObjectInitializer);

	virtual UCameraShakeBase* AddCameraShake(TSubclassOf<UCameraShakeBase> NewShake, const FAddCameraShakeParams& Params) override;

	virtual bool ModifyCamera(float DeltaTime, struct FMinimalViewInfo& InOutPOV) override;

protected:
	int32 CurrentHighestPriority = -1;

	static int32 GetShakePriority(const UCameraShakeBase* Shake);
	
	void UpdateCurrentHighestPriority();
	
};
