// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAction_PickupItem.h"
#include "Character/LyraCharacter.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/InventoryFragment_SetStats.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "TableExported/RowStruct/Item_RowStruct.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAction_PickupItem)

void UInteractAction_PickupItem::EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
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

bool UInteractAction_PickupItem::GiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter)
{
	if (nullptr == ItemInteract) return false;
	if (nullptr == ReceCharacter) return false;
	ULyraInventoryManagerComponent* IMC = ReceCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return false;
	int32 CustomItemID = ItemInteract->GetID();
	int32 AmountMax = 0;
	const FTableCfg_Item* ItemConfigPtr = UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID(CustomItemID);
	if (ItemConfigPtr != nullptr)
	{
		AmountMax = ItemConfigPtr->Quantityforsalesss;
	}

	int32 CurAmount = IMC->GetTotalItemCountByConfigID(CustomItemID);
	int32 ExpectAmount = ItemInteract->GetItemAmount(PickupAmount);
	int32 Amount = ExpectAmount;
	if (AmountMax > 0)
	{
		Amount = FMath::Min(ExpectAmount, FMath::Max(0, AmountMax - CurAmount));
	}

	if (Amount <= 0) return false;


	UNeonBackpackComponent* BackpackComponent = ReceCharacter->GetBackpackComponent();
	if (!IsValid(BackpackComponent)) return true;

	TWeakObjectPtr<ANeonItemInteract> ItemInteractWeakPtr = MakeWeakObjectPtr(ItemInteract);
	auto AsyncFunc = [ItemInteractWeakPtr](FLyraInventoryEntry& InventoryEntry, int32 ReplicationID)
	{
		if (!ItemInteractWeakPtr.IsValid())
		{
			return;
		}

		ULyraInventoryItemInstance* NewInstance = InventoryEntry.GetItemInstance();
		if (nullptr == NewInstance)
		{
			return;
		}
		ItemInteractWeakPtr->ReloadItemStats(NewInstance);
		ItemInteractWeakPtr->SetItemInstData(NewInstance);
	};

	BackpackComponent->AddItemEntryByID(CustomItemID, Amount, EInventoryChangeReason::PickUp, AsyncFunc);
	ItemInteract->NotifyClientAddItem(ReceCharacter, CustomItemID, Amount);
	return true;
}

void UInteractAction_PickupItem::OnGiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter)
{
	if (nullptr == ItemInteract) return;
	if (nullptr == ReceCharacter) return;
	ItemInteract->OnGiveItem(ReceCharacter);
}
