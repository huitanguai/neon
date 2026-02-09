// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "NeonEquipmentBaseBarComponent.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "Components/PawnComponent.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "Weapons/NeonWeaponDefine.h"
#include "LyraEquipmentManagerComponent.generated.h"


class ANeonCharacterBase;
class ALyraCharacter;
class ULyraWeaponInstance;
class UNeonEquipmentBaseBarComponent;
class UActorComponent;
class ULyraAbilitySystemComponent;
class ULyraEquipmentDefinition;
class UInventoryFragment_SkillItem;
class ULyraEquipmentInstance;
class ULyraEquipmentManagerComponent;
class ULyraInventoryItemInstance;
class UObject;
struct FFrame;
struct FLyraEquipmentList;
struct FNetDeltaSerializeInfo;
struct FReplicationFlags;

DECLARE_LOG_CATEGORY_EXTERN(NeonEquipmentLog, Log, All);


DECLARE_DELEGATE(FOnEquipmentSwitch)


#pragma region Instance全同步----for瞬切
//装备信息
USTRUCT(BlueprintType)
struct FNeonEquipmentDataInfo
{
	GENERATED_BODY()

	// 装备实例
	UPROPERTY()
	TObjectPtr<ULyraEquipmentInstance> Instance = nullptr;

	//属于哪个Bar
	UPROPERTY()
	TObjectPtr<UNeonEquipmentBaseBarComponent> OwnerBarComponent = nullptr;

	//Bar的槽位
	UPROPERTY()
	int32 OwnBarIndex = 0;

	//能力handle
	UPROPERTY()
	FLyraAbilitySet_GrantedHandles GrantedHandles;

	UPROPERTY()
	int32 HandlesCount = 0;;

	//当前是否激活
	UPROPERTY()
	bool bIsActive = false;

	//当前切枪表现的时候是否需要瞬切到老装备上背
	UPROPERTY()
	bool bForceChangeOldToBack = false;

	//是否有ShowActor
	UPROPERTY()
	bool bIsHaveShowActor = false;

	//挂载信息
	UPROPERTY()
	FLyraEquipmentActorToSpawn SpawnActorInfo;

	bool SetAllGABarAcitve(ULyraAbilitySystemComponent* ASC,bool bActive);

	bool operator==(const FNeonEquipmentDataInfo& Other) const;
};
#pragma endregion

// 装备压栈来源
UENUM(BlueprintType)
enum class ENeonEquipmentStackSource : uint8
{
	None,
	QuickBar,
	SkillBar,
	ItemBar,
	ProjectileBar,
};

// 装备清空栈来源
UENUM(BlueprintType)
enum class ENeonEquipmentClearStackSource : uint8
{
	EndPlay,
	Death,
	QuickBarTemp,
};

// 装备压栈ID
UENUM(BlueprintType)
enum class ENeonEquipmentStackID : uint8
{
	MainHand, //主手
};

// 装备栈条目
USTRUCT(BlueprintType)
struct FNeonEquipmentStackEntry
{
	GENERATED_BODY()

	// 装备实例
	UPROPERTY()
	TObjectPtr<ULyraEquipmentInstance> Instance = nullptr;

	// 关联的物品实例
	UPROPERTY()
	TObjectPtr<ULyraInventoryItemInstance> ItemInstance = nullptr;

	// 装备来源
	UPROPERTY()
	ENeonEquipmentStackSource Source = ENeonEquipmentStackSource::None;

	UPROPERTY()
	TWeakObjectPtr<UNeonEquipmentBaseBarComponent> EquipBarComponent;

	UPROPERTY()
	int32 BarActiveSlotIndex = -1;

	FString GetDebugString() const;

	bool operator==(const FNeonEquipmentStackEntry& Other) const;

	bool operator!=(const FNeonEquipmentStackEntry& Other) const;
};


//装备栈
USTRUCT(BlueprintType)
struct FNeonEquipmentStack
{
	GENERATED_BODY()

	FNeonEquipmentStack()
		: OwnerComponent(nullptr)
	{
	}

	FNeonEquipmentStack(ULyraEquipmentManagerComponent* InOwnerComponent)
		: OwnerComponent(InOwnerComponent)
	{
	}

	// 装备栈数组
	UPROPERTY()
	TArray<FNeonEquipmentStackEntry> Stack;

	ENeonEquipmentStackID StackID = ENeonEquipmentStackID::MainHand;

	// 压入新装备
	ULyraEquipmentInstance* PushEquipment(
		ENeonEquipmentStackSource Source,
		UNeonEquipmentBaseBarComponent* EquipBarComponent,
		int32 BarActiveSlotIndex,
		ULyraInventoryItemInstance* ItemInst,
		ULyraEquipmentInstance* EquipInstance);

	// 弹出指定来源的装备
	void PopEquipment(ENeonEquipmentStackSource Source);

	void UnequipSingleEntryItem(FNeonEquipmentStackEntry& Entry);

	ULyraEquipmentInstance* EquipSingleEntryItem(FNeonEquipmentStackEntry& Entry);

	// 获取当前激活的装备
	ULyraEquipmentInstance* GetActiveEquipment() const;

	// 获取当前激活的装备来源
	ENeonEquipmentStackSource GetActiveSource() const;

	//获得栈顶的拷贝
	FNeonEquipmentStackEntry GetTopEntryCopy() const;
	
	// 清空栈
	void Clear(ENeonEquipmentClearStackSource ClearStackSource);
private:
	UPROPERTY(NotReplicated)
	TObjectPtr<ULyraEquipmentManagerComponent> OwnerComponent;

	UPROPERTY(NotReplicated)
	int32 MaxStackSize = 10;

	UPROPERTY(NotReplicated)
	TArray<int32> ClientSyncKeyArray;

	ULyraAbilitySystemComponent* GetAbilitySystemComponent() const;
};

// 装备栈变化委托
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnEquipmentStackChanged, ENeonEquipmentStackID /*StackId*/,
                                     ENeonEquipmentStackSource /*ActiveSource*/);


/** A single piece of applied equipment */
USTRUCT(BlueprintType)
struct FLyraAppliedEquipmentEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()

	FLyraAppliedEquipmentEntry()
	{
	}

	FString GetDebugString() const;

private:
	friend FLyraEquipmentList;
	friend ULyraEquipmentManagerComponent;

	// The equipment class that got equipped
	UPROPERTY()
	TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition;

	UPROPERTY()
	TObjectPtr<ULyraEquipmentInstance> Instance = nullptr;

	// Authority-only list of granted handles
	UPROPERTY(NotReplicated)
	FLyraAbilitySet_GrantedHandles GrantedHandles;
};

/** List of applied equipment */
USTRUCT(BlueprintType)
struct FLyraEquipmentList : public FFastArraySerializer
{
	GENERATED_BODY()

	FLyraEquipmentList()
		: OwnerComponent(nullptr)
	{
	}

	FLyraEquipmentList(UActorComponent* InOwnerComponent)
		: OwnerComponent(InOwnerComponent)
	{
	}

public:
	//~FFastArraySerializer contract
	void PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize);
	void PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize);
	//~End of FFastArraySerializer contract

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FLyraAppliedEquipmentEntry, FLyraEquipmentList>(
			Entries, DeltaParms, *this);
	}

	/** 
	  * 添加道具实例
	  * bGrantAbility: 是否赋予GA 
	 */
	ULyraEquipmentInstance* AddEntry(TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition,
	                                 bool bGrantAbility = true);

	void RemoveEntry(ULyraEquipmentInstance* Instance);

	void AddEntryOnlyForReplicate(TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition,
	                              ULyraEquipmentInstance* Instance);

private:
	ULyraAbilitySystemComponent* GetAbilitySystemComponent() const;

	friend ULyraEquipmentManagerComponent;

private:
	// Replicated list of equipment entries
	UPROPERTY()
	TArray<FLyraAppliedEquipmentEntry> Entries;

	UPROPERTY(NotReplicated)
	TObjectPtr<UActorComponent> OwnerComponent;
};

template <>
struct TStructOpsTypeTraits<FLyraEquipmentList> : public TStructOpsTypeTraitsBase2<FLyraEquipmentList>
{
	enum { WithNetDeltaSerializer = true };
};


/**
 * Manages equipment applied to a pawn
 */
UCLASS(BlueprintType)
class NEONGAME_API ULyraEquipmentManagerComponent : public UPawnComponent
{
	GENERATED_BODY()

public:
	ULyraEquipmentManagerComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintPure)
	static ULyraEquipmentManagerComponent* FindEquipmentManagerComp(const AActor* Character) { return Character ? Character->FindComponentByClass<ULyraEquipmentManagerComponent>() : nullptr; };
	
	//~UObject interface
	virtual bool ReplicateSubobjects(class UActorChannel* Channel, class FOutBunch* Bunch,
	                                 FReplicationFlags* RepFlags) override;
	//~End of UObject interface

	//~UActorComponent interface
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void InitializeComponent() override;
	virtual void UninitializeComponent() override;
	virtual void ReadyForReplication() override;
	
	//~End of UActorComponent interface
	/** Returns the first equipped instance of a given type, or nullptr if none are found */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	ULyraEquipmentInstance* GetFirstInstanceOfType(TSubclassOf<ULyraEquipmentInstance> InstanceType);

	/** Returns all equipped instances of a given type, or an empty array if none are found */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	TArray<ULyraEquipmentInstance*> GetEquipmentInstancesOfType(TSubclassOf<ULyraEquipmentInstance> InstanceType) const;

	template <typename T>
	T* GetFirstInstanceOfType()
	{
		return (T*)GetFirstInstanceOfType(T::StaticClass());
	}
#pragma region 装备栈

public:
	FOnEquipmentStackChanged OnEquipmentStackChanged;
	
	UFUNCTION(BlueprintNativeEvent)
	ULyraEquipmentInstance* Client_PushEquipment(
		ENeonEquipmentStackID StackId,
		ENeonEquipmentStackSource Source,
		UNeonEquipmentBaseBarComponent* EquipBarComponent,
		int32 BarActiveSlotIndex,
		ULyraInventoryItemInstance* ItemInst,
		ULyraEquipmentInstance* EquipmentInstance,
		bool ForceChangeOldToBack = false);

	// Bot切换装备
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	ULyraEquipmentInstance* BotPushEquipment(
		ENeonEquipmentStackID StackId,
		ENeonEquipmentStackSource Source,
		UNeonEquipmentBaseBarComponent* EquipBarComponent,
		int32 BarActiveSlotIndex,
		ULyraInventoryItemInstance* ItemInst,
		ULyraEquipmentInstance* EquipmentInstance);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	ULyraEquipmentInstance* AIPushEquipment(
		ENeonEquipmentStackID StackId,
		ENeonEquipmentStackSource Source,
		UNeonEquipmentBaseBarComponent* EquipBarComponent,
		int32 BarActiveSlotIndex,
		ULyraInventoryItemInstance* ItemInst,
		ULyraEquipmentInstance* EquipmentInstance);
	
protected:
	//外部别直接调用 使用可咨询:xuliuyun
	UFUNCTION(Server, Reliable)
	void ClientToServer_PushEquipment(
		ENeonEquipmentStackID StackId,
		ENeonEquipmentStackSource Source,
		UNeonEquipmentBaseBarComponent* EquipBarComponent,
		int32 BarActiveSlotIndex,
		ULyraInventoryItemInstance* ItemInst,
		ULyraEquipmentInstance* EquipmentInstance,
		bool ForceChangeOldToBack = false);

	//常规不推荐使用 使用可咨询:xuliuyun
	UFUNCTION(Client, Reliable)
	void ServerToClient_PushEquipment(
		ENeonEquipmentStackID StackId,
		ENeonEquipmentStackSource Source,
		UNeonEquipmentBaseBarComponent* EquipBarComponent,
		int32 BarActiveSlotIndex,
		ULyraInventoryItemInstance* ItemInst,
		ULyraEquipmentInstance* EquipmentInstance);

	//服务器别直接调用 使用可咨询:xuliuyun
	// 装备指定位置的装备
	UFUNCTION()
	ULyraEquipmentInstance* PushEquipment(
		ENeonEquipmentStackID StackId,
		ENeonEquipmentStackSource Source,
		UNeonEquipmentBaseBarComponent* EquipBarComponent,
		int32 BarActiveSlotIndex,
		ULyraInventoryItemInstance* ItemInst,
		ULyraEquipmentInstance* EquipmentInstance,
		bool ForceChangeOldToBack = false);

	UFUNCTION(BlueprintNativeEvent)
	void ContinuePopUntilGetAValidInstance(ENeonEquipmentStackID StackID);
public:
	// 卸下指定位置和来源的装备
	UFUNCTION(BlueprintNativeEvent)
	void Client_PopEquipment(ENeonEquipmentStackID StackId, ENeonEquipmentStackSource Source,bool bNeedCheckValid = true,bool ForceChangeOldToBack = false);
	
protected:
	//外部别直接调用 使用可咨询:xuliuyun
	UFUNCTION(Server,Reliable)
	void ClientToServer_PopEquipment(ENeonEquipmentStackID StackId, ENeonEquipmentStackSource Source,bool ForceChangeOldToBack = false);

	//常规不推荐使用 使用可咨询:xuliuyun
	UFUNCTION(Client,Reliable)
	void ServerToClient_PopEquipment(ENeonEquipmentStackID StackId, ENeonEquipmentStackSource Source);

	//服务器别直接调用 使用可咨询:xuliuyun
	UFUNCTION()
	void PopEquipment(ENeonEquipmentStackID StackId, ENeonEquipmentStackSource Source,bool ForceChangeOldToBack = false);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void AddEquipItemToReplicateList(ENeonEquipmentStackID StackID, ULyraEquipmentInstance* ItemInstance,
	                                 TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void RemoveEquipItemFromReplicateList(ENeonEquipmentStackID StackID, ULyraEquipmentInstance* ItemInstance);

public:
	void ClearAllStack(ENeonEquipmentClearStackSource Source);

	//切枪
	UFUNCTION(BlueprintNativeEvent)
	void ClearAllUnEquipTimerHandle();
	
	FTimerHandle& GetSwitchTagTimerHandle();

	//temp 暂时开始游戏塞一弹匣逻辑
	void ChangeBulletItemIDWhenSpawn(TObjectPtr<ULyraEquipmentInstance> EquipmentInstance);
private:
	// 装备栈映射表
	FNeonEquipmentStack* GetEquipmentStack(ENeonEquipmentStackID StackId);
	FLyraEquipmentList* GetEquipmentReplicateList(ENeonEquipmentStackID StackId);
	
	UPROPERTY()
	FNeonEquipmentStack EquipmentMainHandStacks;
#pragma region Instance全同步----for瞬切
	UPROPERTY(ReplicatedUsing = OnRep_MainHandSlotEquipmentInstances)
	TArray<FNeonEquipmentDataInfo> MainHandSlotEquipmentInstances;

	void UpdateMainHandSlotEquipmentInstances(bool ForceChangeOldToBack = false);
	
	FNeonEquipmentDataInfo GetEquipmentDataInfoByInstance(ULyraEquipmentInstance* Instance);

	UPROPERTY()
	TObjectPtr<ULyraEquipmentInstance> MainHandActiveEquipmentInstance;

	UPROPERTY()
	TObjectPtr<ULyraEquipmentInstance> LastMainHandActiveEquipmentInstance;
	
	UFUNCTION()
	void OnRep_MainHandSlotEquipmentInstances();

	UPROPERTY()
	bool bNeedEquipmentDataInfoCheck = false;
	
	UFUNCTION()
	void EquipmentDataInfoWaitCheckTick(float DeltaTime);

	UPROPERTY()
	bool bNeedGASetActiveCheck = false;
	
protected:
	UFUNCTION(BlueprintNativeEvent)
	void EquipmentGASetActiveCheck(float DeltaTime);

	//检查同步栈顶，如果有BarComp，但是实例在同步列表里没有，代表装备被服务器移除或者槽位替换 出栈 再尝试Bar激活
	UFUNCTION(BlueprintNativeEvent)
	void CheckMainHandStackTopWhenOnRep();

public:
	//当Bar添加ItemInstance的时候创建EquipmentInstance
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	ULyraEquipmentInstance* WhenBarAddItemToSlot(
		ENeonEquipmentStackID StackId,
		UNeonEquipmentBaseBarComponent* EquipBarComponent,
		int32 SlotIndex,
		TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition,
		ULyraInventoryItemInstance* ItemInst);
	
	//当Bar移除ItemInstance的时候移除EquipmentInstance
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void WhenBarRemoveItemFromSlot(
		ENeonEquipmentStackID StackId,
		UNeonEquipmentBaseBarComponent* EquipBarComponent,
		int32 SlotIndex,
		ULyraInventoryItemInstance* ItemInst);

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void ClearAllItemFromSlotWhenDestroy();

	ULyraAbilitySystemComponent* GetAbilitySystemComponent() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	ULyraEquipmentInstance* GetBarEquipmentIntance(UNeonEquipmentBaseBarComponent* BarComponent, int32 SlotIndex);

	UFUNCTION(BlueprintNativeEvent)
	FNeonEquipmentDataInfo GetEquipmentDataInfo(ULyraEquipmentInstance* Instance);

	UFUNCTION(BlueprintNativeEvent)
	void ClearWeaponSwitchDelegates();

	UFUNCTION(BlueprintNativeEvent)
	void TempSwitchWeaponForbiddenItem(ULyraEquipmentInstance* OldEquipmentInstance,
									  ULyraEquipmentInstance* NewEquipmentInstance);

	//武器切换表演，
	UFUNCTION(BlueprintNativeEvent)
	void PerformWeaponSwitchAnimation(ULyraEquipmentInstance* OldEquipmentInstance,
	                                  ULyraEquipmentInstance* NewEquipmentInstance,
	                                  bool ForceChangeOldToBack = false);

	//武器动画表演
	UFUNCTION(BlueprintNativeEvent)
	void PerformWeaponShowActorAnimation(ULyraEquipmentInstance* EquipmentInstance,float DelayTimer,FTimerHandle& TimerHandle,bool bFold);
	//changed for turret
	UFUNCTION(BlueprintNativeEvent)
	void ChangeWeaponToBackpackOrHidden(ULyraEquipmentInstance* EquipmentIntance,ANeonCharacterBase* Character,FNeonEquipmentDataInfo EquipInfo);
	//最基础的weapon attach to
	UFUNCTION(BlueprintNativeEvent)
	void ChangeWeaponToHandAndShow(ULyraEquipmentInstance* EquipmentInstance);
	UPROPERTY()
	bool OnceChangeWeaponToBackpackNotify = false;
	UPROPERTY()
	bool OnceChangeWeaponToHandAndShowNotify = false;

	UFUNCTION(BlueprintNativeEvent)
	void PlayDrawWeaponAnimation(ULyraEquipmentInstance* EquipmentInstance, UAnimInstance* AnimInstance);

	//武器动画回调函数
	UFUNCTION(BlueprintNativeEvent)
	void OnUnEquipMontageBlendOut(UAnimMontage* Montage, bool bInterrupted, 
		ULyraEquipmentInstance* NewEquipmentInstance, UAnimInstance* AnimInstance,
		ULyraEquipmentInstance* OldEquipmentInstance);
	
	UFUNCTION(BlueprintNativeEvent)
	void OnEquipMontageBlendIn(UAnimMontage* Montage, 
		ULyraEquipmentInstance* NewEquipmentInstance, UAnimInstance* AnimInstance);

	UFUNCTION(BlueprintNativeEvent)
	void OnEquipMontageBlendOut(UAnimMontage* Montage, bool bInterrupted);

	UFUNCTION(blueprintNativeEvent)
	void OnUnEquipTrigger(ULyraEquipmentInstance* NewEquipmentInstance, UAnimInstance* AnimInstance,
		ULyraEquipmentInstance* OldEquipmentInstance);

	UFUNCTION(blueprintNativeEvent)
	void OnEquipTrigger(ULyraEquipmentInstance* NewEquipmentInstance);
	
	UFUNCTION(blueprintNativeEvent,BlueprintCallable)
	void OnUnEquipMontageNotify();
	
	UFUNCTION(blueprintNativeEvent,BlueprintCallable)
	void OnEquipMontageNotify();
	UFUNCTION()
	ULyraEquipmentInstance* GetMainHandActiveEquipmentInstance();

	UFUNCTION()
	FGameplayTag GetMainHandActiveEquipmentInstanceLocomotionTag();

	UFUNCTION(BlueprintNativeEvent)
	void SetMainHandActiveEquipmentInstance(ULyraEquipmentInstance* Instance, bool ForceChangeOldToBack = false);

	//切空手，目前仅允许在客户端调用
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ChangePlayerToEmptyHand(bool bForceChangeOldToBack = false);

	UFUNCTION(BlueprintCallable)
	void RemoveActiveWeaponInst();
#pragma endregion

private:
	void InitEquipmentStacks();

	UPROPERTY()
	TWeakObjectPtr<UAnimMontage> CurrentUnequipMontage;

	UPROPERTY()
	TWeakObjectPtr<UAnimMontage> CurrentEquipMontage;

	//切枪
	FTimerHandle UnEquipMontageTimerHandle;
	FTimerHandle EquipMontageTimerHandle;
	
	FTimerHandle UnEquipShowActorMontageTimerHandle;
	FTimerHandle EquipShowActorMontageTimerHandle;
	UPROPERTY()
	TMap<FTimerHandle,TObjectPtr<ULyraEquipmentInstance>> ShowActorMontageTimerHandleMap;
	
	FTimerHandle SwitchTagTimerHandle;

	FOnEquipmentSwitch OnEquipDelegate;
	FOnEquipmentSwitch OnUnEquipDelegate;
#pragma endregion 装备栈

protected:
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
};
