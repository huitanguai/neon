// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "System/GameplayTagStack.h"
#include "Templates/SubclassOf.h"
#include "TableExported/Common/TableCfgEnumDefine.h"
#include "LyraInventoryItemInstance.generated.h"

class FLifetimeProperty;

class ULyraInventoryItemDefinition;
class ULyraInventoryItemFragment;
struct FFrame;
struct FGameplayTag;
struct FItemData;
struct FTableCfg_Item;

/**
 * ULyraInventoryItemInstance
 */
UCLASS(BlueprintType)
class ULyraInventoryItemInstance : public UObject
{
	GENERATED_BODY()

public:
	ULyraInventoryItemInstance(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~UObject interface
	virtual bool IsSupportedForNetworking() const override { return true; }
	//~End of UObject interface

	// Adds a specified number of stacks to the tag (does nothing if StackCount is below 1)
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category=Inventory)
	void AddStatTagStack(FGameplayTag Tag, int32 StackCount);

	// Removes a specified number of stacks from the tag (does nothing if StackCount is below 1)
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category= Inventory)
	void RemoveStatTagStack(FGameplayTag Tag, int32 StackCount);

	// Returns the stack count of the specified tag (or 0 if the tag is not present)
	UFUNCTION(BlueprintCallable, Category=Inventory)
	int32 GetStatTagStackCount(FGameplayTag Tag) const;

	// Returns true if there is at least one stack of the specified tag
	UFUNCTION(BlueprintCallable, Category=Inventory)
	bool HasStatTag(FGameplayTag Tag) const;

	// 获得道具属性定义
	TSubclassOf<ULyraInventoryItemDefinition> GetItemDef() const
	{
		return ItemDef;
	}

	// 设置道具属性定义
	void SetItemDef(TSubclassOf<ULyraInventoryItemDefinition> InDef);

	UFUNCTION(BlueprintCallable, BlueprintPure=false, meta=(DeterminesOutputType=FragmentClass))
	const ULyraInventoryItemFragment* FindFragmentByClass(TSubclassOf<ULyraInventoryItemFragment> FragmentClass) const;

	template <typename ResultClass>
	const ResultClass* FindFragmentByClass() const
	{
		return (ResultClass*)FindFragmentByClass(ResultClass::StaticClass());
	}

	//获得物品ID
	UFUNCTION(BlueprintCallable)
	int32 GetItemID() { return ItemID; }

	//设置物品ID
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void SetItemID(int32 Value) { ItemID = Value; }

	//获得物品耐久度
	UFUNCTION(BlueprintCallable)
	int32 GetDuraitity() { return Duraitity; }
	
	//设置物品耐久度
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void SetDuraitity(int32 Value) { Duraitity = Value; }

	// 获取道具局内配置表缓存指针
	const FItemData* GetCacheItemData();

	// 获取道具局内配置表缓存引用
	UFUNCTION(BlueprintCallable)
	bool GetCacheItemData(FItemData& ItemData);

	// 获取道具局外配置表缓存指针
	const FTableCfg_Item* GetCacheItemConfig();

	// 获取道具局外配置表缓存引用
	UFUNCTION(BlueprintCallable)
	bool GetCacheItemConfig(FTableCfg_Item& ItemConfig);

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	FText GetItemName();//物品名

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	FText GetItemBriefDesc();//物品简要信息

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	FText GetItemDetailedDesc();//物品详情信息

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	EItemType GetItemType(); //物品大类型

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	EItemDetailType GetItemDetailType(); //物品小类型
	
	UFUNCTION(BlueprintCallable, Category = "Item Info")
	int32 GetItemBaseCoinValue();//基础币值

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	EItemQuality GetItemQuality(); //物品品质

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	int32 GetItemSellPrice();//物品卖出价格

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	EItemGridType GetItemGridType(); //物品占格子类型

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	bool GetItemIsStackAble(); //物品是否可堆叠

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	int32 GetItemStackLimit(); //物品最大堆叠数量

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	int32 GetMaxOwnedCount();//最大拥有数量

	TMap<FGameplayTag, int32> GetItemAllStatTags();
private:
#if UE_WITH_IRIS
	/** Register all replication fragments */
	virtual void RegisterReplicationFragments(UE::Net::FFragmentRegistrationContext& Context, UE::Net::EFragmentRegistrationFlags RegistrationFlags) override;
#endif // UE_WITH_IRIS
	
	friend struct FLyraInventoryList;

private:
	UPROPERTY(Replicated)
	FGameplayTagStackContainer StatTags;

	// 物品定义配置
	UPROPERTY(Replicated)
	TSubclassOf<ULyraInventoryItemDefinition> ItemDef;

	//物品ID
	UPROPERTY(Replicated)
	int32 ItemID{ 0 };

	//耐久度
	UPROPERTY(Replicated)
	int32 Duraitity{ 0 };

	// 道具局内配置表缓存指针
	const FItemData* CacheItemData{ nullptr };

	// 道具局外配置表缓存指针
	const FTableCfg_Item* CacheItemConfig{ nullptr };
};
