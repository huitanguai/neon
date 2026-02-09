// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TriggerBox.h"
#include "Engine/TriggerSphere.h"
#include "Engine/TriggerCapsule.h"
#include "NeonAIMusicBoxActor.generated.h"

UCLASS(Abstract, Blueprintable, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAIMusicBoxActor : public ATriggerBox
{
	GENERATED_BODY()

public:
	ANeonAIMusicBoxActor();
};

UCLASS(Abstract, Blueprintable, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAIMusicSphereActor : public ATriggerSphere
{
	GENERATED_BODY()

public:
	ANeonAIMusicSphereActor();
};

UCLASS(Abstract, Blueprintable, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAIMusicCapsuleActor : public ATriggerCapsule
{
	GENERATED_BODY()

public:
	ANeonAIMusicCapsuleActor();
};
