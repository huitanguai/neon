// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "UObject/Object.h"
#include "InteractConditionBase.generated.h"


class ALyraCharacter;
class ANeonItemInteractBase;


UCLASS(Blueprintable, EditInlineNew, Abstract)
class NEONGAME_API UInteractConditionBase : public UObject
{
	GENERATED_BODY()
	
public:	
	virtual void Init(ANeonItemInteractBase* ItemInteract);

	// 收集数据
	virtual void CollectData(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 验证条件
	virtual bool VerifyCondition(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	virtual void DoClear(ANeonItemInteractBase* ItemInteract);

	UFUNCTION(BlueprintImplementableEvent)
	void InitAs(ANeonItemInteractBase* ItemInteract);

	UFUNCTION(BlueprintImplementableEvent)
	void CollectDataAs(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	UFUNCTION(BlueprintNativeEvent)
	bool VerifyConditionAs(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	UFUNCTION(BlueprintImplementableEvent)
	void DoClearAs(ANeonItemInteractBase* ItemInteract);
};
