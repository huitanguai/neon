// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "NeonAbilityTask_TickFunction.generated.h"

DECLARE_DYNAMIC_DELEGATE_OneParam(FTickFunctionDelegate, float, DeltaTime);
/**
 * Tick a function, pre physics group
 */
UCLASS()
class NEONGAME_API UNeonAbilityTask_TickFunction : public UAbilityTask
{
	GENERATED_BODY()
	
public:
	// 创建任务的工厂方法
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", 
			  meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", 
					  BlueprintInternalUseOnly = "TRUE", 
					  DisplayName = "Create Tick Function Task"))
	static UNeonAbilityTask_TickFunction* CreateTickFunctionTask(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		FTickFunctionDelegate TickFunction
	);
	virtual void OnDestroy(bool AbilityEnded) override;
	
	virtual void TickTask(float DeltaTime) override;
    
private:
	UPROPERTY()
	FTickFunctionDelegate TickFunctionDelegate;

};

