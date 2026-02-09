// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_NukeEmit.h"
#include "AbilitySystem/Abilities/Ultimate/SkillBar/NeonSkillBarComponent.h"


UNeonGameplayAbility_NukeEmit::UNeonGameplayAbility_NukeEmit(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
}

bool UNeonGameplayAbility_NukeEmit::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (AController* Controller = GetControllerFromActorInfo())
	{
		if (UNeonSkillBarComponent* SkillBarComp = UNeonSkillBarComponent::FindSkillBarComp(Controller))
		{
			// 战略大招次数消耗殆尽后, 无法再触发该技能
			return SkillBarComp->HasUltCharges();
		}
	}

	return Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags);
}

void UNeonGameplayAbility_NukeEmit::ApplyCost(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	Super::ApplyCost(Handle, ActorInfo, ActivationInfo);
}

void UNeonGameplayAbility_NukeEmit::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	PopEquipmentAfterEmit();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
