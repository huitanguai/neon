// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "InteractActionBase.h"
#include "InteractAction_PickupWeapon.generated.h"


class ALyraCharacter;
class ANeonItemInteractBase;
class ANeonItemInteract;

UCLASS(meta = (DisplayName = "拾取武器"))
class NEONGAME_API UInteractAction_PickupWeapon : public UInteractActionBase
{
	GENERATED_BODY()
	
public:	

	// 结束交互时行为
	virtual void EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character) override;

private:
	bool GiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter);

	void OnGiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter);
};
