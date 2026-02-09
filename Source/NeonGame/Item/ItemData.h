// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "GameplayTagContainer.h"
#include "Styling/SlateBrush.h"
#include "Equipment/LyraEquipmentDefinition.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "AkAudioEvent.h"
#include "ItemData.generated.h"


class ULyraEquipmentInstance;
class UNiagaraSystem;
class USoundBase;
class UStaticMesh;
class UAnimMontage;
class UNeonGameplayAbility_AddBuff;
class ULyraInventoryItemInstance;
class ANeonItemInteract;
class UInputAction;
class UUserWidget;

struct FQuickUseAbilitySet_GrantedHandles;


USTRUCT(BlueprintType, meta = (UserTableName = "itemlist"))
struct FItemData : public FTableRowBase
{
	GENERATED_BODY()

	/// 道具ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 ItemID{0};

	/// 物品名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	FString Name;

	/// 描述
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	FText Display;

	/// Def定义道具
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	TSoftClassPtr<ULyraInventoryItemDefinition> InventoryItemDefinition{nullptr};

	/// 道具初始化数据
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	TMap<FGameplayTag, int32> InitialItemStats;

	/// 拾取物类型ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base", meta = (Tooltip = "参考表:/Game/Gameplay/DataTable/Item/DT_PickupItemTypeIDConfig"))
	int32 PickupItemTypeID{ 1000 };

	// 死亡掉落概率百分比
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 DeathDropPercent{ 100 };

	// /撤离失败掉落
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	bool bEvacuationFailDrop{ true };

	//拾取的冷却时间
	UPROPERTY(EditAnywhere,  Category = "Pickup")
	float SpawnCoolDownSeconds{0.f};

	///拾取时播放的音效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TSoftObjectPtr<UAkAudioEvent> PickedUpSound{ nullptr };

	///拾取时播放粒子特效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TSoftObjectPtr<UNiagaraSystem> PickedUpEffect{ nullptr };

	//设置生成物品网格的位置偏移
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FVector ItemMeshOffset{0.f, 0.f , 0.f };

	///设置生成物品网格的缩放
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FVector ItemMeshScale{ 1.0f, 1.0f, 1.0f };

	///拾取物的静态网格
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TSoftObjectPtr<UStaticMesh> DisplayMesh{ nullptr };

	/// 丢弃音效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ThrowAway")
	TSoftObjectPtr<UAkAudioEvent> ThrowAwaySound{ nullptr };
	
	int32 GetItemStatByTag(FGameplayTag Tag) const;

	int32 GetDefItemStatByTag(FGameplayTag Tag) const;

	void OnItemInstanceCreated(ULyraInventoryItemInstance* Instance) const;

	void OnDefItemInstanceCreated(ULyraInventoryItemInstance* Instance) const;

	TSubclassOf<ULyraEquipmentInstance> GetInstanceType() const;

	bool HasStatTag(FGameplayTag Tag) const;

	TSubclassOf<ULyraInventoryItemDefinition> GetInventoryItemDefinitionClass() const;

	void GiveToAbilitySystem(ULyraAbilitySystemComponent* LyraASC, FLyraAbilitySet_GrantedHandles* OutGrantedHandles, UObject* SourceObject = nullptr) const;
};

USTRUCT(BlueprintType)
struct FPickupItemTypeIDConfig : public FTableRowBase
{
	GENERATED_BODY()

	/// 物件容器类型ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 PickupItemTypeID{ -1 };

	/// 描述
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	FText Display;

	/// 拾取物类(纯C++/AS类)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	TSoftClassPtr<ANeonItemInteract> PickupItemClass{ nullptr };

	/// 可交互次数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	int32 InteractTimes{ 1 };

	/// 输入操作（数据很小不需要软引用）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	TObjectPtr<UInputAction> InteractInputAction{ nullptr };

	/// 可见性范围
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	float VisibleRadius{ 2000.f };

	/// 可交互范围
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	float InteractRadius{ 200.f };

	/// 交互行为ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact", meta = (Tooltip = "参考表:/Game/Gameplay/Item/Action/ID_InteractAction"))
	int32 InteractActionConfigID{ 10000 };

	/// 打开宝箱交互能力ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact", meta = (Tooltip = "参考表:/Game/Gameplay/Item/Ability/ID_InteractAbilityAction"))
	int32 InteractAbilityID{ 10000 };

	/// 拾取完是否销毁
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	bool IsInteractOverDestory{ true };

	/// 拾取物品后是否隐藏物品mesh
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	bool IsPickupHideItemMesh{ true };

	/// 是否显示CD加载特效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	bool IsShowCDLoading{ false };

	/// CD加载特效资源
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TSoftObjectPtr<UNiagaraSystem> CDLoadingAsset{ nullptr };

	/// CD加载特效的材质参数名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	FName CDMaterialProgress{ "RibbonProgression" };

	/// 指标UI
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Indicator")
	TSoftClassPtr<UUserWidget> IndicatorWidgetClass{ nullptr };

	/// 指标屏幕控件偏移
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Indicator")
	FVector2D IndicatorScreenSpaceOffset{ 0.f, -100.f };
};