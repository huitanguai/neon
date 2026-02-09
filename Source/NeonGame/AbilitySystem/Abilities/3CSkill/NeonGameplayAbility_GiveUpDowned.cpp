// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_GiveUpDowned.h"
#include "Character/LyraHealthComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "LyraGameplayTags.h"
#include "TimerManager.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_GiveUpDowned)

UNeonGameplayAbility_GiveUpDowned::UNeonGameplayAbility_GiveUpDowned(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly; // 本地执行
}

void UNeonGameplayAbility_GiveUpDowned::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                        const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    ULyraHealthComponent* HC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo());
    if (!HC)
    {
        UE_LOG(LogNeonDowned, Warning, TEXT("GiveUpDowned GA no HC"));
        K2_EndAbility();
        return;
    }

	// 开始消耗（恢复由 HealthComponent Tick）
    HC->StartGiveUpDownedConsume();
    UE_LOG(LogNeonDowned, Log, TEXT("GiveUpDowned GA start consume"));

	// 监听松开：松开后立即结束 GA
    WaitInputReleaseTask = UAbilityTask_WaitInputRelease::WaitInputRelease(this, false);
    if (WaitInputReleaseTask)
    {
        WaitInputReleaseTask->OnRelease.AddUniqueDynamic(this, &ThisClass::OnRelease);
        WaitInputReleaseTask->Activate();
        UE_LOG(LogNeonDowned, Log, TEXT("GiveUpDowned GA waiting input release"));
    }
}

void UNeonGameplayAbility_GiveUpDowned::OnRelease(float TimeHeld)
{
    // 松开：结束 GA（停止消耗），恢复留给 HealthComponent Tick
    UE_LOG(LogNeonDowned, Log, TEXT("GiveUpDowned GA input release TimeHeld=%.2f"), TimeHeld);
    EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, false);
}

void UNeonGameplayAbility_GiveUpDowned::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                   const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    UE_LOG(LogNeonDowned, Log, TEXT("GiveUpDowned GA EndAbility"));
    if (ULyraHealthComponent* HC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
    {
        HC->StopGiveUpDownedConsume();
    }

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UNeonGameplayAbility_GiveUpDowned::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                           const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
    if (ULyraHealthComponent* HC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
    {
        if (!HC->IsDowned())
        {
            UE_LOG(LogNeonDowned, Verbose, TEXT("GiveUpDowned GA CanActivate fail not downed"));
            return false;
        }
    }
    else
    {
        UE_LOG(LogNeonDowned, Verbose, TEXT("GiveUpDowned GA CanActivate fail no HC"));
        return false;
    }
    return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}
