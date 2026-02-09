// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "InteractActionBase.h"
#include "InteractAction_PickupUltCharges.generated.h"


class ALyraCharacter;
class ANeonItemInteractBase;
class ANeonItemInteract;

UCLASS(meta = (DisplayName = "战略大招"))
class NEONGAME_API UInteractAction_PickupUltCharges : public UInteractActionBase
{
	GENERATED_BODY()
	
public:	
	virtual bool CanInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character) override;

	// 结束交互时行为
	virtual void EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character) override;

private:
	bool GiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter);

	void OnGiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter);
};
