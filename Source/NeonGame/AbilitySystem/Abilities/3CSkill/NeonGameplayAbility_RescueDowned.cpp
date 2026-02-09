// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_RescueDowned.h"

#include "TimerManager.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "Character/LyraHealthComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Character/LyraCharacter.h"
#include "Engine/World.h"
#include "System/Asset/NeonAssetManager.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_RescueDowned)

UNeonGameplayAbility_RescueDowned::UNeonGameplayAbility_RescueDowned(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	IsTickOnBegin = true;
	IsTickEveryFrame = true;
}

bool UNeonGameplayAbility_RescueDowned::HasMovementInput() const
{
	const ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (!LyraCharacter)
	{
		return false;
	}

	if (const UNeonCharacterMovementComponentBase* MoveComp = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement()))
	{
		if (IsLocallyControlled())
		{
			return MoveComp->HasValidPlayerInput();
		}
		return MoveComp->Velocity.SizeSquared2D() > 1.0f;
	}

	return !LyraCharacter->GetLastInputMove().IsNearlyZero(0.0001f);
}

void UNeonGameplayAbility_RescueDowned::PlayRescueMontage(UAnimMontage* Montage, FName StartSection)
{
	if (!Montage)
	{
		return;
	}

	ULyraAbilitySystemComponent* ASC = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo());
	if (!ASC)
	{
		return;
	}

	float StartPosition = 0.0f;
	if (StartSection != NAME_None)
	{
		const int32 SectionIndex = Montage->GetSectionIndex(StartSection);
		if (SectionIndex != INDEX_NONE)
		{
			float EndPosition = 0.0f;
			Montage->GetSectionStartAndEndTime(SectionIndex, StartPosition, EndPosition);
		}
	}

	FPredictionMontageInfo MontageInfo;
	MontageInfo.LocalID = ++PredictionMontageLocalID;
	MontageInfo.AnimMontage = Montage;
	MontageInfo.PlayRate = 1.0f;
	MontageInfo.Position = StartPosition;
	MontageInfo.BlendTime = -1.0f;
	MontageInfo.bIgnoreMotionBlend = false;
	MontageInfo.bNetStopAll = false;
	ASC->PlayPredictionMontage(MontageInfo);
}

void UNeonGameplayAbility_RescueDowned::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                        const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
	{
		if (UNeonCharacterMovementComponentBase* MoveComp = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement()))
		{
			MoveComp->SetRescueDownedInputMode(true);
		}
	}

	ULyraHealthComponent* SelfHC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo());
	if (!SelfHC)
	{
		UE_LOG(LogNeonDowned, Warning, TEXT("RescueDowned GA missing SelfHC"));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
		return;
	}

	if (IsLocallyControlled())
	{
		ULyraHealthComponent* LocalTarget = SelfHC->GetLocalRescueTarget();
		if (!LocalTarget)
		{
			// CanActivate里面有判断过，这里一般不会走
			UE_LOG(LogNeonDowned, Warning, TEXT("RescueDowned GA missing LocalTarget"));
			EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
			return;
		}
		TargetHealth = LocalTarget;
		UE_LOG(LogNeonDowned, Log, TEXT("RescueDowned GA start target=%s"), *GetNameSafe(TargetHealth->GetOwner()));
		TargetHealth->OnDownedEnded.AddUniqueDynamic(this, &ThisClass::OnRescueTargetDownedEnded);
		// 通过自身组件的Server RPC请求服务器开启目标救援（避免客户端直接调用他人组件的ServerRPC）
		SelfHC->ServerRequestStartRescue(TargetHealth->GetOwner());
		// 监听松开
		WaitInputReleaseTask = UAbilityTask_WaitInputRelease::WaitInputRelease(this, false);
		if (WaitInputReleaseTask)
		{
			WaitInputReleaseTask->OnRelease.AddUniqueDynamic(this, &ThisClass::OnRescueInputRelease);
			WaitInputReleaseTask->ReadyForActivation();
			UE_LOG(LogNeonDowned, Log, TEXT("RescueDowned GA waiting input release"));
		}
	}

	if (IsLocallyControlled())
	{
		bLastHasMovementInput = HasMovementInput();
		PlayRescueMontage(bLastHasMovementInput ? RescueWalkMontage.LoadSynchronous() : RescueMontage.LoadSynchronous(), NAME_None);

		if (TargetHealth.IsValid())
		{
			SelfHC->ServerRequestSetRescueDragMoving(TargetHealth->GetOwner(), bLastHasMovementInput);
		}
	}
}

bool UNeonGameplayAbility_RescueDowned::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                           const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (IsLocallyControlled())
	{
		ULyraHealthComponent* SelfHC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo());
		if (!SelfHC)
		{
			return false;
		}
		ULyraHealthComponent* LocalTarget = SelfHC->GetLocalRescueTarget();
		if (!LocalTarget)
		{
			return false;
		}
	}

	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonGameplayAbility_RescueDowned::OnRescueInputRelease(float TimeHeld)
{
	UE_LOG(LogNeonDowned, Log, TEXT("RescueDowned GA input release TimeHeld=%.2f"), TimeHeld);
	StartRescueEnding(true);
}

bool UNeonGameplayAbility_RescueDowned::OnTick(float DeltaTime)
{
	if (!IsActive() || bRescueEnding || !IsLocallyControlled())
	{
		return Super::OnTick(DeltaTime);
	}

	const bool bHasMovementInputNow = HasMovementInput();
	if (bHasMovementInputNow != bLastHasMovementInput)
	{
		if (bHasMovementInputNow)
		{
			PlayRescueMontage(RescueWalkMontage.LoadSynchronous(), NAME_None);
		}
		else
		{
			PlayRescueMontage(RescueMontage.LoadSynchronous(), RescueLoopSectionName);
		}

		if (TargetHealth.IsValid())
		{
			if (ULyraHealthComponent* SelfHC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
			{
				SelfHC->ServerRequestSetRescueDragMoving(TargetHealth->GetOwner(), bHasMovementInputNow);
			}
		}
		bLastHasMovementInput = bHasMovementInputNow;
	}

	return Super::OnTick(DeltaTime);
}

void UNeonGameplayAbility_RescueDowned::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                   const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	UE_LOG(LogNeonDowned, Log, TEXT("RescueDowned GA EndAbility cancelled=%d"), bWasCancelled ? 1 : 0);

	if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
	{
		if (UNeonCharacterMovementComponentBase* MoveComp = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement()))
		{
			MoveComp->SetRescueDownedInputMode(false);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RescueEndTimerHandle);
	}

	if (WaitInputReleaseTask)
	{
		WaitInputReleaseTask->OnRelease.Clear();
		WaitInputReleaseTask = nullptr;
	}

	if (TargetHealth.IsValid())
	{
		if (ULyraHealthComponent* SelfHC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
		{
			SelfHC->ServerRequestSetRescueDragMoving(TargetHealth->GetOwner(), false);
		}

		if (bWasCancelled)
		{
			if (ULyraHealthComponent* SelfHC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
			{
				SelfHC->ServerRequestStopRescue(TargetHealth->GetOwner());
			}
		}
		TargetHealth->OnDownedEnded.RemoveDynamic(this, &ThisClass::OnRescueTargetDownedEnded);
		TargetHealth = nullptr;
	}

	bRescueEnding = false;
	bRescueEndingCancelled = false;
	bLastHasMovementInput = false;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_RescueDowned::OnRescueTargetDownedEnded(ULyraHealthComponent* InHealth)
{
	// 目标结束倒地：自动结束救援技能
	UE_LOG(LogNeonDowned, Log, TEXT("RescueDowned GA target downed ended"));
	StartRescueEnding(false);
}

void UNeonGameplayAbility_RescueDowned::StartRescueEnding(bool bWasCancelled)
{
	if (bRescueEnding)
	{
		return;
	}

	bRescueEnding = true;
	bRescueEndingCancelled = bWasCancelled;

	if (WaitInputReleaseTask)
	{
		WaitInputReleaseTask->OnRelease.Clear();
		WaitInputReleaseTask = nullptr;
	}

	if (TargetHealth.IsValid())
	{
		TargetHealth->OnDownedEnded.RemoveDynamic(this, &ThisClass::OnRescueTargetDownedEnded);

		if (ULyraHealthComponent* SelfHC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
		{
			SelfHC->ServerRequestSetRescueDragMoving(TargetHealth->GetOwner(), false);
		}

		if (bWasCancelled)
		{
			if (ULyraHealthComponent* SelfHC = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
			{
				SelfHC->ServerRequestStopRescue(TargetHealth->GetOwner());
			}
		}
		TargetHealth = nullptr;
	}

	UAnimMontage* EndMontage = RescueEndMontage.LoadSynchronous();
	if (EndMontage)
	{
		PlayRescueMontage(EndMontage, NAME_None);
	}

	float EndDuration = EndMontage ? EndMontage->GetPlayLength() : 0.0f;
	UWorld* World = GetWorld();
	if (World && EndDuration > 0.0f)
	{
		World->GetTimerManager().ClearTimer(RescueEndTimerHandle);
		World->GetTimerManager().SetTimer(RescueEndTimerHandle, this, &ThisClass::OnRescueEndTimerExpired, EndDuration, false);
	}
	else
	{
		OnRescueEndTimerExpired();
	}
}

void UNeonGameplayAbility_RescueDowned::OnRescueEndTimerExpired()
{
	if (!IsActive())
	{
		return;
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, bRescueEndingCancelled);
}
