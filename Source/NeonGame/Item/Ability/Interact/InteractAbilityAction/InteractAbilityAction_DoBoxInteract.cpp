// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAbilityAction_DoBoxInteract.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Item/ItemManagerSubsystem.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Item/ItemInteract/BoxContain/NeonBoxContain.h"
#include "Item/ItemInteract/BoxContain/BoxContainData.h"
#include "Item/Ability/Interact/NeonGameplayAbility_Interact.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAbilityAction_DoBoxInteract)



void UInteractAbilityAction_DoBoxInteract::StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	HasDoInteract = false;
	//if (!Ability->K2_HasAuthority())
	//{
	//	return;
	//}

	UNeonGameplayAbility_Interact* InteractAbility = Cast<UNeonGameplayAbility_Interact>(Ability);
	if (nullptr == InteractAbility)
	{
		return;
	}
	if (!IsOnlyStartAction)
	{
		int32 ConfigID = InteractAbility->GetCurConfigID();
		const FBoxContainData* BoxContainData = UNeonBlueprintFunctionLibrary::GetFBoxContainDataByID(ConfigID);
		float TempReadBarTime = 0.f;
		if (nullptr != BoxContainData)
		{
			TempReadBarTime = BoxContainData->ReadBarTime;
		}
		else
		{
			NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UInteractAbilityAction_BoxReadBar::StartAction Invalid ConfigID: %d"), ConfigID);
		}

		if (TempReadBarTime > 0.001f)
		{
			return;
		}
	}
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(Ability);
	if (nullptr == ItemManagerSubsystem)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UInteractAbilityAction_DoBoxInteract::StartAction ItemManagerSubsystem Is Null!!!!"));
		return;
	}

	int64 CurInteractItemUID = InteractAbility->GetCurInteractItemUID();
	ANeonItemInteractBase* InteractBase = ItemManagerSubsystem->GetItemInstance(CurInteractItemUID);
	ANeonBoxContain* NeonBoxContain = Cast<ANeonBoxContain>(InteractBase);
	if (nullptr == NeonBoxContain)
	{
		return;
	}
	HasDoInteract = true;
	NeonBoxContain->OnInteractAbilitySuccess(InteractAbility->GetLyraCharacterFromActorInfo(), InteractAbility->GetLyraAbilitySystemComponentFromActorInfo(), InteractAbility->GetCurrentAbilitySpecHandle());
}

void UInteractAbilityAction_DoBoxInteract::EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (HasDoInteract)
	{
		return;
	}

	if (IsOnlyStartAction)
	{
		return;
	}

	if (bWasCancelled)
	{
		return;
	}

	//if (!Ability->K2_HasAuthority())
	//{
	//	return;
	//}

	UNeonGameplayAbility_Interact* InteractAbility = Cast<UNeonGameplayAbility_Interact>(Ability);
	if (nullptr == InteractAbility)
	{
		return;
	}

	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(Ability);
	if (nullptr == ItemManagerSubsystem)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UInteractAbilityAction_DoBoxInteract::EndAction ItemManagerSubsystem Is Null!!!!"));
		return;
	}

	int64 CurInteractItemUID = InteractAbility->GetCurInteractItemUID();
	ANeonItemInteractBase* InteractBase = ItemManagerSubsystem->GetItemInstance(CurInteractItemUID);
	ANeonBoxContain* NeonBoxContain = Cast<ANeonBoxContain>(InteractBase);
	if (nullptr == NeonBoxContain)
	{
		return;
	}

	NeonBoxContain->OnInteractAbilitySuccess(InteractAbility->GetLyraCharacterFromActorInfo(), InteractAbility->GetLyraAbilitySystemComponentFromActorInfo(), InteractAbility->GetCurrentAbilitySpecHandle());
}
