// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAbilityAction_DoItemInteract.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Item/ItemManagerSubsystem.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "Item/Ability/Interact/NeonGameplayAbility_Interact.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAbilityAction_DoItemInteract)



void UInteractAbilityAction_DoItemInteract::StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!Ability->K2_HasAuthority())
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
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UInteractAbilityAction_DoItemInteract::StartAction ItemManagerSubsystem Is Null!!!!"));
		return;
	}

	int64 CurInteractItemUID = InteractAbility->GetCurInteractItemUID();
	ANeonItemInteractBase* InteractBase = ItemManagerSubsystem->GetItemInstance(CurInteractItemUID);
	ANeonItemInteract* InteractItem = Cast<ANeonItemInteract>(InteractBase);
	if (nullptr == InteractItem)
	{
		return;
	}
	NEON_UE_LOG(this, LogNeonItem, Log, TEXT("xuyongqi UInteractAbilityAction_DoItemInteract::StartAction "));
	InteractItem->OnInteractAbilitySuccess(InteractAbility->GetLyraCharacterFromActorInfo(), InteractAbility->GetLyraAbilitySystemComponentFromActorInfo(), InteractAbility->GetCurrentAbilitySpecHandle());
}

void UInteractAbilityAction_DoItemInteract::EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{

}
