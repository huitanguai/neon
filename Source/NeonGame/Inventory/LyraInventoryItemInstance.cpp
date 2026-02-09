// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraInventoryItemInstance.h"

#include "DataRegistryId.h"
#include "DataRegistrySubsystem.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Net/UnrealNetwork.h"
#include "Item/ItemData.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "LyraLogChannels.h"
#include "TableExported/RowStruct/Item_RowStruct.h"
#if UE_WITH_IRIS
#include "Iris/ReplicationSystem/ReplicationFragmentUtil.h"
#endif // UE_WITH_IRIS
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraInventoryItemInstance)

class FLifetimeProperty;

ULyraInventoryItemInstance::ULyraInventoryItemInstance(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ULyraInventoryItemInstance::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, StatTags);
	DOREPLIFETIME(ThisClass, ItemDef);
	DOREPLIFETIME(ThisClass, ItemID);
}

#if UE_WITH_IRIS
void ULyraInventoryItemInstance::RegisterReplicationFragments(UE::Net::FFragmentRegistrationContext& Context, UE::Net::EFragmentRegistrationFlags RegistrationFlags)
{
	using namespace UE::Net;

	// Build descriptors and allocate PropertyReplicationFragments for this object
	FReplicationFragmentUtil::CreateAndRegisterFragmentsForObject(this, Context, RegistrationFlags);
}
#endif // UE_WITH_IRIS

void ULyraInventoryItemInstance::AddStatTagStack(FGameplayTag Tag, int32 StackCount)
{
	StatTags.AddStack(Tag, StackCount);
}

void ULyraInventoryItemInstance::RemoveStatTagStack(FGameplayTag Tag, int32 StackCount)
{
	StatTags.RemoveStack(Tag, StackCount);
}

int32 ULyraInventoryItemInstance::GetStatTagStackCount(FGameplayTag Tag) const
{
	return StatTags.GetStackCount(Tag);
}

bool ULyraInventoryItemInstance::HasStatTag(FGameplayTag Tag) const
{
	return StatTags.ContainsTag(Tag);
}

void ULyraInventoryItemInstance::SetItemDef(TSubclassOf<ULyraInventoryItemDefinition> InDef)
{
	ItemDef = InDef;
}

const ULyraInventoryItemFragment* ULyraInventoryItemInstance::FindFragmentByClass(TSubclassOf<ULyraInventoryItemFragment> FragmentClass) const
{
	if ((ItemDef != nullptr) && (FragmentClass != nullptr))
	{
		return GetDefault<ULyraInventoryItemDefinition>(ItemDef)->FindFragmentByClass(FragmentClass);
	}
	else
	{
		const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(ItemID);
		if (!ItemData || !ItemData->InventoryItemDefinition)
		{
			return nullptr;
		}
		return GetDefault<ULyraInventoryItemDefinition>(ItemData->GetInventoryItemDefinitionClass())->FindFragmentByClass(FragmentClass);
	}
}

const FItemData* ULyraInventoryItemInstance::GetCacheItemData()
{
	if (CacheItemData)
	{
		return CacheItemData;
	}
	if (ItemID <= 0)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryItemInstance::GetCacheItemData Invalid ItemID: %d"), ItemID);
	}
	CacheItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(ItemID);
	return CacheItemData;
}

bool ULyraInventoryItemInstance::GetCacheItemData(FItemData& ItemData)
{
	if (CacheItemData)
	{
		ItemData =  *CacheItemData;
		return true;
	}

	if (ItemID <= 0)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryItemInstance::GetCacheItemData reference Invalid ItemID: %d"), ItemID);
	}
	CacheItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(ItemID);
	if (CacheItemData)
	{
		ItemData = *CacheItemData;
		return true;
	}
	NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("ULyraInventoryItemInstance::GetCacheItemData reference Item not found with ID: %d"), ItemID);
	return false;
}

const FTableCfg_Item* ULyraInventoryItemInstance::GetCacheItemConfig()
{
	if (CacheItemConfig)
	{
		return CacheItemConfig;
	}
	if (ItemID <= 0)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryItemInstance::GetCacheItemConfig Invalid ItemID: %d"), ItemID);
	}
	// 获取数据
	if (const FTableCfg_Item* ItemConfigPtr = UNeonBlueprintFunctionLibrary::GetFItemConfigByItemID(ItemID))
	{
		CacheItemConfig = ItemConfigPtr;
		return CacheItemConfig;
	}
	// 记录未找到的情况
	NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryItemInstance::GetCacheItemConfig Item not found with ID: %d"), ItemID);
	return nullptr;
}

bool ULyraInventoryItemInstance::GetCacheItemConfig(FTableCfg_Item& ItemConfig)
{
	if (CacheItemConfig)
	{
		ItemConfig = *CacheItemConfig;
		return true;
	}

	if (ItemID <= 0)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryItemInstance::GetCacheItemConfig reference Invalid ItemID: %d"), ItemID);
	}
	CacheItemConfig = GetCacheItemConfig();
	if (CacheItemConfig)
	{
		ItemConfig = *CacheItemConfig;
		return true;
	}
	NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("ULyraInventoryItemInstance::GetCacheItemConfig reference Item not found with ID: %d"), ItemID);
	return false;
}

FText ULyraInventoryItemInstance::GetItemName()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return FText();

	return CacheItemConfig->Name;
}

FText ULyraInventoryItemInstance::GetItemBriefDesc()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return FText();

	return CacheItemConfig->BriefDesc;
}

FText ULyraInventoryItemInstance::GetItemDetailedDesc()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return FText();

	return CacheItemConfig->DetailedDesc;
}

EItemType ULyraInventoryItemInstance::GetItemType()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return EItemType::None;

	return CacheItemConfig->ItemType;
}

EItemDetailType ULyraInventoryItemInstance::GetItemDetailType()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return EItemDetailType::None;

	return CacheItemConfig->DetailType;
}

int32 ULyraInventoryItemInstance::GetItemBaseCoinValue()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return 0;

	return CacheItemConfig->BaseCoinValue;
}

EItemQuality ULyraInventoryItemInstance::GetItemQuality()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return EItemQuality::None;

	return CacheItemConfig->Quality;
}

int32 ULyraInventoryItemInstance::GetItemSellPrice()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return 0;

	return CacheItemConfig->sells;
}

EItemGridType ULyraInventoryItemInstance::GetItemGridType()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return EItemGridType::None;

	return CacheItemConfig->GridType;
}

int32 ULyraInventoryItemInstance::GetItemStackLimit()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return 0;

	return CacheItemConfig->StackLimit;
}

int32 ULyraInventoryItemInstance::GetMaxOwnedCount()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return 0;

	return CacheItemConfig->Quantityforsalesss;
}

TMap<FGameplayTag, int32> ULyraInventoryItemInstance::GetItemAllStatTags()
{
	return StatTags.GetAllTagStack();
}

bool ULyraInventoryItemInstance::GetItemIsStackAble()
{
	if (CacheItemConfig == nullptr) GetCacheItemConfig();
	if (CacheItemConfig == nullptr) return false;

	return CacheItemConfig->StackLimit != 1;
}
