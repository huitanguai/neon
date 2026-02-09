// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "NeonItemInteract_UltCharges.generated.h"



class APawn;
class UObject;
class ALyraCharacter;


UCLASS(Blueprintable,BlueprintType)
class NEONGAME_API ANeonItemInteract_UltCharges : public ANeonItemInteract
{
	GENERATED_BODY()
	
public:	
	//获得物品回调
	virtual void OnAddItem(ALyraCharacter* ReceCharacter, int32 AddItemID, int32 Amount) override;
};
