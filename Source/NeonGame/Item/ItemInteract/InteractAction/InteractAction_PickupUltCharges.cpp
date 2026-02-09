// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractAction_PickupUltCharges.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerController.h"
#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "AbilitySystem/Abilities/Ultimate/SkillBar/NeonSkillBarComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractAction_PickupUltCharges)

bool UInteractAction_PickupUltCharges::CanInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	if (nullptr == Character) return false;
	AController* PC = Character->GetController();
	if (!IsValid(PC)) return false;
	UNeonSkillBarComponent* SkillBarComponent = PC->FindComponentByClass<UNeonSkillBarComponent>();
	if (!IsValid(SkillBarComponent)) return false;
	return !SkillBarComponent->IsMaxUltCharges();
}

void UInteractAction_PickupUltCharges::EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	if (nullptr == ItemInteract) return;
	if (nullptr == Character) return;
	ENetMode NetMode = Character->GetNetMode();
	if (ENetMode::NM_Client == NetMode) return;
	ANeonItemInteract* ItemInteractPtr = Cast<ANeonItemInteract>(ItemInteract);
	if (nullptr == ItemInteractPtr) return;
	if (ItemInteractPtr->IsEmpty()) return;
	if (GiveItem(ItemInteractPtr, Character))
	{
		OnGiveItem(ItemInteractPtr, Character);
	}
}

bool UInteractAction_PickupUltCharges::GiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter)
{
	if (nullptr == ItemInteract) return false;
	if (!IsValid(ReceCharacter)) return false;
	ALyraPlayerController* LPC = ReceCharacter->GetLyraPlayerController();
	if (!IsValid(LPC)) return false;
	UNeonSkillBarComponent* SkillBarComponent = LPC->FindComponentByClass<UNeonSkillBarComponent>();
	if (!IsValid(SkillBarComponent)) return false;
	if (SkillBarComponent->IsMaxUltCharges()) return false;
	SkillBarComponent->PickupRecoverUltCharges();
	ItemInteract->NotifyClientAddItem(ReceCharacter, ItemInteract->GetID(), 1);
	return true;
}

void UInteractAction_PickupUltCharges::OnGiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter)
{
	if (nullptr == ItemInteract) return;
	if (nullptr == ReceCharacter) return;
	ItemInteract->OnGiveItem(ReceCharacter);
}
