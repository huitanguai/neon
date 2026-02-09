// Copyright Epic Games, Inc. All Rights Reserved.

#include "InteractActions.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Character/LyraCharacter.h"
#include "Item/ItemInteract/InteractAction/InteractActionBase.h"
#include "Item/ItemInteract/InteractCondition/InteractConditionBase.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(InteractActions)

void UInteractActions::Init(ANeonItemInteractBase* ItemInteract)
{
	for (auto& i : ConditionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->Init(ItemInteract);
	}

	for (auto& i : ExecConditionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->Init(ItemInteract);
	}

	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->Init(ItemInteract);
	}
}

void UInteractActions::CollectData(ANeonItemInteractBase* ItemInteract,ALyraCharacter* Character)
{
	for (auto& i : ConditionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->CollectData(ItemInteract, Character);
	}

	for (auto& i : ExecConditionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->CollectData(ItemInteract, Character);
	}
}

bool UInteractActions::VerifyCondition( ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	for (auto& i : ConditionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		if (!i->VerifyCondition(ItemInteract, Character))
		{
			return false;
		}
	}

	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		if (!i->CanInteractAction(ItemInteract, Character))
		{
			return false;
		}
	}
	return true;
}

bool UInteractActions::VerifyExecCondition(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	for (auto& i : ExecConditionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		if (!i->VerifyCondition(ItemInteract, Character))
		{
			return false;
		}
	}
	return true;
}

void UInteractActions::StartVisibleAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->StartVisibleAction(ItemInteract, Character);
	}
}

void UInteractActions::EndVisibleAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->EndVisibleAction(ItemInteract, Character);
	}
}

void UInteractActions::StartInteractableAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->StartInteractableAction(ItemInteract, Character);
	}
}

void UInteractActions::EndInteractableAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->EndInteractableAction(ItemInteract, Character);
	}
}

void UInteractActions::StartInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->StartInteractAction(ItemInteract, Character);
	}
}

void UInteractActions::EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->EndInteractAction(ItemInteract, Character);
	}
}

void UInteractActions::DoEnd(ANeonItemInteractBase* ItemInteract)
{
	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->DoEnd(ItemInteract);
	}
}

void UInteractActions::DoClear(ANeonItemInteractBase* ItemInteract)
{
	for (auto& i : ConditionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->DoClear(ItemInteract);
	}

	for (auto& i : ExecConditionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->DoClear(ItemInteract);
	}

	for (auto& i : ActionList)
	{
		if (nullptr == i)
		{
			continue;
		}
		i->DoClear(ItemInteract);
	}
}
