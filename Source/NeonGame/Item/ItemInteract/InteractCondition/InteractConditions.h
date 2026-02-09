// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "UObject/Object.h"

#include "InteractConditions.generated.h"


class ALyraCharacter;
class ANeonItemInteractBase;


UCLASS(Blueprintable)
class NEONGAME_API UInteractConditions : public UObject
{
	GENERATED_BODY()
	
public:	

	// 收集数据
	void CollectData(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 验证条件
	bool VerifyCondition(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);
};
