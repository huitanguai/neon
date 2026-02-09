// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFramework/Pawn.h"
#include "Components/ActorComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "NeonBackpackComponent.generated.h"

class ANeonItemInteract;
class ULyraInventoryItemInstance;
//class ULyraInventoryManagerComponent;
class UBackpackItemEntry;
class ALyraPlayerController;
//struct FLyraInventoryEntry;
//struct FLyraInventoryChangeMessage;
struct FItemData;

// 局内物品带出时的数据结构
USTRUCT(BlueprintType)
struct FDsItemExportData
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	int32 ItemCfgID = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 ItemNum = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 CurDuraitity = 0;
};

UENUM(BlueprintType)
enum class EBattleSettlementMode : uint8
{
	// 无效值
	eNone = 0,

	// 搜打撤
	eSouDaChe = 1, 
};



//背包组件
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))

class UNeonBackpackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonBackpackComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>&) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
public:
	void OnClientReady();

	bool IsCustomLocallyControlled() const;

	UFUNCTION(BlueprintCallable)
	static UNeonBackpackComponent* FindNeonBackpackComponent(const AActor* Actor);

	UFUNCTION(BlueprintCallable)
	ULyraInventoryManagerComponent* GetInventoryManagerComponent();
	
	// 通过配置ID消耗道具(权威端调用)
	UFUNCTION(BlueprintCallable)
	bool ConsumeItemsByConfigID(int32 ItemID, int32 NumToConsume, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 获得总耐久通过道具ID
	UFUNCTION(BlueprintCallable)
	int32 GetTotalDuraitityByItemID(int32 ItemID, EItemSourceType ItemSourceType = EItemSourceType::None);

	// 消耗道具耐久度
	UFUNCTION(BlueprintCallable)
	bool ConsumeItemDuraitity(int32 ItemID, int32 NumToConsume, EItemSourceType ItemSourceType = EItemSourceType::None);
	
	// 背包添加道具后
	void OnAddItem(FLyraInventoryEntry& ItemEntry);

	// 修改道具后
	void OnChangeItem(FLyraInventoryEntry& ItemEntry, int32 Detal);

	// 背包移除道具后
	void OnRemoveItem(FLyraInventoryEntry& ItemEntry);

	// 道具堆叠数量变化后
	void OnChangeItemEntryStackCount(FLyraInventoryEntry& ItemEntry, int32 Detal);

	// 道具位置变化后
	void OnChangeEntrySlotIndex(FLyraInventoryEntry& ItemEntry, int32 OldSlotIndex, int32 NewSlotIndex, 
		EItemSourceType OldItemSourceType, EItemSourceType NewItemSourceType);

	// 脚本层BeginPlay
	UFUNCTION(BlueprintNativeEvent)
	void BeginPlayInAs();

	// 脚本层EndPlay
	UFUNCTION(BlueprintNativeEvent)
	void EndPlayInAs(const EEndPlayReason::Type EndPlayReason);

	// 加入到背包后
	UFUNCTION(BlueprintNativeEvent)
	void OnAddItemEntry(UBackpackItemEntry * BackpackItemEntry);

	// 从背包移除道具后
	UFUNCTION(BlueprintNativeEvent)
	void OnRemoveItemEntry(EItemSourceType SourceType, int32 ItemUID);

	//道具堆叠数量改变
	UFUNCTION(BlueprintNativeEvent)
	void OnChangeStackCount(EItemSourceType SourceType,  int32 ItemUID, int32 Detal);

	// 道具位置变化后
	UFUNCTION(BlueprintNativeEvent)
	void OnChangeSlotIndex(int32 ItemUID, int32 OldSlotIndex, int32 NewSlotIndex, 
		EItemSourceType OldItemSourceType, EItemSourceType NewItemSourceType);

	void AddItemEntryByID(int32 ItemID, int32 Amount, EInventoryChangeReason Reason, 
		TFunction<void(FLyraInventoryEntry&, int32)> AsynFunc,
		EItemSourceType SourceType = EItemSourceType::Type_Bag);

	UFUNCTION(BlueprintCallable)
	void  AddItemEntryByID(int32 ItemID, int32 Amount, EInventoryChangeReason Reason = EInventoryChangeReason::None,
		EItemSourceType SourceType = EItemSourceType::Type_Bag);

	UFUNCTION(BlueprintNativeEvent)
	void  AddItemEntryByIDInAs(int32 ItemID, int32 Amount, EInventoryChangeReason Reason, EItemSourceType SourceType, int64 funcIndex = -1);

	// 服务器将道具加入
	UFUNCTION(BlueprintCallable)
	void AddItemToInventoryByID(int32 ItemID, int32 Amount, int32 PosIndex, EInventoryChangeReason Reason, EItemSourceType ItemSourceType, int64 funcIndex = -1);

	// 服务器设置道具在背包的位置
	UFUNCTION(BlueprintCallable)
	void SetItemEntrySlotIndex(int32 UID, int32 SlotIndex, EItemSourceType ItemSourceType);

	// 增加道具堆叠数量
	UFUNCTION(BlueprintCallable)
	void AddItemEntryStackCount(int32 UID, int32 AddCount, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 移除道具
	UFUNCTION(BlueprintCallable)
	void RemoveItemEntry(int32 UID, EInventoryChangeReason Reason = EInventoryChangeReason::None);

	// 通过道具ID获取总数量
	UFUNCTION(BlueprintCallable)
	int32 GetTotalQuantityByItemID(int32 ItemID, EItemSourceType ItemSourceType = EItemSourceType::Type_Bag);

	UFUNCTION(BlueprintCallable)
	EItemSourceType GetItemSourceTypeByItemUID(int32 ItemUID);

	// 获取道具实例通过UID
	UFUNCTION(BlueprintCallable)
	ULyraInventoryItemInstance* GetItemInstanceByItemUID(int32 ItemUID);

	EItemSourceType GetCorrItemSourceType(int32 ItemID, EItemSourceType InItemSourceType);
	
	UFUNCTION(BlueprintImplementableEvent)
	EItemSourceType GetCorrItemSourceTypeAs(int32 ItemID, EItemSourceType InItemSourceType);

	UFUNCTION(BlueprintCallable)
	bool GetItemSourceTypeAndSlotIndexByItemUID(int32 ItemUID, EItemSourceType &OutSourceType, int32 &OutSlotIndex);

	// 检测是否可以放进背包
	bool CheckCanPutin(int32 ItemID, int32 Amount, EItemSourceType SourceType = EItemSourceType::Type_Bag);

	// 检测是否可以放进背包
	UFUNCTION(BlueprintNativeEvent)
	bool CheckCanPutinAS(int32 ItemID, int32 Amount, EItemSourceType SourceType);
protected:

	FGameplayMessageListenerHandle InventoryStackEventHandle;
	void OnInventoryStackChanged(FGameplayTag Channel, const FLyraInventoryChangeMessage& Payload);

	// 处理道具清单的缓存消息
	void DoInventoryListMessageEventCache();

	//添加道具回调
	void OnBackpackAddItem(const FLyraInventoryEntry& ItemEntry, int32 ItemID);

	//移除道具回调
	void OnBackpackRemoveItem(const FLyraInventoryEntry& ItemEntry, int32 ItemID);

	UFUNCTION(BlueprintCallable)
	void RemoveAddItemEntryFunc(int64 funcIndex);

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	//死亡开始事件
	UFUNCTION()
	void OnDeathStartedEvent(AActor* OwningActor);

	//死亡完成事件
	UFUNCTION()
	void OnDeathFinishedEvent(AActor* OwningActor);

	int64 GeneratorAddItemFuncIndex();
private:

	TWeakObjectPtr<ULyraInventoryManagerComponent> LyraInventoryManagerComponent;

	TMap<int64, TFunction<void(FLyraInventoryEntry&, int32)>> AddItemFuncs;

	int64 AddItemFuncIndexGenerat{ 0 };

#pragma region 药品轮盘
public:
	//获得轮盘选择的药品道具ID
	UFUNCTION(BlueprintCallable)
	int32 GetWheelSelectCureItemID() { return WheelSelectCureItemID; }

	//获得轮盘选择的药品道具UID
	UFUNCTION(BlueprintCallable)
	int32 GetWheelSelectCureItemUID() { return WheelSelectCureItemUID; }

	//设置轮盘选择的药品道具ID
	UFUNCTION(BlueprintCallable)
	void SetWheelSelectCureItemID(int32 value) { WheelSelectCureItemID = value; }

	//设置轮盘选择的药品道具UID
	UFUNCTION(BlueprintCallable)
	void SetWheelSelectCureItemUID(int32 value) { WheelSelectCureItemUID = value; }
protected:
	UPROPERTY(BlueprintReadWrite)
	int32 WheelSelectCureItemID{-1};

	UPROPERTY(BlueprintReadWrite)
	int32 WheelSelectCureItemUID{ -1 };


public:
#pragma endregion

#pragma region 手雷轮盘
public:
	//获得轮盘选择的手雷道具ID
	UFUNCTION(BlueprintCallable)
	int32 GetWheelSelectGrenadeItemID() { return WheelSelectGrenadeItemID; }

	//获得轮盘选择的手雷道具UID
	UFUNCTION(BlueprintCallable)
	int32 GetWheelSelectGrenadeItemUID() { return WheelSelectGrenadeItemUID; }

	//获得轮盘选择的手雷ID
	UFUNCTION(BlueprintCallable)
	int32 GetWheelSelectGrenadeID();

	//设置轮盘选择的手雷道具ID
	UFUNCTION(BlueprintCallable)
	void SetWheelSelectGrenadeItemID(int32 value) { WheelSelectGrenadeItemID = value; }

	//设置轮盘选择的手雷道具UID
	UFUNCTION(BlueprintCallable)
	void SetWheelSelectGrenadeItemUID(int32 value) { WheelSelectGrenadeItemUID = value; }

protected:
	UPROPERTY(BlueprintReadWrite)
	int32 WheelSelectGrenadeItemID{ -1 };

	UPROPERTY(BlueprintReadWrite)
	int32 WheelSelectGrenadeItemUID{ -1 };
public:
#pragma endregion

#pragma region 道具能力
public:
	// 添加道具能力
	UFUNCTION(BlueprintCallable)
	void GrantedItemAbilities(int32 ItemID);

	// 移除道具能力
	UFUNCTION(BlueprintCallable)
	void RemoveItemAbilities();

private:
	FLyraAbilitySet_GrantedHandles ItemGrantedAbilityHandles;

public:
#pragma endregion

#pragma region 道具交互
public:

	UFUNCTION(Client, Reliable, BlueprintCallable)
	void OnInteractAddItem(int32 ItemInstanceIndex, int32 ItemID, int32 Amount);
public:
#pragma endregion

#pragma region 宝箱容器
public:
	//申请打开宝箱容器
	UFUNCTION(Server, Reliable)
	void ApplyOpenBoxContain(uint32 ItemInstanceIndex);

	//申请把宝箱容器的道具放进背包
	UFUNCTION(Server, Reliable)
	void ApplyAddItemToBackpac(uint32 ItemInstanceIndex, int32 BoxIndex, int32 ItemID, int32 Amount, int32 PosIndex = -1, EItemSourceType ItemSourceType = EItemSourceType::Type_Bag);

	UFUNCTION(Client, Reliable, BlueprintCallable)
	void OnAddItemFromBoxContain(int32 ItemInstanceIndex, int32 BoxIndex, int32 ItemID, int32 Amount);
public:
#pragma endregion


#pragma region 统计道具价值
public:
	// 获得初始道具统计列表
	UFUNCTION(BlueprintCallable)
	void GetPrimaryBackpackList(TArray<FDsItemExportData>& BackpackList);
	
	// 获取退出局内时要带出的物品数据列表。
	UFUNCTION(BlueprintCallable)
	TArray<FDsItemExportData> GetAllCarryOutItemsExportData(EBattleSettlementMode eSettlementMode);

	void SetPrimaryBackpackList(int32 ItemID, int32 ItemNum, int32 MaxDurability);
	
	UPROPERTY(Replicated)
	TArray<FDsItemExportData> PrimaryBackpackList;

public:
#pragma endregion


#pragma region 背包死亡掉落
public:

	void DoDeathDrop();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void DoDeathDropAs();
public:
#pragma endregion

};

