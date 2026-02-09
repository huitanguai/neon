#pragma once

#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "InventoryFragment_SkillItem.generated.h"

class ULyraAbilitySet;

UCLASS()
class UInventoryFragment_SkillItem : public ULyraInventoryItemFragment
{
	GENERATED_BODY()

public:
	/** 技能道具是否占手, 用于控制技能道具的挂载 */
	UPROPERTY(EditDefaultsOnly, Category="Init")
	bool bOccupyHand = false;

	/** 是否为本地预测技能, 即按下激活、松开释放. 普通技能需勾选此项 */
	UPROPERTY(EditDefaultsOnly, Category="Init")
	bool bIsLocalPredictionSkill = false;

	/** 是否为战略大招 */
	UPROPERTY(EditDefaultsOnly, Category="Init")
	bool bIsUltimateSkill = false;

	/** 冷却UI挂载点 */
	UPROPERTY(EditDefaultsOnly, Category="UI|Cooldown", meta = (Categories = "HUD.Slot.Skill"))
	FGameplayTag CDSlotID;

	/** 冷却UI */
	UPROPERTY(EditDefaultsOnly, Category="UI|Cooldown")
	TSubclassOf<UUserWidget> CDWidgetClass;

	// GA Gameplay ability sets to grant when this is equipped
	UPROPERTY(EditDefaultsOnly, Category="Ability")
	TArray<TObjectPtr<const ULyraAbilitySet>> AbilitySetsToGrant;

	// 是否启用战略大招自动充能恢复
	UPROPERTY(EditDefaultsOnly, Category="Ultimate", meta=(EditCondition="bIsUltimateSkill"))
	bool bEnableUltAutoChargeRecovery = true;

	// 拾取道具是否增加战略大招使用次数
	UPROPERTY(EditDefaultsOnly, Category="Ultimate", meta=(EditCondition="bIsUltimateSkill"))
	bool bEnablePickupUltCharges = true;

	// 战略大招初始使用次数(算作充能次数)
	UPROPERTY(EditDefaultsOnly, Category="Ultimate", meta=(EditCondition="bIsUltimateSkill", ClampMin="0"))
	int32 InitialUltCharges = 1;

	// 战略大招最大充能次数
	UPROPERTY(EditDefaultsOnly, Category="Ultimate", meta=(EditCondition="bIsUltimateSkill"))
	int32 MaxRechargeUltCharges = 1;
	
	// 战略大招最大使用次数
	UPROPERTY(EditDefaultsOnly, Category="Ultimate", meta=(EditCondition="bIsUltimateSkill"))
	int32 MaxUltCharges = 2;

	// 拾取道具增加的战略大招次数
	UPROPERTY(EditDefaultsOnly, Category="Ultimate", meta=(EditCondition="bEnablePickupUltCharges && bIsUltimateSkill"))
	int32 PickupUltCharges = 1;

	// 自动充能恢复战略大招次数的时间间隔(例如200s恢复一次战略大招使用次数)
	UPROPERTY(EditDefaultsOnly, Category="Ultimate", meta=(EditCondition="bEnableUltAutoChargeRecovery && bIsUltimateSkill"))
	float UltChargeAutoRechargeTime = 200.f;

	// 战略大招使用一次后立即收起技能道具
	UPROPERTY(EditDefaultsOnly, Category = "Ultimate", meta=(EditCondition="bIsUltimateSkill"))
	bool bUnequipItemAtOnce = false;
};
