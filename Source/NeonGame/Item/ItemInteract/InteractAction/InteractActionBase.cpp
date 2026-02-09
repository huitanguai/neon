// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractActionBase.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Character/LyraCharacter.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractActionBase)


void UInteractActionBase::Init(ANeonItemInteractBase* ItemInteract)
{
	InitAs(ItemInteract);
}

void UInteractActionBase::StartVisibleAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	StartVisibleActionAs(ItemInteract, Character);
}

void UInteractActionBase::EndVisibleAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	EndVisibleActionAs(ItemInteract, Character);
}

void UInteractActionBase::StartInteractableAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	StartInteractableActionAs(ItemInteract, Character);
}

void UInteractActionBase::EndInteractableAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	EndInteractableActionAs(ItemInteract, Character);
}

bool UInteractActionBase::CanInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	return CanInteractActionAs(ItemInteract, Character);
}

void UInteractActionBase::StartInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	StartInteractActionAs(ItemInteract, Character);
}

void UInteractActionBase::EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	EndInteractActionAs(ItemInteract, Character);
}

void UInteractActionBase::DoEnd(ANeonItemInteractBase* ItemInteract)
{
	DoEndAs(ItemInteract);
}

void UInteractActionBase::DoClear(ANeonItemInteractBase* ItemInteract)
{
	DoClearAs(ItemInteract);
}

bool UInteractActionBase::CanInteractActionAs_Implementation(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	return true;
}
