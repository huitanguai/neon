// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "GameplayTagContainer.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Task/NeonTaskItemActorBase.h"
#include "Item/NeonItemDefine.h"
#include "NeonBoxContain.generated.h"



class AActor;
class APawn;
class UStaticMeshComponent;
class UUserWidget;
class UInputAction;
class ULyraGameplayAbility;
class ALyraCharacter;
class ULyraAbilitySystemComponent;
class UIndicatorDescriptor;
class ANeonBoxShowActor;
class UInteractActions;

struct FGameplayAbilitySpecHandle;
struct FBoxContainData;
struct FBoxSpawnItemData;

enum class ECheckInteractResult : uint8;
enum class ETaskItemState : uint8;


UCLASS(Blueprintable,BlueprintType)
class NEONGAME_API ANeonBoxContain : public ANeonItemInteractBase, public INeonTaskItemActorInterface
{
	GENERATED_BODY()
	
public:	
	ANeonBoxContain();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	virtual void Tick(float DeltaTime) override;
	
	void OnConstruction(const FTransform& Transform) override;

	virtual int32 GetID() override;

	void SetCustomID(int32 value);
protected:
	//配置ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neon|ItemPickup", meta = (Tooltip = "参考表:/Game/Gameplay/DataTable/DT_TextureResConfig/Item/DT_BoxContainData"))
	int32 ConfigID{ -1 };

	UPROPERTY()
	TObjectPtr<UInputAction> InteractInputAction{ nullptr };

	UFUNCTION(BlueprintNativeEvent)
	void BeginPlayAS();

	UFUNCTION(BlueprintNativeEvent)
	void EndPlayAS(const EEndPlayReason::Type EndPlayReason);

	virtual void OnConstructionCustomComp();

	UFUNCTION(BlueprintNativeEvent)
	void OnConstructionCustomCompAS();
public:
	virtual ECheckInteractResult CheckOverlap(AActor* OtherActor) override;

	//可视开始回调
	virtual void OnVisibleOverlapBegin(AActor* OtherActor) override;
	
	//可视结束回调
	virtual void OnVisibleOverlapEnd(AActor* OtherActor) override;
	
	//交互开始回调
	virtual bool OnInteractOverlapBegin(AActor* OtherActor) override;
	
	//交互结束回调
	virtual void OnInteractOverlapEnd(AActor* OtherActor) override;

	// 获取边界尺寸
	virtual float GetBorderSize() override;

	//获取可视范围
	virtual float GetVisibleRadius() override { return _VisibleRadius; }

	//加载资源
	void LoadCustomResources();

	//按键输入回调
	void OnInteractInput(ALyraCharacter* Interacter, int64 PUID);

	//按键输入回调
	UFUNCTION(BlueprintNativeEvent)
	void OnInteractInputAS(ALyraCharacter* Interacter);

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

	//开始读条
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void StartReadBar(float ReadBarTime);

	//结束读条
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void EndReadBar();

	//隐藏交互图标
	UFUNCTION(BlueprintImplementableEvent, Category = "Neon|Interact")
	void HideInteractUI();

	//创建交互指标
	UFUNCTION(BlueprintCallable)
	void CreateIndicatorWidget();

	//交互指标创建完成回调
	UFUNCTION(BlueprintCallable)
	void OnCreateIndicatorWidget(UUserWidget* Widget);

	UFUNCTION(BlueprintCallable)
	UIndicatorDescriptor* GetIndicator();

	UFUNCTION(BlueprintCallable)
	UUserWidget* GetIndicatorWidget();

	//检测是否可视
	virtual bool CheckVisible(APawn* ReceivingPawn);

	UFUNCTION(BlueprintNativeEvent)
	bool CheckVisibleAS(APawn* ReceivingPawn);

	//检测是否可交互
	virtual bool CheckInteract(APawn* ReceivingPawn);

	UFUNCTION(BlueprintNativeEvent)
	bool CheckInteractAS(APawn* ReceivingPawn);

	//服务器验证交互
	bool ServerVerifyInteract(APawn* ReceivingPawn);

	//申请打开容器
	void ApplyOpen(APawn* ReceivingPawn);

	//打开容器
	UFUNCTION(BlueprintNativeEvent)
	bool OpenBox(APawn* ReceivingPawn);

	//打开容器后
	void OnOpenBox(APawn* ReceivingPawn);

	//使用交互技能成功后
	UFUNCTION(BlueprintCallable)
	void OnInteractAbilitySuccess(ALyraCharacter* Interacter, ULyraAbilitySystemComponent * LASC, const FGameplayAbilitySpecHandle &Handle);

	//申请添加道具
	UFUNCTION(BlueprintCallable)
	void ApplyAddItem(ALyraCharacter* ReceivingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 PosIndex = -1, EItemSourceType ItemSourceType = EItemSourceType::Type_Bag);

	//响应添加道具
	void ResponseAddItem(ALyraCharacter* ReceivingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType);

	//响应添加道具
	UFUNCTION(BlueprintNativeEvent)
	void ResponseAddItemAS(ALyraCharacter* ReceivingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType);

	//获得物品回调
	virtual void OnAddItem(ALyraCharacter* ReceCharacter, int32 BoxIndex, int32 AddItemID, int32 Amount);

	//获得物品回调
	UFUNCTION(BlueprintNativeEvent)
	void OnAddItemAS(ALyraCharacter* ReceCharacter, int32 BoxIndex, int32 AddItemID, int32 Amount);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	TArray<FBoxSpawnItemData> GetSpawnItemIDList(ALyraCharacter* ReceivingPawn);

	UFUNCTION(BlueprintCallable)
	UInteractActions* GetInteractAction();

	UFUNCTION(BlueprintCallable)
	UInteractActions* GetDynamicInteractAction();

	UFUNCTION(BlueprintCallable)
	int32 GetCacheBoxContainTypeID();

	void UpdateBoxContainTypeIDData();

	UFUNCTION(BlueprintCallable)
	int32 GetFirstInteractAbilityID();

	UFUNCTION(BlueprintCallable)
	int32 GetInteractAbilityID();

	UFUNCTION(BlueprintCallable)
	int32 GetInteractingAbilityID();

	UFUNCTION(BlueprintCallable)
	int32 GetInteractActionConfigID();

	//销毁箱子
	UFUNCTION(BlueprintCallable)
	void DestroyBoxContain();

	// 自由落下
	UFUNCTION(BlueprintCallable)
	void FreeFall(float GravityScaleValue = 1.f);

	// 抛物到目标位置
	UFUNCTION(BlueprintCallable)
	void ProjectileToPos(const FVector& Pos, const FRotator& Dir, float GravityScaleValue = 1.f, float InitVelocityZ = 0.f);

	UFUNCTION(BlueprintImplementableEvent)
	void StartSimulationFall();

	UFUNCTION(BlueprintImplementableEvent)
	void EndSimulationFall();

	//是否可以交互
	UPROPERTY(ReplicatedUsing = OnRep_CustomID)
	int32 CustomID{ -1 };

	UFUNCTION()
	void OnRep_CustomID(const int32& OldValue);

	UFUNCTION(BlueprintCallable)
	void SetDynamicInteractActionID(const int32& Value);

	//交互行为ID(动态设置)
	UPROPERTY(ReplicatedUsing = OnRep_DynamicInteractActionID)
	int32 DynamicInteractActionID{ -1 };

	UFUNCTION()
	void OnRep_DynamicInteractActionID(const int32& OldValue);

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

	void SetFallTarget(float GravityScaleValue);

	void SetCanFallData();

	void CalculateProjectilePosAndRotation(const FVector& ReferencePos, const FRotator & ReferenceDir);

	float CalculateFallTime(const FVector& StartPoint, const FVector& EndPoint, float GravityScaleValue, float InitVelocityZ);

	inline void TickFallTime(float DeltaTime);

	inline void TickSimulationFall(float DeltaTime);

	void CompletFall();

	void InitProjectileToPosData();

	UFUNCTION(BlueprintCallable)
	virtual bool CheckReadyBeInteract();


	TSoftClassPtr<UUserWidget> IndicatorWidgetSoftClass{ nullptr };

	//指标
	TWeakObjectPtr<UIndicatorDescriptor> Indicator{ nullptr };

	//指标UI实例
	TWeakObjectPtr<UUserWidget> IndicatorWidget{ nullptr };

	// 可交互的actor
	TSet<AActor*> AbleInteractActors;

	//是否准备好被交互
	UPROPERTY(BlueprintReadWrite)
	bool IsReadyBeInteract{ true };

	//销毁交互Actor
	void DestroyInteractItem();

	UPROPERTY(Replicated, BlueprintReadOnly, VisibleAnywhere, ReplicatedUsing = OnRep_ShowActor)
	TObjectPtr<ANeonBoxShowActor> ShowActor{ nullptr };

	UFUNCTION()
	void OnRep_ShowActor();

	void ConstructionCustomComponents();

	bool bHasInitialized{ false };

	void InitActions(UInteractActions* InteractActions);

	void StartVisibleActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	void EndVisibleActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	void StartInteractableActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	void EndInteractableActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	UFUNCTION(BlueprintCallable)
	void CollectConditionsData(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	UFUNCTION(BlueprintCallable)
	bool CheckByInteractConditions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	UFUNCTION(BlueprintCallable)
	void StartInteractActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	UFUNCTION(BlueprintCallable)
	void EndInteractActions(ALyraCharacter* ReceivingCharacter, UInteractActions* InteractActions);

	void DoEndActions(UInteractActions* InteractActions);

	void DoClearActions(UInteractActions* InteractActions);

	TWeakObjectPtr<UInteractActions> InteractActionsWeakPtr{ nullptr };

	TWeakObjectPtr<UInteractActions> DynamicInteractActionsWeakPtr{ nullptr };

	int32 CacheBoxContainTypeID = -1;

	int32 CacheFirstInteractAbilityID = -1;

	//打开宝箱交互能力ID
	int32 CacheInteractAbilityID = -1;

	//宝箱持续交互能力ID
	int32 CacheInteractingAbilityID = -1;

	//宝箱交互行为ID
	int32 CacheInteractActionConfigID = -1;
private:
	//输入绑定句柄
	TMap<int64, uint32> IABindHandles;

	// 可视范围重叠的actor
	TArray<AActor*> VisibleOverlappingActors;

	// 可交互范围重叠的actor
	TArray<AActor*> InteractOverlappingActors;

	// 可视的actor
	TSet<AActor*> AbleVisibleActors;
	
	float _VisibleRadius;

	//可视范围的平方，提前算好，节省计算
	float _VisibleRadiusSquared {4000000.f};


	//可交互范围的平方，提前算好，节省计算
	float _InteractRadiusSquared{ 40000.f };

	//已经拥有的Tick类名
	UPROPERTY()
	TSet<FName> HasTickClass;

	int32 OldConfigID{ -1 };

	bool IsFalling{ false };

	float FallTime{ -1.f };

	float CumeFallTime{ 0.f };

	FVector StartFallPosition{ 0.f, 0.f, 0.f };

	FRotator StartFallDir{ 0.f, 0.f, 0.f };

	FVector FallHVelocity{ 0.f, 0.f, 0.f };

public:
	// ILocationActorIdInterface
	UFUNCTION(BlueprintCallable, Category = "INeonTaskItemActorInterface")
	virtual int32 GetActorLocationId() const override;

	UFUNCTION(BlueprintImplementableEvent, Category = "INeonTaskItemActorInterface")
	int32 GetActorLocationIdAs() const;
	// ~ILocationActorIdInterface

	// INeonTaskItemActorInterface
	UFUNCTION(BlueprintImplementableEvent, Category = "NeonTaskItemActorInterface")
	void OnStateChanged();
	// ~INeonTaskItemActorInterface

};
