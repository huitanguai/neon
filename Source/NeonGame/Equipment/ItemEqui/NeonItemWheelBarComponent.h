// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Equipment/NeonEquipmentBaseBarComponent.h"
#include "Components/ControllerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"

#include "NeonItemWheelBarComponent.generated.h"

class AActor;
class ULyraEquipmentInstance;
class ULyraEquipmentManagerComponent;
class UNeonSkillBarComponent;
class UObject;
struct FFrame;

UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class UNeonItemWheelBarComponent : public UNeonEquipmentBaseBarComponent
{
	GENERATED_BODY()

public:
	UNeonItemWheelBarComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void BeginPlay() override;
private:
	// virtual void EquipItemInSlot(int32 SlotIndex) override;
	// virtual void UnequipItemInSlot() override;

protected:
	virtual void OnRepSlotsInner() override;
};