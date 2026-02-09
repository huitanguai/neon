// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAbilityAction_PlayMontage.h"
#include "Engine/World.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "Animation/AnimMontage.h"
#include "Item/Ability/Interact/NeonGameplayAbility_Interact.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"



#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAbilityAction_PlayMontage)


void UInteractAbilityAction_PlayMontage::StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UWorld* World = Ability->GetWorld();
	if (nullptr == World)
	{
		return;
	}

	UNeonGameplayAbility_Interact* InteractAbility = Cast<UNeonGameplayAbility_Interact>(Ability);
	if (nullptr == InteractAbility)
	{
		return;
	}

	if (nullptr == InteractMontage)
	{
		InteractAbility->ActionEndAbility();
		return;
	}

	HasEnd = false;
	UAbilityTask_PlayMontageAndWait* PlayMontageAndWaitTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(InteractAbility, NAME_None, InteractMontage);
	if (bPlayCompletedEndAbility)
	{
		PlayMontageAndWaitTask->OnCompleted.AddUniqueDynamic(InteractAbility, &UNeonGameplayAbility_Interact::ActionEndAbility);
	}
	PlayMontageAndWaitTask->OnCancelled.AddUniqueDynamic(InteractAbility, &UNeonGameplayAbility_Interact::ActionCancelAbility);
	PlayMontageAndWaitTask->OnInterrupted.AddUniqueDynamic(InteractAbility, &UNeonGameplayAbility_Interact::ActionCancelAbility);
	PlayMontageAndWaitTask->ReadyForActivation();
	float MontageTime = InteractMontage->GetPlayLength() * 1.1f;
	TWeakObjectPtr<UInteractAbilityAction_PlayMontage> WeakThis = MakeWeakObjectPtr(this);
	TWeakObjectPtr<UNeonGameplayAbility_Interact> WeakInteractAbility = MakeWeakObjectPtr(InteractAbility);
	TWeakObjectPtr<UAbilityTask_PlayMontageAndWait> WeakPlayMontageAndWaitTask = MakeWeakObjectPtr(PlayMontageAndWaitTask);
	World->GetTimerManager().ClearTimer(PlayMontageTimerHandle);
	World->GetTimerManager().SetTimer(PlayMontageTimerHandle,
		[WeakThis, WeakInteractAbility, WeakPlayMontageAndWaitTask]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->OnPlayMontageTimeReached(WeakInteractAbility, WeakPlayMontageAndWaitTask);
			}

		}, MontageTime, false);
}

void UInteractAbilityAction_PlayMontage::EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	HasEnd = true;
}

void UInteractAbilityAction_PlayMontage::OnPlayMontageTimeReached(TWeakObjectPtr<UNeonGameplayAbility_Interact> WeakInteractAbility, TWeakObjectPtr<UAbilityTask_PlayMontageAndWait> WeakPlayMontageAndWaitTask)
{
	if (WeakPlayMontageAndWaitTask.IsValid())
	{
		WeakPlayMontageAndWaitTask->EndTask();
	}
	if (WeakInteractAbility.IsValid() && !HasEnd)
	{
		WeakInteractAbility->ActionEndAbility();
	}
}
