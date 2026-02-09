// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "GameplayTagContainer.h"
#include "Styling/SlateBrush.h"
#include "AkAudioEvent.h"
#include "Engine/DataTable.h"
#include "BoxContainData.generated.h"

class AActor;
class ULyraEquipmentInstance;
class UNiagaraSystem;
class USoundBase;
class UStaticMesh;
class UAnimMontage;
class ANeonBoxContain;
class UUserWidget;
class UInputAction;


USTRUCT(BlueprintType)
struct FBoxContainData : public FTableRowBase
{
	GENERATED_BODY()

	/// 容器ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 ConfigID{-1};

	/// 名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	FText Name;

	/// 描述
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	FText Display;

	/// 生成道具列表的组名
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base", meta = (Tooltip = "参考表:/Game/Gameplay/DataTable/Item/DT_BoxContainSpawnItemsConfig"))
	FName SpawnGroupName{ NAME_None };

	/// 宝箱类型ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base", meta = (Tooltip = "参考表:/Game/DataTable/Item/DT_BoxContainTypeIDConfig"))
	int32 BoxContainTypeID;

	///设置生成物品网格的位置偏移
	UPROPERTY(EditAnywhere, BlueprintReadOnly,  Category = "Pickup")
	FVector MeshOffset{0.f, 0.f , 0.f };

	///设置生成物品网格的缩放
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FVector MeshScale{ 1.0f, 1.0f, 1.0f };

	/// 场景模型蓝图
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TSubclassOf<AActor> MeshBlueprint{ nullptr };

	/// 场景展示图标
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (Tooltip = "参考表:/Game/UI/UIConfig/DT_TextureResConfig"))
	FName SceneIcon;

	/// 拾取读条时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	float ReadBarTime{ 0.f };

	/// 打开箱子声音
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TSoftObjectPtr<UAkAudioEvent> OpenBoxSound{ nullptr };

	/// 拾取读条声音
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TSoftObjectPtr<UAkAudioEvent> ReadBarSound{ nullptr };

	/// 浮标控件在屏幕控件偏移
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Widget")
	FVector2D IndicatorScreenSpaceOffset{ 0.f, -400.f };

	/// 浮标控件是否显示图标
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Widget")
	bool IndicatorIsShowIcon{ false };
	
	//权限卡Id
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Permission")
	int32 PermissionCardId{-1};
};

USTRUCT(BlueprintType)
struct FBoxSpawnItemData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 ItemID{ 0 };

	UPROPERTY(BlueprintReadWrite)
	int32 ItemNum{ 0 };
};



USTRUCT(BlueprintType)
struct FBoxContainTypeIDConfig : public FTableRowBase
{
	GENERATED_BODY()

	/// 宝箱容器类型ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 BoxContainTypeID{ -1 };

	/// 描述
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	FText Display;
	
	/// 宝箱容器类
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	TSubclassOf<ANeonBoxContain> BoxContainClass{ nullptr };
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interact")
	TSoftObjectPtr<UInputAction> InteractInputAction{ nullptr };

	/// 指标UI
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	TSoftClassPtr<UUserWidget> IndicatorWidgetClass{ nullptr };

	/// 可见性范围
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	float VisibleRadius{ 2000.f };

	/// 可交互范围
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact")
	float InteractRadius{ 2000.f };

	/// 生成道具列表的组名
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact", meta = (Tooltip = "参考表:/Game/Gameplay/Item/Ability/ID_InteractAbilityAction"))
	int32 FirstInteractAbilityID{ 10001 };
	
	/// 打开宝箱交互能力ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact", meta = (Tooltip = "参考表:/Game/Gameplay/Item/Ability/ID_InteractAbilityAction"))
	int32 InteractAbilityID{ 10002 };

	/// 宝箱持续交互能力ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact", meta = (Tooltip = "参考表:/Game/Gameplay/Item/Ability/ID_InteractAbilityAction"))
	int32 InteractingAbilityID{ 10004 };

	/// 宝箱交互行为ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact", meta = (Tooltip = "参考表:/Game/Gameplay/Item/Action/ID_InteractAction"))
	int32 InteractActionConfigID{ 20000 };
};