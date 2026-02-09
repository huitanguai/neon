// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAbilityAction_SetDuration.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Engine/World.h"

#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Item/ItemManagerSubsystem.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Item/ItemInteract/BoxContain/NeonBoxContain.h"
#include "Item/ItemInteract/BoxContain/BoxContainData.h"
#include "Item/Ability/Interact/NeonGameplayAbility_Interact.h"
#include "LyraLogChannels.h"
#include "AkGameplayStatics.h"
#include "Tools/NeonLogSetting.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAbilityAction_SetDuration)



void UInteractAbilityAction_SetDuration::StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	IsCanEnd = true;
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

	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(Ability);
	if (nullptr == ItemManagerSubsystem)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UInteractAbilityAction_SetDuration::StartAction ItemManagerSubsystem Is Null!!!!"));
		return;
	}

	int64 CurInteractItemUID = InteractAbility->GetCurInteractItemUID();
	ANeonItemInteractBase* InteractBase = ItemManagerSubsystem->GetItemInstance(CurInteractItemUID);
	ANeonBoxContain* NeonBoxContain = Cast<ANeonBoxContain>(InteractBase);

	if (nullptr == NeonBoxContain)
	{
		return;
	}

	if (FMath::IsNearlyZero(Duration, 0.0001))
	{
		return;
	}

	IsCanEnd = false;
	TWeakObjectPtr<UInteractAbilityAction_SetDuration> WeakThis = MakeWeakObjectPtr(this);
	TWeakObjectPtr<UNeonGameplayAbility_Interact> WeakInteractAbility = MakeWeakObjectPtr(InteractAbility);
	World->GetTimerManager().ClearTimer(TimerHandle);
	World->GetTimerManager().SetTimer(TimerHandle,
	[WeakThis, WeakInteractAbility]()
	{
		if (WeakThis.IsValid())
		{
			WeakThis->OnTimeReached();
		}
		if (WeakInteractAbility.IsValid())
		{
			WeakInteractAbility->ActionEndAbility();
		}
	}, Duration, false);
}

void UInteractAbilityAction_SetDuration::EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	IsCanEnd = true;
	UWorld* World = Ability->GetWorld();
	if (nullptr != World)
	{	
		World->GetTimerManager().ClearTimer(TimerHandle);
	}
}

bool UInteractAbilityAction_SetDuration::CanEndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	return IsCanEnd;
}

void UInteractAbilityAction_SetDuration::OnTimeReached()
{
	IsCanEnd = true;
}
