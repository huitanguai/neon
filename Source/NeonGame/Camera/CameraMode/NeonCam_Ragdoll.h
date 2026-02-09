// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraManager/NeonCam_ThirdPerson.h"
#include "NeonCam_Ragdoll.generated.h"

/**
 * Abandoned
 */
UCLASS()
class NEONGAME_API UNeonCam_Ragdoll : public UNeonCam_ThirdPerson
{
	GENERATED_BODY()
protected:
	virtual FVector GetFootWorldLocation() override;
};
