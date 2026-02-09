// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractConditionBase.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Character/LyraCharacter.h"



#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractConditionBase)


void UInteractConditionBase::Init(ANeonItemInteractBase* ItemInteract)
{
	InitAs(ItemInteract);
}

void UInteractConditionBase::CollectData(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	CollectDataAs(ItemInteract, Character);
}

bool UInteractConditionBase::VerifyCondition( ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	return VerifyConditionAs(ItemInteract, Character);
}

void UInteractConditionBase::DoClear(ANeonItemInteractBase* ItemInteract)
{
	DoClearAs(ItemInteract);
}

bool UInteractConditionBase::VerifyConditionAs_Implementation(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	return true;
}

