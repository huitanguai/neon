// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_TickFunction.h"


UNeonAbilityTask_TickFunction* UNeonAbilityTask_TickFunction::CreateTickFunctionTask(UGameplayAbility* OwningAbility,
	FName TaskInstanceName, FTickFunctionDelegate TickFunction)
{
	UNeonAbilityTask_TickFunction* MyTask = NewAbilityTask<UNeonAbilityTask_TickFunction>(OwningAbility, TaskInstanceName);
	MyTask->TickFunctionDelegate = TickFunction;
	MyTask->bTickingTask = true;
	return MyTask;
}

void UNeonAbilityTask_TickFunction::OnDestroy(bool AbilityEnded)
{
	if (AbilityEnded)
	{
		TickFunctionDelegate.Unbind();
	}
	Super::OnDestroy(AbilityEnded);
}

void UNeonAbilityTask_TickFunction::TickTask(float DeltaTime)
{
	Super::TickTask(DeltaTime);

	if (TickFunctionDelegate.IsBound())
	{
		TickFunctionDelegate.Execute(DeltaTime);
	}
}
