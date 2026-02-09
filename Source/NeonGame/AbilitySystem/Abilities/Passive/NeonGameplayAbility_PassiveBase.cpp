// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_PassiveBase.h"


UNeonGameplayAbility_PassiveBase::UNeonGameplayAbility_PassiveBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SkillCD = 0.1f;
	CooldownPolicy = NoCooldown;
	MaxCharges = 0;
	ActivationPolicy = ELyraAbilityActivationPolicy::OnSpawn;
}

void UNeonGameplayAbility_PassiveBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// fixme:现在即使死亡不销毁, 每次Respawn也会重新激活OnSpawn的被动技能, 这是否符合预期?
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_PassiveBase::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// 死亡时会Cancel掉被动技能
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}