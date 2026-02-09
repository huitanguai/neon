// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "UObject/Object.h"
#include "InteractActions.generated.h"


class ALyraCharacter;
class ANeonItemInteractBase;
class UInteractActionBase;
class UInteractConditionBase;

UCLASS(Blueprintable, EditInlineNew, meta = (DisplayName = "交互行为"))
class NEONGAME_API UInteractActions : public UObject
{
	GENERATED_BODY()
	
public:	

	UFUNCTION(BlueprintCallable)
	void Init(ANeonItemInteractBase* ItemInteract);

	// 收集数据
	UFUNCTION(BlueprintCallable)
	void CollectData(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 验证条件
	UFUNCTION(BlueprintCallable)
	bool VerifyCondition(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	// 验证执行条件
	UFUNCTION(BlueprintCallable)
	bool VerifyExecCondition(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	void StartVisibleAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	void EndVisibleAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	void StartInteractableAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	void EndInteractableAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	UFUNCTION(BlueprintCallable)
	void StartInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	UFUNCTION(BlueprintCallable)
	void EndInteractAction(ANeonItemInteractBase* ItemInteract, ALyraCharacter* Character);

	UFUNCTION(BlueprintCallable)
	void DoEnd(ANeonItemInteractBase* ItemInteract);

	UFUNCTION(BlueprintCallable)
	void DoClear(ANeonItemInteractBase* ItemInteract);

	/// 描述
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Display;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, meta = (DisplayName = "条件列表"))
	TArray<TObjectPtr<UInteractConditionBase>> ConditionList;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, meta = (DisplayName = "执行条件列表"))
	TArray<TObjectPtr<UInteractConditionBase>> ExecConditionList;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, meta = (DisplayName = "行为列表"))
	TArray<TObjectPtr<UInteractActionBase>> ActionList;
};
