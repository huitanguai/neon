// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "Inventory/LyraInventoryItemInstance.h"

#include "LyraInventoryManagerComponent.generated.h"

class ULyraInventoryItemDefinition;
class ULyraInventoryManagerComponent;
class UNeonBackpackComponent;
class UObject;

struct FFrame;
struct FLyraInventoryList;
struct FNetDeltaSerializeInfo;
struct FReplicationFlags;
struct FItemData;
struct FDsItemExportData;

// 定义变更原因类型枚举
UENUM(BlueprintType)
enum class EInventoryChangeReason : uint8
{
	None,
	Initial, //初始添加
	PickUp, //拾取
	Task,  //任务
	ThrowAway, //丢弃
	WeaponReload, //武器重装
	PlayerSwitchBulletLevel, //玩家主动替换弹药等级
	GM, //gm
	DeathDrop,  //死亡掉落
	EvacuationFailDrop,  //撤离失败掉落
	DuraitityEmpty, //耐久度没了
	RemoveToBox, //移入宝箱
};

// 道具来源类型枚举
UENUM(BlueprintType)
enum class EItemSourceType : uint8
{
	None,
	Type_Bag,			//个人背包
	Type_WareHouse,		//仓库
	Type_LightBulletBag,//轻型子弹背包
	Type_HeavyBulletBag,//重型子弹背包
	Type_SharedBag,		//共享背包
};

/** A message when an item is added to the inventory */
USTRUCT(BlueprintType)
struct FLyraInventoryChangeMessage
{
	GENERATED_BODY()

	//@TODO: Tag based names+owning actors for inventories instead of directly exposing the component?
	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	TObjectPtr<UActorComponent> InventoryOwner{ nullptr };

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	TObjectPtr<ULyraInventoryItemInstance> Instance{ nullptr };

	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	int32 NewCount{ 0 };

	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	int32 Delta{ 0 };

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	int32 ReplicationID{ 0 };

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	int32 ItemID{ 0 };

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	EInventoryChangeReason CurChangeReason{ EInventoryChangeReason::None};

	EItemSourceType OldItemSourceType{ EItemSourceType::None };

	EItemSourceType ItemSourceType{ EItemSourceType::None };

	int32 NewSlotIndex{ 0 };

	int32 OldSlotIndex{ 0 };
};

/** A single entry in an inventory */
USTRUCT(BlueprintType)
struct FLyraInventoryEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()

	FLyraInventoryEntry()
	{}

	FString GetDebugString() const;

	// FindByKey/IndexOfByKey
	inline bool operator==(int32 InItemID) const
	{
		return Instance && InItemID>0 && InItemID==Instance->GetItemID();
	}

	ULyraInventoryItemInstance* GetItemInstance() const;

	// 获得物品ID
	const int32 GetItemID();

	EItemSourceType GetItemSourceType() { return ItemSourceType; }

	EItemSourceType GetLastObservedItemSourceType() { return LastObservedItemSourceType; }

	void SetItemSourceType(EItemSourceType Value);

	// 获得道具堆叠数量
	const int32 GetStackCount() const { return StackCount; }

	// 获得道具所在背包位置
	const int32 GetSlotIndex() const { return SlotIndex; }

	// 获得道具上一次所在背包位置
	const int32 GetLastObservedSlotIndex() const { return LastObservedSlotIndex; }

	// 设置道具所在背包位置
	void SetSlotIndex(int32 Value);

	EInventoryChangeReason GetInventoryChangeReason() const { return InventoryChangeReason; }
private:
	friend FLyraInventoryList;
	friend ULyraInventoryManagerComponent;

	UPROPERTY()
	TObjectPtr<ULyraInventoryItemInstance> Instance = nullptr;

	// 道具所在背包位置
	UPROPERTY()
	int32 SlotIndex{-1};

	// 道具堆叠数量
	UPROPERTY()
	int32 StackCount{ 0 };

	//道具所属类型枚举
	UPROPERTY()
	EItemSourceType ItemSourceType{ EItemSourceType::None };

	//改变的原因
	UPROPERTY()
	EInventoryChangeReason InventoryChangeReason{ EInventoryChangeReason::None};

	UPROPERTY(NotReplicated)
	int32 LastObservedCount{ INDEX_NONE };

	UPROPERTY(NotReplicated)
	int32 LastObservedSlotIndex{ INDEX_NONE };

	UPROPERTY(NotReplicated)
	EItemSourceType LastObservedItemSourceType{ EItemSourceType::None };
};

/** List of inventory items */
USTRUCT(BlueprintType)
struct FLyraInventoryList : public FFastArraySerializer
{
	GENERATED_BODY()

	FLyraInventoryList()
		: OwnerComponent(nullptr)
	{
	}

	FLyraInventoryList(UActorComponent* InOwnerComponent)
		: OwnerComponent(InOwnerComponent)
	{
	}

	TArray<ULyraInventoryItemInstance*> GetAllItems() const;

public:
	//~FFastArraySerializer contract
	void PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize);
	void PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize);
	//~End of FFastArraySerializer contract

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FLyraInventoryEntry, FLyraInventoryList>(Entries, DeltaParms, *this);
	}

	ULyraInventoryItemInstance* AddEntry(TSubclassOf<ULyraInventoryItemDefinition> ItemClass, int32 StackCount);
	void AddEntry(ULyraInventoryItemInstance* Instance);

	void RemoveEntry(ULyraInventoryItemInstance* Instance, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	//通过下标增加数量（使用时需要保证下标正确）
	void AddEntryStackCount(int32 index, int32 AddStackCount, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	//通过下标减少数量（使用时需要保证下标正确）
	void SubEntryStackCount(int32 index, int32 SubStackCount, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	//通过下标移除（使用时需要保证下标正确,遍历移除应逆序删除）
	void RemoveEntryByIndex(int32 index, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	//设置所在背包位置（使用时需要保证下标正确）
	void SetEntrySlotIndex(int32 index, int32 SlotIndex, EItemSourceType ItemSourceType = EItemSourceType::None);

	//通过下标获得道具
	ULyraInventoryItemInstance* GetEntryInstance(int32 index);

public:
	/** 通过配置ID添加道具, 默认为允许堆叠 */
	FLyraInventoryEntry& AddEntryByConfigID(int32 ItemID, const FItemData* ItemData, int32 StackCount=1, EInventoryChangeReason Reason = EInventoryChangeReason::None, EItemSourceType ItemSourceType = EItemSourceType::None);

	/*通过配置ID添加道具,查找的（不堆叠的）道具的(最先添加)第一个下标*/
	int32 FindFirstIndexByConfigID(int32 ItemID);

	/*通过配置ID添加道具,查找的（不堆叠的）道具的(最后添加)最后一个下标*/
	int32 FindLastIndexByConfigID(int32 ItemID);

	/*更新搜索映射表*/
	void UpdateUIDMap(int32 ReplicationID, int32 ItemID, int32 Index);

	// UID和数组下标映射表
	// (注意：同样的UID在客户端和服务器对应的Index在批量移除时可能会导致不一致<因为同步时删除的index列表会多次排序原因导致的>，
	// 只要客户端和服务器UID对应各自的index正确即可，不需要保持index一致)
	TMap<int32, int32> UIDToIndexMap;

	TMap<int32, TArray<int32>> ItemIDToUIDListMap;

	// Entries改变的回调
	void OnEntriesChange();

	// 某次同步临时移除index列表
	TArray<int32> TempRemoveIndexList;
private:
	void BroadcastChangeMessage(FLyraInventoryEntry& Entry, int32 OldCount, int32 NewCount);

private:
	friend ULyraInventoryManagerComponent;

private:
	// Replicated list of items
	UPROPERTY()
	TArray<FLyraInventoryEntry> Entries;

	UPROPERTY(NotReplicated)
	TObjectPtr<UActorComponent> OwnerComponent;
};

template<>
struct TStructOpsTypeTraits<FLyraInventoryList> : public TStructOpsTypeTraitsBase2<FLyraInventoryList>
{
	enum { WithNetDeltaSerializer = true };
};


/**
 * Manages an inventory, mount in PlayerState
 */
UCLASS(BlueprintType)
class NEONGAME_API ULyraInventoryManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULyraInventoryManagerComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category=Inventory)
	bool CanAddItemDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef, int32 StackCount = 1);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category=Inventory)
	ULyraInventoryItemInstance* AddItemDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef, int32 StackCount = 1);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category=Inventory)
	void AddItemInstance(ULyraInventoryItemInstance* ItemInstance, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category=Inventory)
	void RemoveItemInstance(ULyraInventoryItemInstance* ItemInstance, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	UFUNCTION(BlueprintCallable, Category=Inventory, BlueprintPure=false)
	TArray<ULyraInventoryItemInstance*> GetAllItems() const;

	UFUNCTION(BlueprintCallable, Category=Inventory, BlueprintPure)
	ULyraInventoryItemInstance* FindFirstItemStackByDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef) const;

	int32 GetTotalItemCountByDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef) const;
	bool ConsumeItemsByDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef, int32 NumToConsume);

	//~UObject interface
	virtual bool ReplicateSubobjects(class UActorChannel* Channel, class FOutBunch* Bunch, FReplicationFlags* RepFlags) override;
	virtual void ReadyForReplication() override;
	//~End of UObject interface

public:
	UFUNCTION(BlueprintCallable, Category = Inventory)
	static ULyraInventoryManagerComponent* FindInventoryManagerComponent(const AActor* Actor);

	// 通过配置ID判断是否可以添加道具
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = Inventory)
	bool CanAddItemByConfigID(int32 ItemID, int32 StackCount = 1);

	// 通过配置ID添加道具 使用场景: 出生被动赋予 + 拾取主动获得
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = Inventory)
	ULyraInventoryItemInstance* AddItemByConfigID(int32 ItemID, int32 StackCount=1, EInventoryChangeReason Reason = EInventoryChangeReason::None,
		EItemSourceType ItemSourceType = EItemSourceType::None);


	// 通过配置ID添加道具带有回调函数 使用场景: 出生被动赋予 + 拾取主动获得
	void AddItemByConfigIDWithFunc(int32 ItemID, int32 StackCount = 1, EInventoryChangeReason Reason = EInventoryChangeReason::None, 
		EItemSourceType ItemSourceType = EItemSourceType::None, TFunction<void(FLyraInventoryEntry&, int32)> AsynFunc = nullptr
		);

	/** 
	 * 玩家出生时被动赋予道具 by ItemID
	 * param:  ItemID 道具ID
	 * param:  StackCount 添加数量
	 * return: ULyraInventoryItemInstance
	 * 注意! 由于数据注册表的异步加载, 该返回值或为空值
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = Inventory)
	ULyraInventoryItemInstance* GiveItemByItemID(int32 ItemID, int32 StackCount=1, EInventoryChangeReason Reason = EInventoryChangeReason::None,
		EItemSourceType SourceType = EItemSourceType::Type_Bag);

	/**
	 * 玩家出生时被动赋予道具 by ItemID
	 * param:  ItemID 道具ID
	 * param:  StackCount 添加数量
	 * param:  AysnFunc 异步回调函数
	*/
	void GiveItemByItemIDWithFunc(int32 ItemID, int32 StackCount, const TFunction<void(ULyraInventoryItemInstance*)>& AsynFunc);

	/** 通过索引移除道具(遍历移除需要逆序)
	 * param:  Index 下标
	 * param:  Reason 变动理由
	*/
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = Inventory)
	void RemoveItemByIndex(int32 Index, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 通过配置ID找到第一个道具
	UFUNCTION(BlueprintCallable, Category = Inventory, BlueprintPure)
	ULyraInventoryItemInstance* FindFirstItemStackByConfigID(int32 ItemID) const;

	// 通过配置ID获取道具总数量
	UFUNCTION(BlueprintCallable, Category = Inventory)
	int32 GetTotalItemCountByConfigID(int32 ItemID, EItemSourceType ItemSourceType = EItemSourceType::None) const;

	// 通过UID增加道具堆叠数量
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = Inventory)
	void AddItemStackCountByUID(int32 ReplicationID, int32 StackCount = 1, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 通过配物品实例增加堆叠数量
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = Inventory)
	void AddItemInstanceStackCount(ULyraInventoryItemInstance* ItemInstance, int32 StackCount = 1);

	// 通过配置ID消耗道具(权威端调用)
	bool ConsumeItemsByConfigID(int32 ItemID, int32 NumToConsume, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 通过配置ID直接移除道具(权威端调用)
	void RemoveItemsByConfigID(int32 ItemID, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 通过UID直接移除道具(权威端调用)
	void RemoveItemByUID(int32 ReplicationID, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	//通过复制ID获得物品实例（Map搜索， 效率高）
	ULyraInventoryItemInstance* GetItemInstanceByReplicationID(int32 ReplicationID);

	UFUNCTION(BlueprintCallable, Category = Inventory)
	ULyraInventoryItemInstance* K2_GetItemInstanceByReplicationID(int32 ReplicationID);

	// 通过复制ID获得仓库物品项目
	FLyraInventoryEntry& GetItemEntryByReplicationID(int32 ReplicationID, bool &bResult);

	// 设置道具在所在的背包里的位置(权威端调用)
	void SetItemEntrySlotIndex(int32 ReplicationID, int32 SlotIndex, EItemSourceType ItemSourceType = EItemSourceType::None);

	// 处理增加道具后
	void OnAddItemEntry(const FLyraInventoryEntry& Entry, int32 AddStackCount, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 处理移除道具实例前的收尾工作
	void OnPreRemoveItemInstance(const FLyraInventoryEntry& Entry,EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 处理道具堆叠后
	void OnEntryStackCountChange(FLyraInventoryEntry& Entry, int32 AddStackCount, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 处理道具位置改变后
	void OnEntrySlotIndexChange(FLyraInventoryEntry& Entry, int32 OldSlotIndex, int32 NewSlotIndex, 
		EItemSourceType OldItemSourceType, EItemSourceType NewItemSourceType);

	void GetItemUIDsByConfigID(int32 ItemID, TArray<int32> &OutList, EItemSourceType ItemSourceType = EItemSourceType::None);

	// 判断是否需要缓存处理道具消息事件
	void ClientCacheDoInventoryListMessageEvent(FLyraInventoryChangeMessage &Message);

	// 获得缓存处理道具消息事件
	TArray<FLyraInventoryChangeMessage>& GetInventoryChangeMessageCache();

	// 清空缓存处理道具消息事件
	void ClearInventoryChangeMessageCache();

	UFUNCTION()
	void OnRep_InventoryList();

	//获取背包组件
	UNeonBackpackComponent* GetBackpackComponent();

	void SetAllEntryItemExportData(TArray<FDsItemExportData> & DsItemExportDatas);
private:
	void NotifyBackpackAddItem(int32 ReplicationID);
	void NotifyBackpackRemoveItem(int32 ReplicationID);

	/** 数据加载 for AddItem */
	ULyraInventoryItemInstance* HandleItemDataLoadedForAddItem(const FItemData* ItemData, int32 ItemID, int32 StackCount, 
		EInventoryChangeReason Reason = EInventoryChangeReason::None, EItemSourceType ItemSourceType = EItemSourceType::None,
		TFunction<void(FLyraInventoryEntry&, int32)> AsynFunc = nullptr);

	/** 赋予道具内部处理函数 */
	void GiveItemByItemIDInner(int32 ItemID, int32 StackCount, const FItemData* ItemData, const TFunction<void(ULyraInventoryItemInstance*)>& AsynFunc);

	void ServerBroadcastChangeMessage(const FLyraInventoryEntry& Entry, int32 OldCount, int32 NewCount);
private:
	UPROPERTY(ReplicatedUsing = OnRep_InventoryList)
	FLyraInventoryList InventoryList;

	//用来缓存客户端消息事件
	TArray<FLyraInventoryChangeMessage> ClientCacheInventoryChangeMessages;

	// 背包组件
	TWeakObjectPtr<UNeonBackpackComponent> NeonBackpackComponent;

	FLyraInventoryEntry EmptyInventoryEntry;
};
