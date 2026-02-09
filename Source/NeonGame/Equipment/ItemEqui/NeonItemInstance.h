// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Cosmetics/LyraCosmeticAnimationTypes.h"
#include "Equipment/LyraEquipmentInstance.h"
#include "GameFramework/InputDevicePropertyHandle.h"

#include "NeonItemInstance.generated.h"

class UAnimInstance;
class UObject;
struct FFrame;
struct FGameplayTagContainer;
class UInputDeviceProperty;

/**
 * UNeonItemInstance
 *
 */
UCLASS()
class NEONGAME_API UNeonItemInstance : public ULyraEquipmentInstance
{
	GENERATED_BODY()

public:
	UNeonItemInstance(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
