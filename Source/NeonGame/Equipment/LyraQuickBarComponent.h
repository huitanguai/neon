// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "NeonEquipmentBaseBarComponent.h"
#include "Components/ControllerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "LyraQuickBarComponent.generated.h"

class AActor;
class ULyraEquipmentInstance;
class ULyraEquipmentManagerComponent;
class UNeonSkillBarComponent;
class UObject;
struct FFrame;

UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class ULyraQuickBarComponent : public UNeonEquipmentBaseBarComponent
{
	GENERATED_BODY()

public:
	ULyraQuickBarComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
#pragma region Instance全同步----for瞬切
	virtual void WhenAddItemToSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item) override;
#pragma endregion
    virtual void CycleActiveSlotBackward() override;
	virtual void CycleActiveSlotForward() override;

protected:
	virtual void BeginPlay() override;
	virtual void OnRepSlotsInner() override;
	virtual void SetActiveSlotIndexForEquipInner(int32 Index,bool bForceChangeOldToBack = false) override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};

USTRUCT(BlueprintType)
struct FLyraQuickBarSlotsChangedMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	TObjectPtr<AActor> Owner = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	TArray<TObjectPtr<ULyraInventoryItemInstance>> Slots;
};


USTRUCT(BlueprintType)
struct FLyraQuickBarActiveIndexChangedMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	TObjectPtr<AActor> Owner = nullptr;

	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	int32 ActiveIndex = 0;
};
