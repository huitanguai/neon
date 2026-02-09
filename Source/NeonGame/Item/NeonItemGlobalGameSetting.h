// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineTypes.h"
#include "NeonItemGlobalGameSetting.generated.h"


class UInteractActionDataAsset;

/**
 * 道具全局配置
 */
UCLASS(MinimalAPI, Config = Game, DefaultConfig, meta = (DisplayName = "Neon Game Item Global Settings"))
class UNeonItemGlobalGameSetting : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNeonItemGlobalGameSetting(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	// 交互道具的碰撞预设
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InteractItem")
	FName InteractItemProfile{ NAME_None };

	/// 交互行为资源
	UPROPERTY(EditAnywhere, BlueprintReadOnly, GlobalConfig, Category = "InteractItem")
	TSoftObjectPtr<UInteractActionDataAsset> InteractActionDataAsset{ nullptr };

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "ItemTag")
	FGameplayTag ItemTag_GrenadeID;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "ItemTag")
	FGameplayTag ItemTag_PickUp_CoverAmount;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "ItemTag")
	FGameplayTag Message_WheelSlotsChanged;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "ItemTag")
	FGameplayTag ItemTag_Durability;

	/// 是否可以满血使用
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "ItemTag")
	FGameplayTag ItemTag_bCanFullHPUse;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Interact_Base;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Interacting_Base;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "Ability")
	FGameplayTag Ability_Interact_Base;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "Ability")
	FGameplayTag Ability_Interacting_Base;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Inventory")
	FGameplayTag Inventory_Message_StackChanged;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Inventory")
	FGameplayTag Inventory_Message_ItemChanged;

	
	//道具掉落检测类型通道
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "Drop")
	TArray<TEnumAsByte<EObjectTypeQuery>> ItemGround0bjectTypeQueries;

	//道具掉落检距离
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "Drop")
	float ItemDropLineTraceDist{ 10000.f };

	//掉落箱导航检测盒范围
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "Drop")
	FVector BoxDropNavigationQueryExtent{ 500.f, 500.f, 30000.f };

	//轮盘打开时间（单位毫秒）
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "ItemWheel")
	int32 OpenItemWheelTime{ 500 };

	// 触发背包的事件tag
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "Backpack")
	FGameplayTag TriggerTag_Interacting_Backpack;
	
	// 背包交互能力的资产tag
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "Backpack")
	FGameplayTag AbilityTag_Interacting_Backpack;

	//背包交互能力对应的行为ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, GlobalConfig, Category = "Backpack")
	int32 BackpackAbilityActionID{ 20000 };
	
};
