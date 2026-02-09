// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask_WaitTargetData.h"
#include "NeonAbilityTask_WaitTargetData_MultiMarkEmit.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAbilityTask_WaitTargetData_MultiMarkEmit : public UAbilityTask_WaitTargetData
{
	GENERATED_UCLASS_BODY()
	
	UPROPERTY(BlueprintAssignable)
	FWaitTargetDataDelegate	CompletedWithData;
	
	/** Spawns target actor and waits for it to return valid data or to be canceled. */
	UFUNCTION(BlueprintCallable, meta=(HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "true", HideSpawnParms="Instigator"), Category="Ability|Tasks")
	static UNeonAbilityTask_WaitTargetData_MultiMarkEmit* WaitMultiTargetData(UGameplayAbility* OwningAbility, FName TaskInstanceName, TSubclassOf<AGameplayAbilityTargetActor> Class, int32 MarkCount);

	/** Uses specified target actor and waits for it to return valid data or to be canceled. */
	UFUNCTION(BlueprintCallable, meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "true", HideSpawnParms = "Instigator"), Category = "Ability|Tasks")
	static UNeonAbilityTask_WaitTargetData_MultiMarkEmit* WaitMultiTargetDataUsingActor(UGameplayAbility* OwningAbility, FName TaskInstanceName, AGameplayAbilityTargetActor* Class, int32 MarkCount);
	
	virtual void OnTargetDataReplicatedCallback(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ActivationTag) override;
	virtual void OnTargetDataReadyCallback(const FGameplayAbilityTargetDataHandle& Data) override;
	virtual void OnDestroy(bool bInOwnerFinished) override;
	
protected:
	/** 触发发射事件的信标数量阈值 */
	int32 MaxMarkCount = 0;
	
	/** 当前已标记的目标标记数量 */
	int32 CurrentMarkCount = 0;
};
