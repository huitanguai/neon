// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "Inventory/LyraInventoryManagerComponent.h"
#include "TableExported/Common/TableCfgEnumDefine.h"
#include "BackpackItemEntry.generated.h"

class ULyraInventoryItemInstance;
class UNeonBackpackComponent;

struct FItemData;
struct FTableCfg_Item;

UCLASS(Blueprintable)
class UBackpackItemEntry : public UObject
{
	GENERATED_BODY()

	
public:
	UBackpackItemEntry(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());


	// 获取道具对应的物品实例
	UFUNCTION(BlueprintCallable)
	int32 GetUID() { return	UID; }

	void SetUID(int32 value) { UID = value; }

	UFUNCTION(BlueprintCallable)
	int32 GetItemID();

	// 获取堆叠层数
	UFUNCTION(BlueprintCallable)
	int32 GetEntryStackCount();
	
	// 获取道具拥有的数量
	UFUNCTION(BlueprintCallable)
	int32 GetItemNumOwned() const { return ItemNumOwned; }

	// 获取道具所属背包类型
	UFUNCTION(BlueprintCallable)
	EItemSourceType GetEntryItemSourceType();

	// 设置道具所属背包类型
	UFUNCTION(BlueprintCallable)
	void SetEntryItemSourceType(EItemSourceType Value);

	// 获取道具之前所在背包类型
	UFUNCTION(BlueprintCallable)
	EItemSourceType GetEntryItemLastSourceType();

	// 获得最后一次改变的原因
	UFUNCTION(BlueprintCallable)
	EInventoryChangeReason GetEntryInventoryChangeReason();

	// 获取道具所在背包位置
	UFUNCTION(BlueprintCallable)
	int32 GetEntryItemSlotIndex();

	// 设置道具所在背包位置
	UFUNCTION(BlueprintCallable)
	void SetEntryItemSlotIndex(int32 SlotIndex);

	// 获取道具之前所在背包位置
	UFUNCTION(BlueprintCallable)
	int32 GetEntryItemLastSlotIndex();

	UFUNCTION(BlueprintCallable)
	int32 GetEntryItemSellPrice();

	//获得物品耐久度
	UFUNCTION(BlueprintCallable)
	int32 GetDuraitity();

	//设置物品耐久度
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void SetDuraitity(int32 Value);

	// 获取道具对应的物品实例
	UFUNCTION(BlueprintCallable)
	ULyraInventoryItemInstance* GetEntryItemInstance();


	void SetInventoryEntry(FLyraInventoryEntry* Value);

	TWeakObjectPtr<UNeonBackpackComponent> NeonBackpackComponent;

	inline void UpdateInventoryEntry();


	//设置物品ID
	UFUNCTION(BlueprintCallable)
	void SetItemID(int32 Value);

	//设置这个配置的道具数量
	UFUNCTION(BlueprintCallable)
	void SetItemNum(int32 Value);
	
	//设置这个配置的道具拥有的数量
	UFUNCTION(BlueprintCallable)
	void SetItemNumOwned(int32 Value);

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

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	FName GetItemSmallIcon();//物品小图标

	/// 剪影图标
	/// 1、局内右侧播报
	///	2、中间HUD图标
	///	3、场景中拾取图标
	///	4、轮盘边上的图标
	UFUNCTION(BlueprintCallable, Category = "Item Info")
	FName GetSilhouetteIcon();//剪影图标

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	int32 GetDeathDropPercent(); //物品死亡掉落概率百分比

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	bool GetIsEvacuationFailDrop(); //物品是否撤离掉落

	//单个物品重量
	UFUNCTION(BlueprintCallable, Category = "Item Info")
	int32 GetWeight(); 

	//这个格子物品重量
	UFUNCTION(BlueprintCallable)
	int32 GetEntryItemWeight(); 

private:
	FLyraInventoryEntry* InventoryEntry{ nullptr };

	int32 UID{ 0 };

	void LoadConfigData();

//--------------------配置结构相关-------------------------


	bool IsConfigObject{ false };

	// 道具局内配置表缓存指针
	const FItemData* CacheItemData{ nullptr };

	// 道具局外配置表缓存指针
	const FTableCfg_Item* CacheItemConfig{ nullptr };


	int32 ItemID{ -1 };

	int32 ItemNum{ 0 };
	
	int32 ItemNumOwned { 0 }; 
};