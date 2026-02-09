// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonProjectileBarComponent.h"

#include "Player/LyraPlayerController.h"
#include "LyraEquipmentManagerComponent.h"
#include "Character/LyraCharacter.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Item/NeonItemGlobalGameSetting.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Weapons/NeonProjectileWeaponInstance.h"


void UNeonProjectileBarComponent::BeginPlay()
{	
	Super::BeginPlay();
}

void UNeonProjectileBarComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

// Sets default values for this component's properties
UNeonProjectileBarComponent::UNeonProjectileBarComponent()
{
	SetIsReplicatedByDefault(true);
}

void UNeonProjectileBarComponent::SetActiveSlotIndexForEquipInner(int32 Index,bool bForceChangeOldToBack)
{
	if (Slots.IsValidIndex(Index) && (ActiveSlotIndex != Index))
	{
		if (ULyraEquipmentManagerComponent* EquipmentManager = FindEquipmentManager())
		{
			ULyraEquipmentInstance* EquipInstance = EquipmentManager->GetBarEquipmentIntance(
				this,Index);
			if (EquipInstance)
			{
				EquipmentManager->Client_PushEquipment(
					ENeonEquipmentStackID::MainHand,
					ENeonEquipmentStackSource::ProjectileBar,
					this, Index, Slots[Index],
					EquipInstance,bForceChangeOldToBack);
			}
		}
	}
	Super::SetActiveSlotIndexForEquipInner(Index,bForceChangeOldToBack);
}

void UNeonProjectileBarComponent::RefreshEquipItemState(int32 ActiveIndex, ULyraEquipmentInstance* ItemInstance)
{
	Super::RefreshEquipItemState(ActiveIndex,  ItemInstance);
}

void UNeonProjectileBarComponent::RefreshUnequipItemState()
{
	Super::RefreshUnequipItemState();
}

void UNeonProjectileBarComponent::Client_PopProjectileBar_Implementation()
{
	ALyraCharacter* OwnerCharacter = GetPawn<ALyraCharacter>();
	if (!IsValid(OwnerCharacter)) return;
	if (ULyraEquipmentManagerComponent* EquipmentManagerComp = OwnerCharacter->GetEquipmentManagerComponent())
	{
		EquipmentManagerComp->Client_PopEquipment(ENeonEquipmentStackID::MainHand, ENeonEquipmentStackSource::ProjectileBar);
	}
}

