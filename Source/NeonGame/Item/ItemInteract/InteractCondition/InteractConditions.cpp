// Copyright Epic Games, Inc. All Rights Reserved.


#include "InteractConditionBase.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Character/LyraCharacter.h"



#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractConditions)



void UInteractConditions::CollectData( ANeonItemInteractBase* ItemInteract,  ALyraCharacter* Character)
{

}

bool UInteractConditions::VerifyCondition( ANeonItemInteractBase* ItemInteract,  ALyraCharacter* Character)
{
	return true;
}
