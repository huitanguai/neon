// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonItemWheelBarComponent.h"

#include "Equipment/LyraEquipmentDefinition.h"
#include "Equipment/LyraEquipmentInstance.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/Pawn.h"
#include "Inventory/InventoryFragment_EquippableItem.h"
#include "NativeGameplayTags.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonItemWheelBarComponent)

class FLifetimeProperty;
class ULyraEquipmentDefinition;

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Lyra_QuickBar_Message_SlotsChanged, "Lyra.QuickBar.Message.SlotsChanged");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Lyra_QuickBar_Message_ActiveIndexChanged, "Lyra.QuickBar.Message.ActiveIndexChanged");

UNeonItemWheelBarComponent::UNeonItemWheelBarComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
}

void UNeonItemWheelBarComponent::BeginPlay()
{
	Super::BeginPlay();
	NumSlots = 6;
}

// void UNeonItemWheelBarComponent::EquipItemInSlot(int32 SlotIndex)
// {
// 	Super::EquipItemInSlot(SlotIndex);
// 	check(Slots.IsValidIndex(SlotIndex));
//
// 	if (ULyraInventoryItemInstance* SlotItem = Slots[SlotIndex])
// 	{
// 		if (ULyraEquipmentManagerComponent* EquipmentManager = FindEquipmentManager())
// 		{
// 			// EquipmentManager->PushEquipment(ENeonEquipmentStackID::MainHand, ENeonEquipmentStackSource::ItemBar,
// 			// 	this, SlotIndex, nullptr,
// 			// 	SlotItem, SlotItem->GetItemID(), true, true);
// 		}
// 	}
// }

// void UNeonItemWheelBarComponent::UnequipItemInSlot()
// {
// 	Super::UnequipItemInSlot();
// 	if (!Slots.IsValidIndex(ActiveSlotIndex)) return;
// 	if (ULyraInventoryItemInstance* SlotItem = Slots[ActiveSlotIndex])
// 	{
// 		if (ULyraEquipmentManagerComponent* EquipmentManager = FindEquipmentManager())
// 		{
// 			//EquipmentManager->PopEquipment(ENeonEquipmentStackID::MainHand, ENeonEquipmentStackSource::ItemBar);
// 		}
// 	}
// }

void UNeonItemWheelBarComponent::OnRepSlotsInner()
{
	Super::OnRepSlotsInner();

}
