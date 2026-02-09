// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAction_PickupWeapon.h"
#include "Character/LyraCharacter.h"
#include "Player/NeonPlayerRespawnComponent.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/InventoryFragment_SetStats.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "Item/ItemInteract/PickupItem/NeonItemInteract_Weapon.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "TableExported/RowStruct/Item_RowStruct.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAction_PickupWeapon)

void UInteractAction_PickupWeapon::EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	if (nullptr == ItemInteract) return;
	if (nullptr == Character) return;
	ENetMode NetMode = Character->GetNetMode();
	if (ENetMode::NM_Client == NetMode) return;
	ANeonItemInteract* ItemInteractPtr = Cast<ANeonItemInteract>(ItemInteract);
	if (nullptr == ItemInteractPtr) return;
	if (ItemInteractPtr->IsEmpty()) return;
	if (GiveItem(ItemInteractPtr, Character))
	{
		OnGiveItem(ItemInteractPtr, Character);
	}
}

bool UInteractAction_PickupWeapon::GiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter)
{
	if (nullptr == ItemInteract) return false;
	if (nullptr == ReceCharacter) return false;
	ANeonItemInteract_Weapon* WeaponInteractPtr = Cast<ANeonItemInteract_Weapon>(ItemInteract);
	if (nullptr == WeaponInteractPtr) return false;
	int32 ItemID = ItemInteract->GetID();
	ALyraPlayerController* LyraPC = ReceCharacter->GetLyraPlayerController();
	if (!IsValid(LyraPC))
	{
		return false;
	}

	ULyraInventoryManagerComponent* IMC = ReceCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC))
	{
		return false;
	}

	UNeonBackpackComponent* BackpackC = ReceCharacter->GetBackpackComponent();
	if (!IsValid(BackpackC))
	{
		return false;
	}

	ULyraQuickBarComponent* QuickBar = LyraPC->FindComponentByClass<ULyraQuickBarComponent>();
	if (!IsValid(QuickBar))
	{
		return false;
	}

	const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(ItemID);
	if (nullptr == ItemData)
	{
		return false;
	}


	const UNeonWeaponGlobalGameSetting* WeaponGlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!WeaponGlobalSettings)
	{
		return false;
	}

	ULyraEquipmentManagerComponent* EquipmentManagerComp = ReceCharacter->GetEquipmentManagerComponent();
	if (!IsValid(EquipmentManagerComp))
	{
		return false;
	}

	// 获取武器可拾取道具所对应的槽位
	int32 SlotIndex = 0;
	if (ItemData->InventoryItemDefinition)
	{
		if (ULyraInventoryItemDefinition* ItemCDO = ItemData->InventoryItemDefinition->GetDefaultObject<ULyraInventoryItemDefinition>())
		{
			SlotIndex = ItemCDO->QuickBarSlotIndex;
		}
	}

	ULyraEquipmentInstance* EquipmentInstance = EquipmentManagerComp->GetBarEquipmentIntance(QuickBar, SlotIndex);
	WeaponInteractPtr->ThrowAwayOldWeapon(EquipmentInstance);


	TArray<ULyraInventoryItemInstance*> Slots = QuickBar->GetSlots();
	if (Slots.IsValidIndex(SlotIndex) && IsValid(Slots[SlotIndex]))
	{
		QuickBar->RemoveItemFromSlot(SlotIndex);
		IMC->RemoveItemInstance(Slots[SlotIndex], EInventoryChangeReason::ThrowAway);
	}

	//ULyraInventoryItemInstance* NewInstance = IMC->AddItemByConfigID(ItemID, 1, EInventoryChangeReason::PickUp);

	TWeakObjectPtr<ANeonItemInteract_Weapon> WeakThis = MakeWeakObjectPtr(WeaponInteractPtr);
	TWeakObjectPtr<ULyraQuickBarComponent> WeakQuickBar = MakeWeakObjectPtr(QuickBar);
	auto AsyncFunc = [WeakThis, WeakQuickBar, SlotIndex](FLyraInventoryEntry& InventoryEntry, int32 ReplicationID)
	{
		if (!WeakThis.IsValid())
		{
			return;
		}
		if (!WeakQuickBar.IsValid())
		{
			return;
		}
		ULyraInventoryItemInstance* NewInstance = InventoryEntry.GetItemInstance();
		if (nullptr == NewInstance)
		{
			return;
		}
		WeakThis->ReloadItemStats(NewInstance);
		WeakThis->SetItemInstData(NewInstance);
		WeakQuickBar->AddItemToSlot(SlotIndex, NewInstance);
	};
	BackpackC->AddItemEntryByID(ItemID, 1, EInventoryChangeReason::PickUp, AsyncFunc, EItemSourceType::None);
	// QuickBar->SetActiveSlotIndex(SlotIndex);
	ItemInteract->NotifyClientAddItem(ReceCharacter, ItemInteract->GetID(), 1);

	// 修改武器道具挂载表
	if (UNeonPlayerRespawnComponent* PlayerRespawnComp = LyraPC->FindComponentByClass<UNeonPlayerRespawnComponent>())
	{
		PlayerRespawnComp->ChangeWeaponItemID(ItemID, SlotIndex);
	}

	return true;
}

void UInteractAction_PickupWeapon::OnGiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter)
{
	if (nullptr == ItemInteract) return;
	if (nullptr == ReceCharacter) return;
	ItemInteract->OnGiveItem(ReceCharacter);
}
