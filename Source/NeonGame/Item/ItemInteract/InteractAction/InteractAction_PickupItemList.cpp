// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAction_PickupItemList.h"
#include "Character/LyraCharacter.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/InventoryFragment_SetStats.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "TableExported/RowStruct/Item_RowStruct.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAction_PickupItemList)

void UInteractAction_PickupItemList::EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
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

bool UInteractAction_PickupItemList::GiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter)
{
	return PickUpAddItem(ItemInteract, ReceCharacter);
}

bool UInteractAction_PickupItemList::PickUpAddItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter)
{
	if (nullptr == ItemInteract) return false;
	if (nullptr == ReceCharacter) return false;
	if (!IsValid(ReceCharacter)) return false;
	ULyraInventoryManagerComponent* IMC = ReceCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC)) return false;
	UNeonBackpackComponent* BackpackComponent = ReceCharacter->GetBackpackComponent();
	if (!IsValid(BackpackComponent)) return false;
	bool HasAdd{ false };
	for (auto i : AddItemList)
	{
		int32 AmountMax = 0;
		const FTableCfg_Item* ItemConfigPtr = UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID(i.Key);
		if (ItemConfigPtr != nullptr)
		{
			AmountMax = ItemConfigPtr->Quantityforsalesss;
		}

		int32 CurAmount = IMC->GetTotalItemCountByConfigID(i.Key);
		int32 Amount = ItemInteract->GetItemAmount(i.Value);
		if (AmountMax > 0)
		{
			Amount = FMath::Min(Amount, FMath::Max(0, AmountMax - CurAmount));
		}

		if (Amount <= 0) continue;

		BackpackComponent->AddItemEntryByID(i.Key, Amount, EInventoryChangeReason::PickUp);
		ItemInteract->NotifyClientAddItem(ReceCharacter, i.Key, Amount);
		HasAdd = true;
	}
	return HasAdd;
}

void UInteractAction_PickupItemList::OnGiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter)
{
	if (nullptr == ItemInteract) return;
	if (nullptr == ReceCharacter) return;
	ItemInteract->OnGiveItem(ReceCharacter);
}
