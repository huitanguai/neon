// Fill out your copyright notice in the Description page of Project Settings.


#include "UNeonGameplayAbility_Water.h"

#include "FGameplayAbilityTargetData_Water.h"

struct FGameplayAbilityTargetData_Water;

void UUNeonGameplayAbility_Water::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                  const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                  const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	if (nullptr == TriggerEventData)
	{
		return;
	}
	if (!TriggerEventData->TargetData.IsValid(0))
	{
		return;
	}
	const FGameplayAbilityTargetData_Water* InteractData = static_cast<const FGameplayAbilityTargetData_Water*>(TriggerEventData->TargetData.Get(0));
	if (nullptr == InteractData)
	{
		return;
	}
	
	WaterDepth = InteractData->WaterDepth;
	ActivateAbilityWaterGA();
}
