// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAbilityTask_WaitTargetData_MultiMarkEmit.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"

UNeonAbilityTask_WaitTargetData_MultiMarkEmit::UNeonAbilityTask_WaitTargetData_MultiMarkEmit(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CurrentMarkCount = 0;
	MaxMarkCount = 0;
}

UNeonAbilityTask_WaitTargetData_MultiMarkEmit* UNeonAbilityTask_WaitTargetData_MultiMarkEmit::WaitMultiTargetData(UGameplayAbility* OwningAbility, FName TaskInstanceName, TSubclassOf<AGameplayAbilityTargetActor> InTargetClass, int32 InMarkCount)
{
	UNeonAbilityTask_WaitTargetData_MultiMarkEmit* MyObj = NewAbilityTask<UNeonAbilityTask_WaitTargetData_MultiMarkEmit>(OwningAbility, TaskInstanceName);		//Register for task list here, providing a given FName as a key
	MyObj->TargetClass = InTargetClass;
	MyObj->TargetActor = nullptr;
	MyObj->ConfirmationType = EGameplayTargetingConfirmation::CustomMulti;
	MyObj->MaxMarkCount = InMarkCount;
	return MyObj;
}

UNeonAbilityTask_WaitTargetData_MultiMarkEmit* UNeonAbilityTask_WaitTargetData_MultiMarkEmit::WaitMultiTargetDataUsingActor(UGameplayAbility* OwningAbility, FName TaskInstanceName, AGameplayAbilityTargetActor* InTargetActor, int32 InMarkCount)
{
	UNeonAbilityTask_WaitTargetData_MultiMarkEmit* MyObj = NewAbilityTask<UNeonAbilityTask_WaitTargetData_MultiMarkEmit>(OwningAbility, TaskInstanceName);		//Register for task list here, providing a given FName as a key
	MyObj->TargetClass = nullptr;
	MyObj->TargetActor = InTargetActor;
	MyObj->ConfirmationType = EGameplayTargetingConfirmation::CustomMulti;
	MyObj->MaxMarkCount = InMarkCount;
	return MyObj;
}

void UNeonAbilityTask_WaitTargetData_MultiMarkEmit::OnTargetDataReplicatedCallback(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ActivationTag)
{
	FGameplayAbilityTargetDataHandle MutableData = Data;
	UAbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	if (!Ability || !ASC)
	{
		// Should consume data even if ability is invalid to prevent queue backup
		if (ASC)
		{
			ASC->ConsumeClientReplicatedTargetData(GetAbilitySpecHandle(), GetActivationPredictionKey());
		}
		return;
	}
	
	// Increase the mark count
	++CurrentMarkCount;
	bool bReachedMaxMarkCount = CurrentMarkCount >= MaxMarkCount;

	/** 
	 *  Call into the TargetActor to sanitize/verify the data. If this returns false, we are rejecting
	 *	the replicated target data and will treat this as a cancel.
	 *	
	 *	This can also be used for bandwidth optimizations. OnReplicatedTargetDataReceived could do an actual
	 *	trace/check/whatever server side and use that data. So rather than having the client send that data
	 *	explicitly, the client is basically just sending a 'confirm' and the server is now going to do the work
	 *	in OnReplicatedTargetDataReceived.
	 */
	if (TargetActor && !TargetActor->OnReplicatedTargetDataReceived(MutableData))
	{
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			Cancelled.Broadcast(MutableData);
		}
		
		// End the task and Consume the replicated data
		ASC->ConsumeClientReplicatedTargetData(GetAbilitySpecHandle(), GetActivationPredictionKey());
		EndTask();
		return;
	}

	if (ShouldBroadcastAbilityTaskDelegates())
	{
		if (bReachedMaxMarkCount)
		{
			CompletedWithData.Broadcast(MutableData);
		}
		else
		{
			ValidData.Broadcast(MutableData);
		}
	}

	// Consume the replicated data
	ASC->ConsumeClientReplicatedTargetData(GetAbilitySpecHandle(), GetActivationPredictionKey());
	if (bReachedMaxMarkCount)
	{
		// End the task
		EndTask();
	}
}

void UNeonAbilityTask_WaitTargetData_MultiMarkEmit::OnTargetDataReadyCallback(const FGameplayAbilityTargetDataHandle& Data)
{
	UAbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (!Ability || !ASC || !GlobalSettings)
	{
		return;
	}
	
	// Increase the mark count
	++CurrentMarkCount;
	bool bReachedMaxMarkCount = CurrentMarkCount >= MaxMarkCount;

	FScopedPredictionWindow	ScopedPrediction(ASC, ShouldReplicateDataToServer());

	if (IsPredictingClient())
	{
		if (!TargetActor->ShouldProduceTargetDataOnServer)
		{
			FGameplayTag ApplicationTag; // Fixme: where would this be useful?
			ASC->CallServerSetReplicatedTargetData(GetAbilitySpecHandle(), GetActivationPredictionKey(), Data, ApplicationTag, ASC->ScopedPredictionKey);
		}
		else
		{
			// We aren't going to send the target data, but we will send a generic confirmed message.
			ASC->ServerSetReplicatedEvent(EAbilityGenericReplicatedEvent::GenericConfirm, GetAbilitySpecHandle(), GetActivationPredictionKey(), ASC->ScopedPredictionKey);
		}
	}

	if (ShouldBroadcastAbilityTaskDelegates())
	{
		if (bReachedMaxMarkCount)
		{
			CompletedWithData.Broadcast(Data);
			EndTask();
			return;
		}
			
		ValidData.Broadcast(Data);
	}
}

void UNeonAbilityTask_WaitTargetData_MultiMarkEmit::OnDestroy(bool bInOwnerFinished)
{
	if (UAbilitySystemComponent* ASC = AbilitySystemComponent.Get())
	{
		if (ASC->SpawnedTargetActors.Contains(TargetActor))
		{
			ASC->SpawnedTargetActors.Remove(TargetActor);
		}
	}
	
	Super::OnDestroy(bInOwnerFinished);
}
