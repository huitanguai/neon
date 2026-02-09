// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Item/Item.h"
#include "TableExported/RowStruct/ItemContainer_RowStruct.h"
#include "UObject/Object.h"
#include "ItemContainer.generated.h"

class UInventoryItemInfoObject;

USTRUCT(BlueprintType)
struct NEONGAME_API FInventoryItemInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int64 ItemInstanceID {0};

	UPROPERTY(BlueprintReadWrite)
	int32 ItemCfgID {0};

	UPROPERTY(BlueprintReadWrite)
	int32 ItemNum {0};

	UPROPERTY(BlueprintReadWrite)
	int32 Position {0};

	UPROPERTY(BlueprintReadWrite)
	int32 CurDurability {0};

	UPROPERTY(BlueprintReadWrite)
	bool Equipped  {false};
	
	UPROPERTY(BlueprintReadWrite)
	int32 CurMaxDurability {0};
};

/**
 * 
 */
UCLASS(Blueprintable)
class NEONGAME_API UItemContainer : public UObject
{
	GENERATED_BODY()

	virtual void BeginPlay();
	virtual void EndPlay();
public:
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	bool IsContainerFull();
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	bool AddItem(UItem* Item, int32 Num);//新增物品
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	bool RemoveItem(UItem* Item, int32 Num);//移除物品
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	bool RemoveItemByIndex(int32 InIndex);
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	bool SetItemAmount(UItem* Item, int32 Num);//修改已有物品数量
	
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	int32 GetBagID() const;
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	int32 GetContainerID();
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	EItemContainerType GetContainerType();
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	FText GetContainerName();
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	int32 GetContainerColumnNum();
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	int32 GetContainerCapacity();
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	void SetBagID(int32 InBagId);
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	int32 GetItemNumByCfgId(int32 InCfgId);
	UFUNCTION(BlueprintCallable, Category = "ItemBag")
	int32 GetItemNumByItemDetailType(EItemDetailType ItemDetailType);
	
	UPROPERTY(BlueprintReadWrite)
	TArray<TObjectPtr<UItem>> ItemList;

	UPROPERTY(BlueprintReadWrite)
	TMap<int64, TObjectPtr<UItem>> InstID2ItemMap;
protected:
	UPROPERTY(Transient, BlueprintReadWrite, meta=(AllowPrivateAccess=true))
	int32 BagID;
	UPROPERTY(Transient, BlueprintReadWrite, meta=(AllowPrivateAccess=true))
	EItemContainerType ItemContainerType;
private:
	//背包配置
	const FTableCfg_ItemContainer* ItemContainerConfig = nullptr;

	void LoadBagCfgData();

public:
	UFUNCTION(BlueprintCallable)
	void InitContainerData(int32 InBagID, TArray<FInventoryItemInfo> InventoryList);
};
