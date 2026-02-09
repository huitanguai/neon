// Copyright Epic Games, Inc. All Rights Reserved.

#include "BackpackItemEntry.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Item/NeonBackpackComponent.h"
#include "Item/ItemData.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "LyraLogChannels.h"
#include "TableExported/RowStruct/Item_RowStruct.h"
#include "Tools/NeonLogSetting.h"


UBackpackItemEntry::UBackpackItemEntry(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	//LoadConfigData();
}

int32 UBackpackItemEntry::GetItemID()
{
	if (IsConfigObject)
	{
		return ItemID;
	}
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return 0;
	return InventoryEntry->GetItemID();
}

int32 UBackpackItemEntry::GetEntryStackCount()
{
	if (IsConfigObject)
	{
		return ItemNum;
	}
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return 0;
	return InventoryEntry->GetStackCount();
}

EItemSourceType UBackpackItemEntry::GetEntryItemSourceType()
{
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return EItemSourceType::None;
	return InventoryEntry->GetItemSourceType();
}

void UBackpackItemEntry::SetEntryItemSourceType(EItemSourceType Value)
{
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return;
	InventoryEntry->SetItemSourceType(Value);
}

EItemSourceType UBackpackItemEntry::GetEntryItemLastSourceType()
{
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return EItemSourceType::None;
	return InventoryEntry->GetLastObservedItemSourceType();
}

EInventoryChangeReason UBackpackItemEntry::GetEntryInventoryChangeReason()
{
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return EInventoryChangeReason::None;
	return InventoryEntry->GetInventoryChangeReason();
}

int32 UBackpackItemEntry::GetEntryItemSlotIndex()
{
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return -1;
	return InventoryEntry->GetSlotIndex();
}

void UBackpackItemEntry::SetEntryItemSlotIndex(int32 SlotIndex)
{
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return;
	InventoryEntry->SetSlotIndex(SlotIndex);
}

int32 UBackpackItemEntry::GetEntryItemLastSlotIndex()
{
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return -1;
	return InventoryEntry->GetLastObservedSlotIndex();
}

int32 UBackpackItemEntry::GetEntryItemSellPrice()
{
	if (!IsConfigObject)
	{
		UpdateInventoryEntry();
	}

	int32 Price = GetItemSellPrice();
	Price *= GetEntryStackCount();
	return Price;
}

int32 UBackpackItemEntry::GetDuraitity()
{
	ULyraInventoryItemInstance* InventoryItemInstance = GetEntryItemInstance();
	if (IsValid(InventoryItemInstance))
	{
		InventoryItemInstance->GetDuraitity();
	}
	return 0;
}

void UBackpackItemEntry::SetDuraitity(int32 Value)
{
	ULyraInventoryItemInstance* InventoryItemInstance = GetEntryItemInstance();
	if (IsValid(InventoryItemInstance))
	{
		InventoryItemInstance->SetDuraitity(Value);
	}
}

ULyraInventoryItemInstance* UBackpackItemEntry::GetEntryItemInstance()
{
	UpdateInventoryEntry();
	if (nullptr == InventoryEntry) return nullptr;
	return InventoryEntry->GetItemInstance();
}

void UBackpackItemEntry::SetInventoryEntry(FLyraInventoryEntry* Value)
{
	InventoryEntry = Value;
	IsConfigObject = false;
}

inline void UBackpackItemEntry::UpdateInventoryEntry()
{
	/*if (nullptr == InventoryEntry || UID != InventoryEntry->ReplicationID)
	{*/
		InventoryEntry = nullptr;
		if (!NeonBackpackComponent.IsValid())
		{
			NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UBackpackItemEntry::UpdateInventoryEntry NeonBackpackComponent is NULL"));
			return;
		}
		ULyraInventoryManagerComponent* InventoryManager = NeonBackpackComponent->GetInventoryManagerComponent();
		if (!IsValid(InventoryManager)) return;
		bool bResult{ false };
		FLyraInventoryEntry& ItemEntry = InventoryManager->GetItemEntryByReplicationID(UID, bResult);
		if (bResult)
		{
			InventoryEntry = &ItemEntry;
		}
		else
		{
			NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UBackpackItemEntry::UpdateInventoryEntry FLyraInventoryEntry is NULL"));
			InventoryEntry = nullptr;
		}
	/*}*/
}



void UBackpackItemEntry::SetItemID(int32 Value)
{
	if (nullptr != InventoryEntry)
	{
		return;
	}
	IsConfigObject = true;
	ItemID = Value;
}

void UBackpackItemEntry::SetItemNum(int32 Value)
{
	ItemNum = Value;
}

void UBackpackItemEntry::SetItemNumOwned(int32 Value)
{
	ItemNumOwned = Value;
}

const FItemData* UBackpackItemEntry::GetCacheItemData()
{
	if (CacheItemData)
	{
		return CacheItemData;
	}
	int32 CurItemID = GetItemID();
	if (CurItemID <= 0)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UBackpackItemEntry::GetCacheItemData Invalid ItemID: %d"), CurItemID);
	}
	CacheItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(CurItemID);
	return CacheItemData;
}

bool UBackpackItemEntry::GetCacheItemData(FItemData& ItemData)
{
	if (CacheItemData)
	{
		ItemData = *CacheItemData;
		return true;
	}
	int32 CurItemID = GetItemID();
	if (CurItemID <= 0)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UBackpackItemEntry::GetCacheItemData reference Invalid ItemID: %d"), CurItemID);
	}
	CacheItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(CurItemID);
	if (CacheItemData)
	{
		ItemData = *CacheItemData;
		return true;
	}
	NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("UBackpackItemEntry::GetCacheItemData reference Item not found with ID: %d"), CurItemID);
	return false;
}

const FTableCfg_Item* UBackpackItemEntry::GetCacheItemConfig()
{
	if (CacheItemConfig)
	{
		return CacheItemConfig;
	}

	int32 CurItemID = GetItemID();
	if (CurItemID <= 0)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UBackpackItemEntry::GetCacheItemConfig Invalid ItemID: %d"), CurItemID);
	}
	// 获取数据
	if (const FTableCfg_Item* ItemConfigPtr = UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID(CurItemID))
	{
		CacheItemConfig = ItemConfigPtr;
		return CacheItemConfig;
	}
	// 记录未找到的情况
	NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UBackpackItemEntry::GetCacheItemConfig Item not found with ID: %d"), CurItemID);
	return nullptr;
}

bool UBackpackItemEntry::GetCacheItemConfig(FTableCfg_Item& ItemConfig)
{
	if (CacheItemConfig)
	{
		ItemConfig = *CacheItemConfig;
		return true;
	}
	int32 CurItemID = GetItemID();
	if (CurItemID <= 0)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryItemInstance::GetCacheItemConfig reference Invalid ItemID: %d"), CurItemID);
	}
	CacheItemConfig = GetCacheItemConfig();
	if (CacheItemConfig)
	{
		ItemConfig = *CacheItemConfig;
		return true;
	}
	NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("ULyraInventoryItemInstance::GetCacheItemConfig reference Item not found with ID: %d"), CurItemID);
	return false;
}

FText UBackpackItemEntry::GetItemName()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return FText();

	return CacheItemConfig->Name;
}

FText UBackpackItemEntry::GetItemBriefDesc()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return FText();

	return CacheItemConfig->BriefDesc;
}

FText UBackpackItemEntry::GetItemDetailedDesc()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return FText();

	return CacheItemConfig->DetailedDesc;
}

EItemType UBackpackItemEntry::GetItemType()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return EItemType::None;

	return CacheItemConfig->ItemType;
}

EItemDetailType UBackpackItemEntry::GetItemDetailType()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return EItemDetailType::None;

	return CacheItemConfig->DetailType;
}

int32 UBackpackItemEntry::GetItemBaseCoinValue()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return 0;

	return CacheItemConfig->BaseCoinValue;
}

EItemQuality UBackpackItemEntry::GetItemQuality()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return EItemQuality::None;

	return CacheItemConfig->Quality;
}

int32 UBackpackItemEntry::GetItemSellPrice()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return 0;

	return CacheItemConfig->sells;
}

EItemGridType UBackpackItemEntry::GetItemGridType()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return EItemGridType::None;

	return CacheItemConfig->GridType;
}

bool UBackpackItemEntry::GetItemIsStackAble()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return false;

	return CacheItemConfig->StackLimit != 1;
}

int32 UBackpackItemEntry::GetItemStackLimit()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return 0;

	return CacheItemConfig->StackLimit;
}

int32 UBackpackItemEntry::GetMaxOwnedCount()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return 0;

	return CacheItemConfig->Quantityforsalesss;
}

FName UBackpackItemEntry::GetItemSmallIcon()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("Item not found with ID: %d"), ItemID);
		return FName("Combust01");
	}
	return CacheItemConfig->SmallIcon;
}

FName UBackpackItemEntry::GetSilhouetteIcon()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("Item not found with ID: %d"), ItemID);
		return FName("Combust01");
	}
	return CacheItemConfig->SilhouetteIcon;
}

int32 UBackpackItemEntry::GetDeathDropPercent()
{
	if (CacheItemData == nullptr) GetCacheItemData();
	if (CacheItemData == nullptr) return 0;

	return CacheItemData->DeathDropPercent;
}

bool UBackpackItemEntry::GetIsEvacuationFailDrop()
{
	if (CacheItemData == nullptr) GetCacheItemData();
	if (CacheItemData == nullptr) return 0;

	return CacheItemData->bEvacuationFailDrop;
}

int32 UBackpackItemEntry::GetWeight()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr)
	{
		return 0;
	}
	return CacheItemConfig->Weight;
}

int32 UBackpackItemEntry::GetEntryItemWeight()
{
	if (!IsConfigObject)
	{
		UpdateInventoryEntry();
	}
	int32 Weight = GetWeight();
	Weight *= GetEntryStackCount();
	return Weight;
}


void UBackpackItemEntry::LoadConfigData()
{
	//CacheItemData = GetCacheItemData();
	CacheItemConfig = GetCacheItemConfig();
}


