// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "GameplayTagContainer.h"
#include "Item/NeonItemDefine.h"
#include "NeonItemInteract.generated.h"


class APawn;
class UStaticMeshComponent;
class UUserWidget;
class UInputAction;
class ULyraGameplayAbility;
class ALyraCharacter;
class ULyraAbilitySystemComponent;
class UInventoryFragment_SetStats;
class UNiagaraComponent;
class UIndicatorDescriptor;
class ULyraInventoryItemInstance;
class UInteractActions;
class UStaticMesh;
class UNiagaraSystem;


struct FGameplayAbilitySpecHandle;
struct FItemData;
struct FPickupItemTypeIDConfig;

enum class ECheckInteractResult : uint8;


UENUM(BlueprintType)
enum class EItemInteractUIState : uint8
{
	None,
	Interact,
	Full,
};

UCLASS(Blueprintable,BlueprintType)
class NEONGAME_API ANeonItemInteract : public ANeonItemInteractBase
{
	GENERATED_BODY()
	
public:	
	ANeonItemInteract();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	virtual void Tick(float DeltaTime) override;
	
	virtual void OnConstruction(const FTransform& Transform) override;

	virtual int32 GetID() override;

	void SetID(int32 InID);

protected:

	virtual void OnConstructionCustomComp();
	
	UFUNCTION(BlueprintCallable)
	void ConstructionCustomComponents();

	//物品ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	int32 ItemID{ -1 };

	UPROPERTY()
	FTimerHandle CoolDownTimerHandle;

	UPROPERTY()
	float CoolDownTime{-1.f};

	//交互CD特效
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UNiagaraComponent> NS_CDLoading{ nullptr };
	
	//物品mesh
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent>ItemMesh{ nullptr };

	void SetItemMeshComp(const FItemData* ItemData);

	void SetCDLoadingNiagaraComp();
public:
	void SetItemMeshCollision();

	virtual ECheckInteractResult CheckOverlap(AActor* OtherActor) override;

	//可视开始回调
	virtual void OnVisibleOverlapBegin(AActor* OtherActor) override;
	
	//可视结束回调
	virtual void OnVisibleOverlapEnd(AActor* OtherActor) override;
	
	//交互开始回调
	virtual bool OnInteractOverlapBegin(AActor* OtherActor) override;
	
	//交互结束回调
	virtual void OnInteractOverlapEnd(AActor* OtherActor) override;

	//按键输入回调
	void OnInteractInput(ALyraCharacter* Interacter, int64 PUID);

	//检查申请交互
	UFUNCTION(BlueprintNativeEvent, Category = "Neon|Interact")
	bool CheckApplyInteract(ALyraCharacter* Interacter);

	void BindInteractAction(ALyraCharacter* LC);

	void RemoveInteractAction(ALyraCharacter* LC);

	void ShowItemVisibility(ALyraCharacter* LC);

	void HideItemVisibility(ALyraCharacter* LC);

	void ShowItemInteract(ALyraCharacter* LC);

	void HideItemInteract(ALyraCharacter* LC);

	UFUNCTION(BlueprintCallable)
	void FreeIndicator();

	//显示物品图标
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void ShowItemIcon();

	//隐藏物品图标
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void HideItemIcon();

	//显示交互图标
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void ShowInteractUI();

	//隐藏交互图标
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void HideInteractUI();

	//创建交互指标
	UFUNCTION(BlueprintCallable)
	void CreateIndicatorWidget();

	//交互指标创建完成回调
	UFUNCTION(BlueprintCallable)
	void OnCreateIndicatorWidget(UUserWidget* Widget);

	//检测是否可视
	virtual bool CheckVisible(APawn* ReceivingPawn);

	//检测接收者道具是否已满
	UFUNCTION(BlueprintCallable)
	virtual bool IsFull(APawn* ReceivingPawn);

	bool ProcessIsFull(APawn* ReceivingPawn);

	//检测道具是否已空
	UFUNCTION(BlueprintCallable)
	virtual bool IsEmpty();

	//检测交互
	UFUNCTION(BlueprintNativeEvent)
	bool CheckInteract(ALyraCharacter* ReceivingPawn);

	//服务器验证交互
	bool ServerVerifyInteract(APawn* ReceivingPawn);

	////申请给予物品
	void ApplyGiveItem(APawn* ReceivingPawn);

	//成功获得物品后
	void OnGiveItem(APawn* ReceivingPawn);

	//通知客户端获得道具
	void NotifyClientAddItem(ALyraCharacter* ReceCharacter, int32 AddItemID, int32 Amount);

	//获得物品回调
	virtual void OnAddItem(ALyraCharacter* ReceCharacter, int32 AddItemID, int32 Amount);

	//设置物品的mesh可见性
	void SetItemPickupVisibility(bool bShouldBeVisible);

	//播放拾取特效
	UFUNCTION(BlueprintNativeEvent, Category = "Neon|ItemPickup")
	void PlayPickupEffects();

	void DoPlayPickupEffects(const FItemData* ItemData);

	inline void TickCoolDown(float DeltaTime);

	//开始CD
	void StartCoolDown();

	//完成CD
	void CompleteCoolDown();

	//是否CD中
	bool IsCoolDown();

	//刷新所有UI状态
	void RefreshUIState();

	//刷新触发者交互状态
	void RefreshTriggerInteractState(AActor* OtherActor);

	//刷新触发者可视状态
	void RefreshTriggerVisibleState(AActor* OtherActor);

	//获得物品Stat
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|ItemPickup")
	static int32 GetDefaultStatFromItemID(const int32 ItemConfigID, FGameplayTag StatTag);

	//获得物品Stat
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Neon|ItemPickup")
	static int32 GetDefaultStatFromFragment(const UInventoryFragment_SetStats* StatFragment, FGameplayTag StatTag);
	
	//使用交互技能成功后
	UFUNCTION(BlueprintCallable, Category = "Neon|Interact")
	void OnInteractAbilitySuccess(ALyraCharacter* Interacter, ULyraAbilitySystemComponent * LASC, const FGameplayAbilitySpecHandle &Handle);

	// 获取边界尺寸
	virtual float GetBorderSize() override;

	//获取可视范围
	virtual float GetVisibleRadius()override { return _CacheVisibleRadius; }

	//获取交互数据
	virtual UItemInteractDataBase* GetItemInteractData(int64 PlayerUID, int32 ConfigID) override;

	//丢弃处理
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void DoThrowAwayData(ULyraInventoryItemInstance* ThrowItemInstance);

	//存储动态数据
	UFUNCTION(BlueprintCallable)
	void SaveItemData(const FGameplayTag& tag, float value);

	//加载动态数据
	UFUNCTION(BlueprintCallable)
	bool LoadItemData(const FGameplayTag& tag, float& value);

	//存储状态
	UFUNCTION(BlueprintCallable)
	void SetSaveItemStats(const TMap<FGameplayTag, int32>& ItemStats);

	//重新加载状态
	UFUNCTION(BlueprintCallable)
	void ReloadItemStats(ULyraInventoryItemInstance *ItemInstance);

	UFUNCTION(BlueprintNativeEvent)
	void SaveItemInstData(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(BlueprintNativeEvent)
	void SetItemInstData(ULyraInventoryItemInstance* ItemInstance);

	UFUNCTION(BlueprintCallable)
	int32 GetItemAmount(int32 ExpAmount);

	UFUNCTION(BlueprintCallable)
	void SetRemainingTimes(int32 value);

	// 获得交互行为
	UFUNCTION(BlueprintCallable)
	UInteractActions* GetInteractAction();

	UFUNCTION(BlueprintCallable)
	UInteractActions* GetDynamicInteractAction();

	void SetCustomID(const int32& Value);

	UFUNCTION(BlueprintCallable)
	void SetDynamicInteractActionID(const int32& Value);

	//设置贴地
	UFUNCTION(BlueprintCallable)
	void SetGround();

	// 抛物到目标位置
	UFUNCTION(BlueprintCallable)
	void ProjectileToPos(const FVector& Pos, const FRotator & Dir, float GravityScaleValue = 1.f, float InitVelocityZ = 0.f);

	UFUNCTION(BlueprintImplementableEvent)
	void StartSimulationFall();

	UFUNCTION(BlueprintImplementableEvent)
	void EndSimulationFall();

	//是否可以交互
	UPROPERTY(ReplicatedUsing = OnRep_CustomID)
	int32 CustomID{ -1 };

	UFUNCTION()
	void OnRep_CustomID(const int32& OldValue);

	UFUNCTION(BlueprintImplementableEvent)
	void OnRep_CustomIDAs(const int32& OldValue);

	//交互行为ID(动态设置)
	UPROPERTY(ReplicatedUsing = OnRep_DynamicInteractActionID)
	int32 DynamicInteractActionID{ -1 };

	UFUNCTION()
	void OnRep_DynamicInteractActionID(const int32& OldValue);

	//剩余交互次数
	UPROPERTY(ReplicatedUsing = OnRep_RemainingTimes)
	int32 RemainingTimes{ 1 };

	UFUNCTION()
	void OnRep_RemainingTimes(const int32& OldValue);

	//剩余CD时间，服务器的验证PushMode同步
	UPROPERTY(ReplicatedUsing = OnRep_RemainingCDTime)
	float RemainingCDTime{ -1.f };

	UFUNCTION()
	void OnRep_RemainingCDTime(const float& OldValue);

	UPROPERTY(ReplicatedUsing = OnRep_ProjectileToPosData)
	FProjectileToPosData ProjectileToPosData;

	UFUNCTION()
	void OnRep_ProjectileToPosData(const FProjectileToPosData& OldValue);
protected:
	
	// 交互道具开始Tick
	void StartInteractTick(const FName & ClassName);

	// 交互道具结束Tick
	void EndInteractTick(const FName& ClassName);

	// 交互道具这个类域是否在Tick中
	bool IsThisClassTick(const FName& ClassName);

	virtual bool IsThisCanEndTick();

	virtual void SetEndTickData();
	
	void SetCanFallData();

	float CalculateFallTime(const FVector& StartPoint, const FVector& EndPoint, float GravityScaleValue, float InitVelocityZ);

	inline void TickFallTime(float DeltaTime);

	inline void TickSimulationFall(float DeltaTime);

	void CompletFall();

	void InitProjectileToPosData();

	UFUNCTION(BlueprintCallable)
	virtual bool CheckReadyBeInteract();

	void InitActions(UInteractActions* InteractActions);

	void StartVisibleActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	void EndVisibleActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	void StartInteractableActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	void EndInteractableActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	UFUNCTION(BlueprintCallable)
	void CollectConditionsData(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	UFUNCTION(BlueprintCallable)
	bool CheckByInteractConditions(ALyraCharacter * ReceivingCharacter, UInteractActions* InteractActions);

	UFUNCTION(BlueprintCallable)
	bool CheckByExecInteractConditions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	UFUNCTION(BlueprintCallable)
	void StartInteractActions(ALyraCharacter *ReceivingCharacter, UInteractActions* InteractActions);

	UFUNCTION(BlueprintCallable)
	void EndInteractActions(ALyraCharacter *ReceivingCharacter, UInteractActions* InteractActions);

	void DoEndActions(UInteractActions* InteractActions);

	void DoClearActions(UInteractActions* InteractActions);

	//指标
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UIndicatorDescriptor> Indicator{ nullptr };
	
	//指标UI实例
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UUserWidget> IndicatorWidget{ nullptr };

	TMap<FGameplayTag, float> SaveDynamicDatas;

	TMap<FGameplayTag, int32> SaveItemStats;

	void SendGameplayAbilityEvent(ALyraCharacter* Interacter);

	// 可交互的actor
	TSet<AActor*> AbleInteractActors;

	//是否准备好被交互
	bool IsReadyBeInteract{ true };

	TWeakObjectPtr<UInteractActions> InteractActionsWeakPtr{ nullptr };

	TWeakObjectPtr<UInteractActions> DynamicInteractActionsWeakPtr{ nullptr };
private:

	//销毁交互Actor
	void DestroyInteractItem();

	//输入绑定句柄
	TMap<int64, uint32> IABindHandles;

	// 可视范围重叠的actor
	TArray<AActor*> VisibleOverlappingActors;

	// 可交互范围重叠的actor
	TArray<AActor*> InteractOverlappingActors;



	// 可视的actor
	TSet<AActor*> AbleVisibleActors;
	
	//可视范围的平方，提前算好，节省计算
	float _VisibleRadiusSquared {4000000.f};

	//可交互范围的平方，提前算好，节省计算
	float _InteractRadiusSquared{ 40000.f };

	//已经拥有的Tick类名
	UPROPERTY()
	TSet<FName> HasTickClass;

	bool IsFalling{ false };

	float FallTime{ -1.f };

	float CumeFallTime{ 0.f };

	FVector StartFallPosition{ 0.f, 0.f, 0.f };

	FRotator StartFallDir{ 0.f, 0.f, 0.f };

	FVector FallHVelocity{ 0.f, 0.f, 0.f };

#pragma region Config
protected:
	//加载资源
	void LoadCustomResources();

	UStaticMesh * GetDisplayMesh(const FItemData* ItemData);

	UNiagaraSystem * GetPickupEffect(const FItemData* ItemData);

	UNiagaraSystem* GetCDLoadingEffect();

	const FPickupItemTypeIDConfig * GetPickupItemTypeIDConfig();

	void UpdatePickupItemTypeIDConfig();

private:
	const FPickupItemTypeIDConfig* CachePickupItemTypeIDConfig = nullptr;
#pragma endregion

#pragma region CacheData
public:
	UFUNCTION(BlueprintCallable)
	int32 GetCachePickupItemTypeID();

	void UpdatePickupItemTypeIDData();

	UFUNCTION(BlueprintCallable)
	int32 GetInteractAbilityID();

	UFUNCTION(BlueprintCallable)
	int32 GetInteractActionConfigID();

private:
	float _CacheVisibleRadius{ 0.f };

	int32 CachePickupItemTypeID{ -1 };

	//交互能力ID
	int32 CacheInteractAbilityID{ -1 };

	//宝箱交互行为ID
	int32 CacheInteractActionConfigID{ -1 };

	bool CacheIsShowCDLoading{ false };

	FName CacheCDMaterialProgress{ "RibbonProgression" };
#pragma endregion
};
