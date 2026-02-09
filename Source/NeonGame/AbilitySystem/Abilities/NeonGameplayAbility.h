// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LyraGameplayAbility.h"
#include "NeonGameplayAbility.generated.h"

UENUM(BlueprintType)
enum EAbilityCooldownPolicy : uint8
{
	StartCooldownOnActivation		UMETA(DisplayName = "Start Cooldown On Activation", ToolTip = "立即进入冷却 (在技能激活时)"),
	StartCooldownOnEndAbility		UMETA(DisplayName = "Start Cooldown On End Ability", ToolTip = "结束时进入冷却 (在技能结束时)"),
	StartCooldownWhenInputRelease	UMETA(DisplayName = "Start Cooldown When Input Release", ToolTip = "按键释放时进入冷却"),
	NoCooldown						UMETA(DisplayName = "No Cooldown", ToolTip = "无冷却"),
	CustomCooldown					UMETA(DisplayName = "Custom Cooldown Policy", ToolTip = "自定义冷却机制"),
};

UENUM(BlueprintType)
enum EAbilityCostPolicy : uint8
{
	ApplyCostOnActivation			UMETA(DisplayName = "Apply Cost On Activation", ToolTip = "立即应用消耗 (在技能激活时)"),
	ApplyCostOnEndAbility			UMETA(DisplayName = "Apply Cost On End Ability", ToolTip = "结束时应用消耗 (在技能结束时)"),
	ApplyCostWhenInputRelease		UMETA(DisplayName = "Apply Cost When Input Release", ToolTip = "按键释放时应用消耗"),
	NoCost							UMETA(DisplayName = "No Cost", ToolTip = "无消耗"),
	CustomCost						UMETA(DisplayName = "Custom Cost Policy", ToolTip = "自定义消耗机制"),
};

/**
 * NEON GA 基类
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility(const FObjectInitializer& ObjectInitializer);
	
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void OnPawnAvatarSet() override;
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
	virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;

	UFUNCTION(BlueprintImplementableEvent, Category = Ability, DisplayName = "InputPressed", meta=(ScriptName = "InputPressed"))
	void K2_InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo);

	UFUNCTION(BlueprintImplementableEvent, Category = Ability, DisplayName = "InputReleased", meta=(ScriptName = "InputReleased"))
	void K2_InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo);
};
