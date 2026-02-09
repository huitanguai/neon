// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TableExported/Common/TableCfgEnumDefine.h"
#include "UObject/Object.h"
#include "Item.generated.h"

struct FTableCfg_Item;
/**
 * 
 */
UCLASS(Blueprintable)
class NEONGAME_API UItem : public UObject
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable)
	void InitItem(int64 InItemInstId, int32 InItemCfgID, int32 InitNum, int32 Position, int32 InCurDurability, bool InEquipped, int32 InCurMaxDurability);
	UFUNCTION(BlueprintCallable, Category="Item Info")
	FTableCfg_Item GetItemConfig();
	UFUNCTION(BlueprintCallable, Category="Item Info")
	FText GetItemName();//物品名
	UFUNCTION(BlueprintCallable, Category="Item Info")
	FText GetItemBriefDesc();//物品简要信息
	UFUNCTION(BlueprintCallable, Category="Item Info")
	FText GetItemDetailedDesc();//物品详情信息
	UFUNCTION(BlueprintCallable, Category="Item Info") 
	EItemType GetItemType(); //物品大类型
	UFUNCTION(BlueprintCallable, Category="Item Info") 
	EItemDetailType GetItemDetailType(); //物品小类型
	UFUNCTION(BlueprintCallable, Category="Item Info")
	FName GetItemSmallIcon();//物品小图标
	UFUNCTION(BlueprintCallable, Category="Item Info")
	FName GetItemLargetIcon();//物品大图标
	UFUNCTION(BlueprintCallable, Category="Item Info")
	int32 GetItemBaseCoinValue();//基础币值
	UFUNCTION(BlueprintCallable, Category="Item Info")
	EItemQuality GetItemQuality(); //物品品质
	UFUNCTION(BlueprintCallable, Category="Item Info")
	EItemGridType GetItemGridType() ; //物品占格子类型
	UFUNCTION(BlueprintCallable, Category="Item Info")
	int32 GetItemStackLimit(); //物品最大堆叠数量
	UFUNCTION(BlueprintCallable, Category="Item Info")
	bool GetCanPutInWareHouse();//物品是否进仓库
	UFUNCTION(BlueprintCallable, Category="Item Info")
	int32 GetItemSellPrice();//物品卖出价格
	UFUNCTION(BlueprintCallable, Category="Item Info")
	int32 GetMaxOwnedCount();//最大拥有数量
	
	UFUNCTION(BlueprintCallable, Category="Item Info")
	int32 GetRemainStackNum();
	UFUNCTION(BlueprintCallable, Category="Item Info")
	bool GetItemIsStackAble();
	UFUNCTION(BlueprintCallable, Category="Item Info")
	int32 GetItemNum() const {return ItemNum;}
	UFUNCTION(BlueprintCallable, Category="Item Info")
	int32 GetItemPos() const {return ItemPos;}
	UFUNCTION(BlueprintCallable, Category="Item Info")
	int64 GetItemInstId() const {return ItemInstId;}
	UFUNCTION(BlueprintCallable, Category="Item Info")
	int32 GetItemCfgId() const {return ItemCfgId;}

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	int32 GetCurDurability() const { return CurDurability; }
	
	UFUNCTION(BlueprintCallable, Category = "Item Info")
	int32 GetCurMaxDurability() const { return CurMaxDurability; }

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	int32 GetMaxDurability();

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	float GetCurDurabilityRatio();

	UFUNCTION(BlueprintCallable, Category = "Item Info")
	bool GetIsEquipped() const { return Equipped; };
protected:
	UPROPERTY(Transient, BlueprintReadOnly, meta=(AllowPrivateAccess=true))
	int32 ItemCfgId = 0;
	
	UPROPERTY(Transient, BlueprintReadOnly,BlueprintGetter=GetItemInstId, meta=(AllowPrivateAccess=true))
	int64 ItemInstId = 0;

	UPROPERTY(BlueprintReadWrite, meta=(AllowPrivateAccess=true))
	int32 ItemNum = 0;

	UPROPERTY(BlueprintReadWrite, meta=(AllowPrivateAccess=true))
	int32 ItemPos = 0;

	// 当前耐久度
	UPROPERTY(BlueprintReadOnly, BlueprintGetter = GetCurDurability, meta = (AllowPrivateAccess = true))
	int32 CurDurability = 0;
	
	// 当前最大耐久度(动态改变)
	UPROPERTY(BlueprintReadOnly, BlueprintGetter = GetCurMaxDurability, meta = (AllowPrivateAccess = true))
	int32 CurMaxDurability = 0;

	UPROPERTY(BlueprintReadOnly, BlueprintGetter=GetIsEquipped, meta = (AllowPrivateAccess = true))
	bool Equipped = false;
private:
	//物品静态数据
	const FTableCfg_Item* ItemConfig = nullptr; 

	bool LoadItemCfgData();

	UFUNCTION()
	void SetItemNum(int32 InItemNum);
	
	friend class UItemContainer;
};
