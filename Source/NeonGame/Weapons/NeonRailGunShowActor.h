// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonShootWeaponShowActor.h"
#include "NeonRailGunShowActor.generated.h"

UCLASS()
class NEONGAME_API ANeonRailGunShowActor : public ANeonShootWeaponShowActor
{
	GENERATED_BODY()

public:
	virtual void StopAllAnimationInner(float InBlendOutTime) override;
};
