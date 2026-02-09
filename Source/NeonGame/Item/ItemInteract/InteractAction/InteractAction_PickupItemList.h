// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "InteractActionBase.h"
#include "InteractAction_PickupItemList.generated.h"


class ALyraCharacter;
class ANeonItemInteractBase;
class ANeonItemInteract;

UCLASS(meta = (DisplayName = "拾取物品列表"))
class NEONGAME_API UInteractAction_PickupItemList : public UInteractActionBase
{
	GENERATED_BODY()
	
public:	

	// 结束交互时行为
	virtual void EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character) override;

protected:
	/// 物品ID:对应的数量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Config)
	TMap<int32, int32> AddItemList;

private:
	bool GiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter);

	bool PickUpAddItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter);

	void OnGiveItem(ANeonItemInteract* ItemInteract, ALyraCharacter* ReceCharacter);


};
