// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_Downed.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "LyraGameplayTags.h"
#include "Character/LyraHealthComponent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Player/LyraPlayerController.h"
#include "Tools/NeonLogSetting.h"

UNeonGameplayAbility_Downed::UNeonGameplayAbility_Downed(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerInitiated;
	IsTickEveryFrame = false;
	IsTickOnBegin = true;
	TickRate = 0.5f;
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		// Activate via downed event
		FAbilityTriggerData TriggerData;
		TriggerData.TriggerTag = FGameplayTag::RequestGameplayTag(FName("TriggerTag.Hero.Alive.Active.Downed"));
		TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
		AbilityTriggers.Add(TriggerData);
	}
}

void UNeonGameplayAbility_Downed::OnServerNetCleanup(AActor* InPlayerController)
{
	UE_LOG(LogNeonDowned, Warning, TEXT("Downed GA server net cleanup"));
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UNeonGameplayAbility_Downed::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                  const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UE_LOG(LogNeonDowned, Log, TEXT("Downed GA ActivateAbility"));
	check(DownedMontage)
	if (!DownedMontage)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Error, TEXT("启用了倒地功能但没有配置动画！！"));
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return;
	}

	UNeonCharacterMovementComponentBase* NeonCharacterMovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement());
	if (nullptr == NeonCharacterMovementComponentBase)
	{
		return;
	}

	LyraCharacter->StopAllMontage();
	NeonCharacterMovementComponentBase->ForceStopMovement();
	
	UNeonAbilityTask_PlayMontageWaitForEvent* Task = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
		this, FName(TEXT("DownedStart")), DownedMontage, FGameplayTagContainer(DownedMessageTag), 1.0f);
	if (Task)
	{
		Task->EventReceived.AddDynamic(this, &UNeonGameplayAbility_Downed::OnMontageEventReceived);
		Task->Activate();
	}

	// 监听倒地结束：自动结束该技能
	if (ULyraHealthComponent* SelfHC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
	{
		SelfHC->OnDownedEnded.AddDynamic(this, &ThisClass::OnSelfDownedEnded);
		UE_LOG(LogNeonDowned, Log, TEXT("Downed GA bound OnDownedEnded"));
	}
	
	auto PController = GetLyraPlayerControllerFromActorInfo();
	if (GetLyraPlayerControllerFromActorInfo())
	{
		PController->ServerOnNetCleanupDelegate.AddUniqueDynamic(this, &UNeonGameplayAbility_Downed::OnServerNetCleanup);
		UE_LOG(LogNeonDowned, Log, TEXT("Downed GA bound ServerOnNetCleanupDelegate"));
	}


	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_Downed::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                             const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    UE_LOG(LogNeonDowned, Log, TEXT("Downed GA EndAbility"));
    if (auto CurrentCharacter = GetLyraCharacterFromActorInfo())
    {
        if (USkeletalMeshComponent* Mesh = CurrentCharacter->GetMesh())
        {
            if (UAnimInstance* AnimInstance = Mesh->GetAnimInstance())
            {
                if (DownedMontage && AnimInstance->Montage_IsPlaying(DownedMontage))
                {
                    UE_LOG(LogNeonDowned, Log, TEXT("Downed GA stop DownedMontage on End"));
                    AnimInstance->Montage_Stop(0.0f, DownedMontage);
                }
            }
        }
    }
    if (StandUpMontage)
    {
        UNeonAbilityTask_PlayMontageWaitForEvent* Task = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
            this, FName(TEXT("DownedStandUp")), StandUpMontage, FGameplayTagContainer(), 1.0f);
        if (Task)
        {
            Task->Activate();
        }
    }

	if (ULyraHealthComponent* SelfHC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
	{
		SelfHC->OnDownedEnded.RemoveDynamic(this, &ThisClass::OnSelfDownedEnded);
		UE_LOG(LogNeonDowned, Log, TEXT("Downed GA unbound OnDownedEnded"));
	}

	auto PController = GetLyraPlayerControllerFromActorInfo();
	if (GetLyraPlayerControllerFromActorInfo())
	{
		PController->ServerOnNetCleanupDelegate.RemoveDynamic(this, &UNeonGameplayAbility_Downed::OnServerNetCleanup);
		UE_LOG(LogNeonDowned, Log, TEXT("Downed GA unbound ServerOnNetCleanupDelegate"));
	}
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UNeonGameplayAbility_Downed::OnTick(float DeltaTime)
{
	// 心跳
	if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(CurrentActorInfo->AvatarActor.Get()))
	{
		if (UNeonCharacterMovementComponentBase* NeonCharacterMovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement()))
		{
			NeonCharacterMovementComponentBase->ForceStopMovement();
		}
	}
	
    if (auto CurrentCharacter = GetLyraCharacterFromActorInfo())
    {
        if (USkeletalMeshComponent* Mesh = CurrentCharacter->GetMesh())
        {
            if (UAnimInstance* AnimInstance = Mesh->GetAnimInstance())
            {
                if (!AnimInstance->GetActiveInstanceForMontage(DownedMontage))
                {
                    UE_LOG(LogNeonDowned, Verbose, TEXT("Downed GA restarting montage"));
                    UNeonAbilityTask_PlayMontageWaitForEvent* Task = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
                        this, FName(TEXT("DownedStart")), DownedMontage, FGameplayTagContainer(), 1.0f, FName(TEXT("Loop")));
                    if (Task)
                    {
                        Task->Activate();
                    }
                }
            }
        }
    }
    return Super::OnTick(DeltaTime);
}

void UNeonGameplayAbility_Downed::OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData)
{
	// 监听倒地动画事件
	if (EventTag == DownedMessageTag)
	{
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(DownedMessageTag, FGameplayEventData());
	}
}

void UNeonGameplayAbility_Downed::OnSelfDownedEnded(ULyraHealthComponent* InHealth)
{
	UE_LOG(LogNeonDowned, Log, TEXT("Downed GA OnSelfDownedEnded"));
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
