// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAbilityAction_BoxReadBar.h"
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


#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAbilityAction_BoxReadBar)



void UInteractAbilityAction_BoxReadBar::StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	IsReadBaring = false;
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
	int32 ConfigID = InteractAbility->GetCurConfigID();
	const FBoxContainData* BoxContainData = UNeonBlueprintFunctionLibrary::GetFBoxContainDataByID(ConfigID);
	
	if (nullptr == BoxContainData)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UInteractAbilityAction_BoxReadBar::StartAction Invalid ConfigID: %d"), ConfigID);
		return;
	}

	if (BoxContainData->ReadBarTime <= 0.001f)
	{
		return;
	}

	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(Ability);
	if (nullptr == ItemManagerSubsystem)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UInteractAbilityAction_BoxReadBar::StartAction ItemManagerSubsystem Is Null!!!!"));
		return;
	}

	int64 CurInteractItemUID = InteractAbility->GetCurInteractItemUID();
	ANeonItemInteractBase* InteractBase = ItemManagerSubsystem->GetItemInstance(CurInteractItemUID);
	ANeonBoxContain* NeonBoxContain = Cast<ANeonBoxContain>(InteractBase);

	if (nullptr == NeonBoxContain)
	{
		return;
	}

	IsReadBaring = true;
	TWeakObjectPtr<UInteractAbilityAction_BoxReadBar> WeakThis = MakeWeakObjectPtr(this);
	TWeakObjectPtr<UNeonGameplayAbility_Interact> WeakInteractAbility = MakeWeakObjectPtr(InteractAbility);
	World->GetTimerManager().ClearTimer(ReadBarTimerHandle);
	World->GetTimerManager().SetTimer(ReadBarTimerHandle, 
		[WeakThis, WeakInteractAbility]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->OnReadBarTimeReached();
			}
			if (WeakInteractAbility.IsValid())
			{
				WeakInteractAbility->ActionEndAbility();
			}
		}, BoxContainData->ReadBarTime, false);
	ENetMode NetMode = World->GetNetMode();
	if (NetMode != ENetMode::NM_DedicatedServer)
	{
		NeonBoxContain->StartReadBar(BoxContainData->ReadBarTime);
		if (!BoxContainData->ReadBarSound.IsNull())
		{
			UAkGameplayStatics::PostEvent(BoxContainData->ReadBarSound.LoadSynchronous(), nullptr, 0, FOnAkPostEventCallback());
		}
	}
}

void UInteractAbilityAction_BoxReadBar::EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	IsReadBaring = false;
	UWorld* World = Ability->GetWorld();
	if (nullptr != World)
	{	
		World->GetTimerManager().ClearTimer(ReadBarTimerHandle);
	}

	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(Ability);
	if (nullptr == ItemManagerSubsystem)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UInteractAbilityAction_BoxReadBar::StartAction ItemManagerSubsystem Is Null!!!!"));
		return;
	}
	UNeonGameplayAbility_Interact* InteractAbility = Cast<UNeonGameplayAbility_Interact>(Ability);
	if (nullptr == InteractAbility)
	{
		return;
	}

	int64 CurInteractItemUID = InteractAbility->GetCurInteractItemUID();
	ANeonItemInteractBase* InteractBase = ItemManagerSubsystem->GetItemInstance(CurInteractItemUID);
	ANeonBoxContain* NeonBoxContain = Cast<ANeonBoxContain>(InteractBase);

	if (nullptr == NeonBoxContain)
	{
		return;
	}

	ENetMode NetMode = World->GetNetMode();
	if (NetMode != ENetMode::NM_DedicatedServer)
	{
		NeonBoxContain->EndReadBar();
	}
}

bool UInteractAbilityAction_BoxReadBar::CanEndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	return !IsReadBaring;
}

void UInteractAbilityAction_BoxReadBar::OnReadBarTimeReached()
{
	IsReadBaring = false;
}
