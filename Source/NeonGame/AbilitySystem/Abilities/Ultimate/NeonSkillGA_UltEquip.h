// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Equipment/LyraGameplayAbility_FromEquipment.h"
#include "NeonSkillGA_UltEquip.generated.h"

/**
 * 大招装备基类
 */
UCLASS()
class NEONGAME_API UNeonSkillGA_UltEquip : public ULyraGameplayAbility_FromEquipment
{
	GENERATED_BODY()
	
public:
	UNeonSkillGA_UltEquip(const FObjectInitializer& ObjectInitializer);
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};

/**
 * 投掷信标类大招装备基类
 */
UCLASS()
class NEONGAME_API UNeonSkillGA_ThrowEquip : public UNeonSkillGA_UltEquip
{
	GENERATED_BODY()
public:
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};
