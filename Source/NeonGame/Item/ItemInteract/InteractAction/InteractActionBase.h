// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "UObject/Object.h"
#include "InteractActionBase.generated.h"


class ALyraCharacter;
class ANeonItemInteractBase;

UCLASS(Blueprintable, EditInlineNew)
class NEONGAME_API UInteractActionBase : public UObject
{
	GENERATED_BODY()
	
public:	
	// 初始化
	virtual void Init(ANeonItemInteractBase* ItemInteract);

	// 进入可视范围的行为 --非DS
	virtual void StartVisibleAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 离开可视范围的行为 --非DS
	virtual void EndVisibleAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 进入可交互范围的行为 --非DS
	virtual void StartInteractableAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 离开可交互范围的行为 --非DS
	virtual void EndInteractableAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 能否交互行为
	virtual bool CanInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 开始交互时行为 --非DS
	virtual void StartInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 结束交互时行为
	virtual void EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 交互物件销毁时行为
	virtual void DoEnd(ANeonItemInteractBase* ItemInteract);

	// 清理
	virtual void DoClear(ANeonItemInteractBase* ItemInteract);

	UFUNCTION(BlueprintImplementableEvent)
	void InitAs(ANeonItemInteractBase* ItemInteract);

	// 非DS
	UFUNCTION(BlueprintImplementableEvent)
	void StartVisibleActionAs(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 非DS
	UFUNCTION(BlueprintImplementableEvent)
	void EndVisibleActionAs(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 非DS
	UFUNCTION(BlueprintImplementableEvent)
	void StartInteractableActionAs(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 非DS
	UFUNCTION(BlueprintImplementableEvent)
	void EndInteractableActionAs(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);
	
	UFUNCTION(BlueprintNativeEvent)
	bool CanInteractActionAs(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 非DS
	UFUNCTION(BlueprintImplementableEvent)
	void StartInteractActionAs(ANeonItemInteractBase* ItemInteract,  ALyraCharacter* Character);

	UFUNCTION(BlueprintImplementableEvent)
	void EndInteractActionAs( ANeonItemInteractBase* ItemInteract,  ALyraCharacter* Character);

	UFUNCTION(BlueprintImplementableEvent)
	void DoEndAs(ANeonItemInteractBase* ItemInteract);

	UFUNCTION(BlueprintImplementableEvent)
	void DoClearAs(ANeonItemInteractBase* ItemInteract);
};
