// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "NeonGameplayAbility_P_RapidHealing.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_P_RapidHealing : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()

public:
	//受到伤害后转换虚血的GE
	UPROPERTY(BlueprintReadOnly,EditAnywhere, Category = "AbilityConfig")
	TSubclassOf<UGameplayEffect> RapidHealingClass;

	//受到伤害后自动减少虚血的GE
	UPROPERTY(BlueprintReadOnly,EditAnywhere, Category = "AbilityConfig")
	TSubclassOf<UGameplayEffect> AutoReductionFakeHealthClass;

	//GE SetByCaller动态数据标识
	UPROPERTY(BlueprintReadOnly,EditAnywhere, Category = "AbilityConfig")
	FGameplayTag SetByCallerTag;

	//伤害转换为虚血的百分比（0 - 1 e.g. 0.5为50%）
	UPROPERTY(BlueprintReadOnly,EditAnywhere, Category = "AbilityConfig")
	float DamageConversionPercent = 0.1f;

public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	virtual void OnDamageAttributeChanged(const FOnAttributeChangeData& ChangeData);
	virtual void OnFakeHealthAttributeChanged(const FOnAttributeChangeData& ChangeData);

private:
	FActiveGameplayEffectHandle ReductionHandle;
};
