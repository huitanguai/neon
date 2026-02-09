// Fill out your copyright notice in the Description page of Project Settings.


#include "Item.h"
#include "DataRegistryId.h"
#include "DataRegistrySubsystem.h"
#include "LyraLogChannels.h"
#include "TableExported/RowStruct/Item_RowStruct.h"
#include "Tools/NeonLogSetting.h"

void UItem::InitItem(const int64 InItemInstId,const int32 InItemCfgID,const int32 InitNum, const int32 Position,const int32 InCurDurability, const bool InEquipped, const int32 InCurMaxDurability)
{
	ItemCfgId = InItemCfgID;
	ItemInstId = InItemInstId;
	ItemNum = InitNum;
	ItemPos = Position;
	CurDurability = InCurDurability;
	CurMaxDurability = InCurMaxDurability;
	Equipped = InEquipped;
	if (ItemConfig == nullptr) LoadItemCfgData();
}

bool UItem::LoadItemCfgData()
{
	if (ItemCfgId <= 0)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Invalid ItemID: %d"), ItemCfgId);
		return false;
	}

	if (ItemConfig != nullptr) return true;
	
	const FName ItemListName("ItemConfig");
	FDataRegistryId ItemRegistryId(ItemListName, FName(*FString::FromInt(ItemCfgId)));
	if (const FTableCfg_Item* ItemDataPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FTableCfg_Item>(ItemRegistryId))
	{
		ItemConfig = ItemDataPtr;
		return true;
	}
	
	// 记录未找到的情况
	NEON_UE_LOG(this, LogNeonBase, Verbose, TEXT("Item not found with ID: %d"), ItemCfgId);
	return false;
}

#pragma region ItemConfig 

FTableCfg_Item UItem::GetItemConfig()
{
	if (ItemConfig !=nullptr) return *ItemConfig;

	const bool bHasLoadSuccess = LoadItemCfgData();
	if (!bHasLoadSuccess)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return FTableCfg_Item();
	}

	return *ItemConfig;
}

FText UItem::GetItemName()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return FText();
	}
	return ItemConfig->Name;
}

FText UItem::GetItemBriefDesc()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return FText();
	}
	return ItemConfig->BriefDesc; 
}

FText UItem::GetItemDetailedDesc()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return FText();
	}
	return ItemConfig->BriefDesc; 
}
EItemType UItem::GetItemType()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return EItemType::None;
	}
	return ItemConfig->ItemType;
}

EItemDetailType UItem::GetItemDetailType()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return EItemDetailType::None;
	}
	return ItemConfig->DetailType;
}

FName UItem::GetItemSmallIcon()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return FName("Combust01");
	}
	return ItemConfig->SmallIcon; 
}

FName UItem::GetItemLargetIcon()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return FName("Combust01");
	}
	return ItemConfig->LargeIcon; 
}

int32 UItem::GetItemBaseCoinValue()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return 0;
	}

	return ItemConfig->BaseCoinValue; 
}

EItemQuality UItem::GetItemQuality()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return EItemQuality::None;
	}
	return ItemConfig->Quality;
}

EItemGridType UItem::GetItemGridType()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return EItemGridType::None;
	}
	return ItemConfig->GridType;
}

int32 UItem::GetItemStackLimit()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return 1;
	}
	return ItemConfig->StackLimit;
}

bool UItem::GetCanPutInWareHouse()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return false;
	}
	
	return ItemConfig->CanBePutInWareHouse == 1;
}

int32 UItem::GetItemSellPrice()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return 0;
	}

	return ItemConfig->sells;
}

int32 UItem::GetMaxOwnedCount()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return 0;
	}
	return ItemConfig->Quantityforsalesss; 
}

int32 UItem::GetMaxDurability()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return 0;
	}
	return ItemConfig->MaxDurability;
}

float UItem::GetCurDurabilityRatio()
{
	auto MaxDur = GetMaxDurability();
	if (MaxDur > 0)
	{
		return (float)CurDurability / MaxDur;
	}
	return 1; // 没有耐久配置时，耐久比例为1
}

#pragma endregion

int32 UItem::GetRemainStackNum()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return 0;
	}
	const int32 LeaveStackNum = ItemConfig->StackLimit - ItemNum;
	return LeaveStackNum;
}

bool UItem::GetItemIsStackAble()
{
	if (ItemConfig == nullptr) LoadItemCfgData();
	if (ItemConfig == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item not found with ID: %d"), ItemCfgId);
		return false;
	}
	return ItemConfig->StackLimit != 1; 
}

void UItem::SetItemNum(const int32 InItemNum)
{
	ItemNum = InItemNum;
}





