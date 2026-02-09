#include "NeonGameplayAbility_RequestRescue.h"
#include "Character/LyraHealthComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Engine/World.h"
#include "System/NeonDownedGlobalSettings.h"
#include "System/NeonDownedSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_RequestRescue)

UNeonGameplayAbility_RequestRescue::UNeonGameplayAbility_RequestRescue(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
}

void UNeonGameplayAbility_RequestRescue::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                         const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    ULyraHealthComponent* HC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo());
    if (!HC)
    {
        UE_LOG(LogNeonDowned, Warning, TEXT("RequestRescue GA no HC"));
        K2_EndAbility();
        return;
    }

    if (!HC->IsDowned())
    {
        UE_LOG(LogNeonDowned, Warning, TEXT("RequestRescue GA not downed"));
        K2_EndAbility();
        return;
    }

    if (UWorld* World = GetWorld())
    {
        HC->LastRescueRequestTime = World->GetTimeSeconds();
        UE_LOG(LogNeonDowned, Log, TEXT("RequestRescue GA mark time=%.2f"), HC->LastRescueRequestTime);
    }

    HC->ServerBroadcastRescueRequest();
    UE_LOG(LogNeonDowned, Log, TEXT("RequestRescue GA broadcast"));

    K2_EndAbility();
}

bool UNeonGameplayAbility_RequestRescue::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                            const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
    ULyraHealthComponent* HC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo());
    if (!HC || !HC->IsDowned())
    {
        UE_LOG(LogNeonDowned, Verbose, TEXT("RequestRescue GA CanActivate fail not downed"));
        return false;
    }

    if (!ActorInfo || !IsLocallyControlled())
    {
        UE_LOG(LogNeonDowned, Verbose, TEXT("RequestRescue GA CanActivate fail not local"));
        return false;
    }

    const UNeonDownedSettings* Settings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
    const float Cooldown = Settings ? FMath::Max(0.0f, Settings->RescueRequestCooldownSeconds) : 0.0f;
    UWorld* World = GetWorld();
    const float Now = World ? World->GetTimeSeconds() : 0.0f;
    if (Cooldown > 0.0f && (Now - HC->LastRescueRequestTime) < Cooldown)
    {
        UE_LOG(LogNeonDowned, Verbose, TEXT("RequestRescue GA CanActivate fail cooldown"));
        return false;
    }

    return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}
