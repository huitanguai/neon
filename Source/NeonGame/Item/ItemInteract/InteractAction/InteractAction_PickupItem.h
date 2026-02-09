// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "InteractActionBase.h"
#include "InteractAction_PickupItem.generated.h"


class ALyraCharacter;
class ANeonItemInteractBase;
class ANeonItemInteract;

UCLASS(meta = (DisplayName = "拾取物品"))
class NEONGAME_API UInteractAction_PickupItem : public UInteractActionBase
{
	GENERATED_BODY()
	
public:	

	// 结束交互时行为
	virtual void EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character) override;

protected:
	/// 拾取数量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Config)
	int32 PickupAmount{ 1 };

private:
	bool GiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter);

	void OnGiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter);

};
