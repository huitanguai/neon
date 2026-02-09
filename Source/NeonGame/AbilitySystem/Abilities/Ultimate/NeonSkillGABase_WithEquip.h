#pragma once

#include "CoreMinimal.h"
#include "Equipment/LyraGameplayAbility_FromEquipment.h"
#include "Player/NeonHeroSkillDefine.h"
#include "NeonSkillGABase_WithEquip.generated.h"


class UAbilityTask_WaitInputRelease;
/**
 *  NeonSkill 手持技能基类
 */
UCLASS()
class NEONGAME_API UNeonSkillGABase_WithEquip : public ULyraGameplayAbility_FromEquipment
{
	GENERATED_BODY()

public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual bool CheckCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual const FGameplayTagContainer* GetCooldownTags() const override;

	// 释放技能后收枪
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PopEquipmentAfterEmit() const;

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, meta = (DisplayName = "WaitInputReleaseCallBack"))
	void K2_WaitInputReleaseCallBack(float TimeHeld);

	UFUNCTION()
	virtual void WaitInputReleaseCallBack(float TimeHeld);

public:
	/** 技能冷却间隔时间, 与自动充能无关 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config|Cooldown")
	float SkillCD = 30.f;

	/** 技能类型 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config")
	ENeonHeroSkillType SkillType = ENeonHeroSkillType::HST_Other;

	/** 决定此技能的冷却何时开始 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config|Cooldown")
	TEnumAsByte<EAbilityCooldownPolicy> CooldownPolicy = CustomCooldown;

	/** 决定此技能什么时候应用消耗 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Cost")
	TEnumAsByte<EAbilityCostPolicy> CostPolicy = CustomCost;

private:
	mutable FTimerHandle PopEquipmentTimerHandle;

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitInputRelease> WaitInputRelease;
};