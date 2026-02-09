// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemContainer.h"

#include "DataRegistryId.h"
#include "DataRegistrySubsystem.h"
#include "LyraLogChannels.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/InventoryItemInfoObject.h"
#include "Tools/NeonLogSetting.h"

class UInventoryItemInfoObject;
struct FInventoryItemInfo;

void UItemContainer::BeginPlay()
{
	LoadBagCfgData();
}

void UItemContainer::EndPlay()
{
	
}


bool UItemContainer::IsContainerFull()
{
	return ItemList.Num() >= GetContainerCapacity();
}

bool UItemContainer::AddItem(UItem* Item, const int32 Num)
{
	if (Item == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("AddItem Item Is NULL! Please Construct Item!"));
		return false;
	}
	
	if (Num <= 0 )
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("AddItem Num is invalid %d"), Num);
		return false;
	}

	if (IsContainerFull())
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("AddItem Container Is Full! "));
		return false;
	}
	
	if (const int32 InUse = ItemList.Num(); InUse == GetContainerCapacity())
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Item list is full"));
		return false;
	}

	int32 NeedInsertNum = Num;
	bool bAddSuccess = false;
	if (Item->GetItemIsStackAble())
	{
		for (const TObjectPtr<UItem>& TmpItem : ItemList)
		{
			if (TmpItem->GetItemCfgId() == Item->GetItemCfgId())
			{
				const int32 RemainStackNum = TmpItem->GetRemainStackNum();
				if (RemainStackNum - NeedInsertNum >= 0)
				{
					TmpItem->SetItemNum(TmpItem->GetItemNum() + NeedInsertNum);
					NeedInsertNum = 0;
					bAddSuccess = true;
					break;
				}
				
				TmpItem->SetItemNum(TmpItem->GetItemStackLimit());
				NeedInsertNum -= RemainStackNum;
				bAddSuccess = true;
				if (NeedInsertNum <=0)
				{
					NeedInsertNum = 0;
					break;
				}
			}
		}
		//新增格子插入
		if (NeedInsertNum > 0 && !IsContainerFull())
		{
			Item->SetItemNum(NeedInsertNum);
			ItemList.Add(Item);
			bAddSuccess = true;
		}
	}
	else
	{
		//不可堆叠物品
		for(int32 i = 0; i < Num; i++)
		{
			if (!IsContainerFull())
			{
				NeedInsertNum -= 1;
				ItemList.Add(Item);
				bAddSuccess = true;
			}
		}
	}

	if (!bAddSuccess && NeedInsertNum == Num)
	{
		bAddSuccess = false;
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("AddItem Failed! Num %d"), Num);
	}
	
	return bAddSuccess;
}

bool UItemContainer::RemoveItem(UItem* Item, const int32 Num)
{
	if (Item == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("RemoveItem Item Is NULL! Please Construct Item!"));
		return false;
	}
	
	if (Num <= 0)
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("RemoveItem Num is invalid %d"), Num);
		return false;
	}

	if (const int32 InUse = ItemList.Num(); InUse == 0)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("RemoveItem ItemList is Empty!"));
		return false;
	}

	int32 NeedRemoveNum = Num;
	bool bRemoveSuccess = false;
	for (const TObjectPtr<UItem>& TmpItem : ItemList)
	{
		if (TmpItem->GetItemCfgId() == Item->GetItemCfgId())
		{
			if (TmpItem->GetItemNum() - NeedRemoveNum > 0)
			{
				TmpItem->SetItemNum(TmpItem->GetItemNum() - NeedRemoveNum);
				NeedRemoveNum = 0;
				bRemoveSuccess = true;
				break;
			}
			
			NeedRemoveNum -= TmpItem->GetItemNum();
			ItemList.Remove(TmpItem);
			bRemoveSuccess = true;
			if (NeedRemoveNum <=0)
			{
				NeedRemoveNum = 0;
				break;
			}
		}
	}

	if (NeedRemoveNum > 0)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("RemoveItem ItemNum is Over! Num: %d"), Num);
	}

	return bRemoveSuccess;
}

bool UItemContainer::RemoveItemByIndex(const int32 InIndex)
{
	if (ItemList.Num() > 0  && InIndex >=0 && InIndex <= ItemList.Num() - 1)
	{
		ItemList.RemoveAt(InIndex);
		return true;
	}
	
	NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("RemoveItemByIndex Index is invalid %d"), InIndex);
	return false;
}

bool UItemContainer::SetItemAmount(UItem* Item, const int32 Num)
{
	if (Item == nullptr)
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("SetItemAmount Item Is NULL! Please Construct Item!"));
		return false;
	}
	
	const bool bIsAdded = Num > 0 ;
	bool bSetAmountSuccess = false;
	if (const int32 InUse = ItemList.Num(); InUse == 0)
	{
		if (bIsAdded)
		{
			bSetAmountSuccess = AddItem(Item, Num);
			return bSetAmountSuccess;
		}
		
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("SetItemAmount ItemList is Empty! ItemCfgId:%d ItemInstId:%lld Num:%d"), Item->GetItemCfgId(), Item->GetItemInstId(), Num);
		return false;
	}
	
	int32 NeedChangeNum = Num;
	//已包含修改的物品
	for (const TObjectPtr<UItem>& TmpItem : ItemList)
	{
		if (TmpItem->GetItemCfgId() == Item->GetItemCfgId())
		{
			//增加数量
			const int32 RemainCanStackNum = TmpItem->GetRemainStackNum();
			const int32 CurItemNum = TmpItem->GetItemNum();
			if (bIsAdded)
			{
				if (RemainCanStackNum - NeedChangeNum >= 0)
				{
					TmpItem->SetItemNum(CurItemNum + NeedChangeNum);
					NeedChangeNum = 0;
					bSetAmountSuccess = true;
					break;
				}

				TmpItem->SetItemNum(TmpItem->GetItemStackLimit());
				NeedChangeNum -= RemainCanStackNum;
				bSetAmountSuccess = true;
				if (NeedChangeNum < 0)
				{
					NeedChangeNum = 0;
					break;
				}
			}
			else
			{
				//减少数量
				if (CurItemNum + NeedChangeNum > 0)
				{
					TmpItem->SetItemNum(CurItemNum + NeedChangeNum);
					NeedChangeNum = 0;
					bSetAmountSuccess = true;
					break;
				}

				ItemList.Remove(TmpItem);
				NeedChangeNum += CurItemNum;
				bSetAmountSuccess = true;
				if (NeedChangeNum > 0)
				{
					NeedChangeNum = 0;
					break;
				}
			}
		}
	}
	
	if (NeedChangeNum > 0 && bIsAdded)
	{
		bSetAmountSuccess = AddItem(Item, NeedChangeNum);
	}

	if (NeedChangeNum < 0 && !bIsAdded)
	{
		if (NeedChangeNum == Num)
		{
			bSetAmountSuccess = false;
			NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("SetItemAmount Item is not Exist in ItemList! ItemCfgId:%d ItemInstId:%lld Num:%d"), Item->GetItemCfgId(), Item->GetItemInstId(), Num);
		}
		else
		{
			bSetAmountSuccess = true;
			NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("SetItemAmount Item Amount is not Enough! ItemCfgId:%d ItemInstId:%lld Num:%d"), Item->GetItemCfgId(), Item->GetItemInstId(), Num);
		}
	}
	
	return bSetAmountSuccess;
}

int32 UItemContainer::GetBagID() const
{
	return BagID;
}


int32 UItemContainer::GetContainerID()
{
	if (ItemContainerConfig == nullptr) LoadBagCfgData();
	ItemContainerType = static_cast<EItemContainerType>(ItemContainerConfig->ID);
	return ItemContainerConfig->ID;
}

EItemContainerType UItemContainer::GetContainerType()
{
	if (ItemContainerConfig == nullptr) LoadBagCfgData();
	ItemContainerType = static_cast<EItemContainerType>(ItemContainerConfig->ID);
	return ItemContainerType;
}

FText UItemContainer::GetContainerName()
{
	if (ItemContainerConfig == nullptr) LoadBagCfgData();
	return ItemContainerConfig->Name;
}

int32 UItemContainer::GetContainerColumnNum()
{
	if (ItemContainerConfig == nullptr) LoadBagCfgData();
	return ItemContainerConfig->ColumnNum;
}

int32 UItemContainer::GetContainerCapacity()
{
	if (ItemContainerConfig == nullptr) LoadBagCfgData();
	return ItemContainerConfig->CapacityLimit;
}

void UItemContainer::SetBagID(const int32 InBagId)
{
	BagID = InBagId;
}

int32 UItemContainer::GetItemNumByCfgId(const int32 InCfgId)
{
	if (ItemList.IsEmpty()) return 0 ;
	
	int32 Count = 0;
	for(const TObjectPtr<UItem>& ItemRef : ItemList)
	{
		if(ItemRef->GetItemCfgId() == InCfgId)
		{
			Count += ItemRef->GetItemNum();
		}
	}

	return Count;
}

int32 UItemContainer::GetItemNumByItemDetailType(EItemDetailType ItemDetailType)
{
	if (ItemList.IsEmpty()) return 0 ;
	
	int32 Count = 0;
	for(const TObjectPtr<UItem>& ItemRef : ItemList)
	{
		if(ItemRef->GetItemDetailType() == ItemDetailType)
		{
			Count += ItemRef->GetItemNum();
		}
	}

	return Count;
}

void UItemContainer::LoadBagCfgData()
{
	if (BagID <= 0)
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Invalid BagID: %d"), BagID);
		return ;
	}

	if (ItemContainerConfig != nullptr) return;;
	
	const FName ItemListName("ItemContainer");
	const FDataRegistryId ItemRegistryId(ItemListName, FName(*FString::FromInt(BagID)));
	if (const FTableCfg_ItemContainer* ItemDataPtr = UDataRegistrySubsystem::Get()->GetCachedItem<FTableCfg_ItemContainer>(ItemRegistryId))
	{
		ItemContainerConfig = ItemDataPtr;
		return ;
	}

	// 记录未找到的情况
	NEON_UE_LOG(this, LogNeonBase, Verbose, TEXT("Bag not found with ID: %d"), BagID);
}

void UItemContainer::InitContainerData(const int32 InBagID, TArray<FInventoryItemInfo> InventoryList)
{
	BagID = InBagID;
	ItemContainerType = static_cast<EItemContainerType>(InBagID);
	LoadBagCfgData();

	ItemList.Empty();
	InstID2ItemMap.Empty();
	if (InventoryList.Num() == 0) return;
	
	for (const auto [ItemInstanceID, ItemCfgID, ItemNum, Position, CurDurability, Equipped, CurMaxDurability] : InventoryList)
	{
		TObjectPtr<UItem> Item =NewObject<UItem>();
		Item->InitItem(ItemInstanceID, ItemCfgID, ItemNum, Position, CurDurability, Equipped, CurMaxDurability);
		ItemList.Add(Item);
		InstID2ItemMap.Add(ItemInstanceID, Item);
	}
}




