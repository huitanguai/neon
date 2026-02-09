// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonSkillGA_UltEquip.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "SkillBar/NeonSkillBarComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"

UNeonSkillGA_UltEquip::UNeonSkillGA_UltEquip(const FObjectInitializer& ObjectInitializer)
{
	ActivationPolicy = ELyraAbilityActivationPolicy::OnSpawn;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
}

void UNeonSkillGA_UltEquip::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonSkillGA_UltEquip::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonSkillGA_ThrowEquip::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	
	// Cancel ThrowBeacon Ability when this Ability ends
	if (const UNeonGameplayGlobalGameSetting* GameplaySetting = GetDefault<UNeonGameplayGlobalGameSetting>())
	{
		FGameplayTag CancelTag = GameplaySetting->GetTriggerTagCancelThrowBeacon();
		FGameplayEventData EventData;
		EventData.EventTag = CancelTag;
		EventData.Instigator = GetAvatarActorFromActorInfo();
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(GetAvatarActorFromActorInfo(), CancelTag, EventData);
	}
}
