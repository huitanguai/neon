// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Engine/Classes/Camera/CameraShakeBase.h"
#include "NeonCameraShake.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCameraShake : public UCameraShakeBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Priority")
	int32 ShakePriority = 0;
};
