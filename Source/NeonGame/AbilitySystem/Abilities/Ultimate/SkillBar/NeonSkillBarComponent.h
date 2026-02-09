// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/ControllerComponent.h"
#include "GameplayTagContainer.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "UIExtensionSystem.h"
#include "Equipment/NeonEquipmentBaseBarComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "NeonSkillBarComponent.generated.h"


enum class EGameplayCooldownReductionType : uint8;
class UInventoryFragment_SkillItem;
class AActor;
class AController;
class UNeonSkillEquiInstance;
class ULyraAbilitySystemComponent;
class ULyraEquipmentManagerComponent;
class ULyraQuickBarComponent;
class UObject;
struct FFrame;
struct FNeonSkillCooldownDurationMessage;


UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class UNeonSkillBarComponent : public UNeonEquipmentBaseBarComponent
{
	GENERATED_BODY()

public:
	UNeonSkillBarComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	//~UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~End of UActorComponent interface

#pragma region UNeonEquipmentBaseBarComponent
public:
	/** 添加技能道具到指定槽位 */
	virtual void AddItemToSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item) override;

	/** 移除指定槽位 */
	virtual ULyraInventoryItemInstance* RemoveItemFromSlot(int32 SlotIndex) override;

	/** 激活指定槽位 */
	virtual void SetActiveSlotIndexForEquipInner(int32 Index,bool bForceChangeOldToBack = false) override;
private:
	virtual void OnRepSlotsInner() override;
#pragma endregion UNeonEquipmentBaseBarComponent

public:
	// Returns the UNeonSkillBarComponent if one exists on the Controller.
	UFUNCTION(BlueprintPure, Category="Neon")
	static UNeonSkillBarComponent* FindSkillBarComp(const AController* Controller) { return (Controller ? Controller->FindComponentByClass<UNeonSkillBarComponent>() : nullptr); }

	// 获取装备管理组件
	ULyraEquipmentManagerComponent* FindEquipmentManager() const;

	/** 激活指定槽位 Q=0, E=1, Z=2 */
	UFUNCTION(BlueprintCallable, Category="Neon")
	void LocalHandleActiveSlotIndex(int32 NewIndex,bool bIsPressed);

	/** 初始化技能道具 */
	void InitSkillItem(int32 SlotIndex, ULyraInventoryItemInstance* SkillItem);

	/** 移除指定槽位技能道具 */
	void RemoveSkillItem(int32 SlotIndex);

	/** 卸载当前挂载的技能道具实例, 即收枪 */
	UFUNCTION(BlueprintCallable)
	void RemoveActiveSkillInst();

	/** 使用一次随即收起技能武器  */
	bool IsUnequipItemAtOnce(int32 SlotIndex);

	/** 是否装备着战略大招 */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool IsEquipUltiSkill() const;

#pragma region 战略大招次数相关
	/** 战略大招是否已经最大次数 */
	UFUNCTION(BlueprintCallable)
	bool IsMaxUltCharges();
	
	/** 消耗战略大招使用次数, 并开始自动恢复 */
	void ConsumeUltChargeAndStartAutoRecovery();

	/** 拾取道具, 增加战略大招使用次数 */
	UFUNCTION(BlueprintCallable)
	void PickupRecoverUltCharges();

	/** 战略大招是否有剩余使用次数 */
	bool HasUltCharges() { return TotalUltChargesRemaining > 0; }

	/** 获取战略大招总使用次数 */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	int32 GetTotalUltChargesRemaining() const { return TotalUltChargesRemaining; }

	/** 获取战略大招充能时间 */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	float GetUltChargeAutoRechargeTime() const { return UltChargeAutoRechargeTime; };

	/** 重置战略大招剩余使用次数 */
	void ResetUltCharges();

	/** 战略大招是否正在充能过程中 */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool IsUltInCharging() const;
#pragma endregion 战略大招次数相关

private:
	ULyraAbilitySystemComponent* GetAbilitySystemComponent() const;

	/** 判断技能道具是否占手 */
	bool GetSkillItemIsbOccupyHand(ULyraInventoryItemInstance* SkillItem);
	
	/** 技能冷却UI的挂载与卸载 */
	void RegisterHUDExtension(int32 SlotIndex, ULyraInventoryItemInstance* SkillItem);
	void UnregisterHUDExtension(int32 SlotIndex=INDEX_NONE);

	/** 刷新技能控件 */
	void RefreshSkillInfo();

	/** 检查UI是否挂载完毕 */
	void CheckWidgetBind();

	/** 
	 * 削减战略大招充能进度
	 * Param: ReductionValue 削减数值
	 * Param: ReductionType  削减类型
	 */
	UFUNCTION(BlueprintCallable)
	void ReduceUltiSkillCooldown(float ReductionValue, const EGameplayCooldownReductionType& ReductionType);

	/** 削减充能进度时, 可能会修改定时器的时间, 因此不能用loop模式 */
	UFUNCTION()
	void OnReduceTimerComplete();
	
	/** 初始化战略大招剩余使用次数 */
	void InitUltCharges(const int32 SlotIndex, const UInventoryFragment_SkillItem* SkillInfo);

	/** 自动充能定时器回调, 增加战略大招使用次数 */
	UFUNCTION()
	void AutoRechargeUltChargesAndHandleTimer();

	/** 拾取道具, 增加战略大招使用次数 */
	void InternalPickupRecoverUltCharges(int32 PickupCharges);

	/** 增加战略大招的充能次数. 仅增加次数, 不清理现有定时器 */
	UFUNCTION(BlueprintCallable)
	void AddUltiSkillCharges(int32 Count);
	
	UFUNCTION()
	void OnRep_TotalUltChargesRemaining(int32 LastUltChargesRemaining);

	/** RechargeDuration 充能完毕事件 */
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void BroadcastStartRechargeUltChargeDuration(float RechargeDuration, float ElapsedTime = 0.f);
	
protected:
	/** 清除冷却UI */
	UFUNCTION(Client, Reliable, Category="Neon")
	void RemoveItemCooldownUI(int32 SlotIndex);

private:
	//冷却UI句柄
	TArray<FUIExtensionHandle> CooldownUIHandlers;

	// UI挂载检查定时器句柄
	FTimerHandle WidgetBindTimerHandle;

	FGameplayMessageListenerHandle CooldownReductionEventHandle;

	// 延迟卸载装备实例句柄
	FTimerHandle UnequipItemTimerHandle;

	UPROPERTY()
	TMap<TObjectPtr<const ULyraAbilitySet>, FLyraAbilitySet_GrantedHandles> GrantedAbilitySets;

#pragma region 战略大招使用次数相关数据
	// 战略大招使用次数恢复的定时器句柄
	FTimerHandle UltChargesRecoveryTimerHandle;
	
	// 战略大招最多使用次数
	UPROPERTY(Replicated)
	int32 MaxUltCharges;

	// 战略大招最大充能次数
	int32 MaxRechargeUltCharges;
	
	// 战略大招剩余使用次数 = RechargeUltChargesRemaining + PickupUltChargesRemaining
	UPROPERTY(ReplicatedUsing = OnRep_TotalUltChargesRemaining)
	int32 TotalUltChargesRemaining;

	// 战略大招当前剩余充能次数(优先消耗该次数)
	int32 RechargeUltChargesRemaining;

	// 拾取道具增加的战略大招使用次数
	int32 PickupUltChargesRemaining;

	// 自动充能恢复战略大招次数的时间
	float UltChargeAutoRechargeTime = 0.f;

	// 是否启用战略大招自动充能恢复
	bool bEnableUltAutoChargeRecovery = true;

	// 是否已经初始化过战略大招使用次数
	bool bHasInitializedUltCharges = false;

	// 战略大招是否正在充能
	UPROPERTY(Replicated)
	bool bUltiSkillInCharging = false;

#pragma endregion 战略大招使用次数相关
};

USTRUCT(BlueprintType)
struct FNeonSkillBarSlotsChangedMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	TObjectPtr<AActor> Owner = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	TArray<TObjectPtr<ULyraInventoryItemInstance>> Slots;
};


USTRUCT(BlueprintType)
struct FNeonSkillBarActiveIndexChangedMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	TObjectPtr<AActor> Owner = nullptr;

	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	int32 ActiveIndex = 0;
};

USTRUCT(BlueprintType)
struct FNeonSkillBarUltChargesChangedMessage
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly, Category=Skill)
	TObjectPtr<AActor> Owner = nullptr;

	// 战略大招剩余使用次数
	UPROPERTY(BlueprintReadOnly, Category=Skill)
	int32 CurUltChargesRemaining;

	// 战略大招是否是增加
	UPROPERTY(BlueprintReadOnly, Category=Skill)
	bool bIsUltChargeRecharged;
};
