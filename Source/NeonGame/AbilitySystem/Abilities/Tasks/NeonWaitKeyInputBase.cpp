// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWaitKeyInputBase.h"
#include "Engine/World.h"


void UNeonWaitKeyInputBase::Activate()
{
	Super::Activate();

	if (!AbilitySystemComponent.IsValid())
	{
		return;
	}
	ULyraAbilitySystemComponent* HeroAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(AbilitySystemComponent);
	if (!IsValid(HeroAbilitySystemComponent))
	{
		return;
	}
	if (GetWorld())
	{
		BeginWaitTime = GetWorld()->GetTimeSeconds();
	}
	if (!IsLocallyControlled() && EventIsLocalOnly)
	{
		return;
	}
	HeroAbilitySystemComponent->GetOrCreatInputEventDelegate(KeyInputData.InputKeyTag,KeyInputData.InputEvent).AddUniqueDynamic(this,&UNeonWaitKeyInputBase::OnKeyInputEvent);
}

void UNeonWaitKeyInputBase::BeginDestroy()
{
	Super::BeginDestroy();
	
	if (!AbilitySystemComponent.IsValid())
	{
		return;
	}
	ULyraAbilitySystemComponent* HeroAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(AbilitySystemComponent);
	if (!IsValid(HeroAbilitySystemComponent))
	{
		return;
	}
	if (GetWorld())
	{
		BeginWaitTime = GetWorld()->GetTimeSeconds();
	}
	if (!IsLocallyControlled() && EventIsLocalOnly)
	{
		return;
	}
	HeroAbilitySystemComponent->GetOrCreatInputEventDelegate(KeyInputData.InputKeyTag,KeyInputData.InputEvent).RemoveDynamic(this,&UNeonWaitKeyInputBase::OnKeyInputEvent);
}

void UNeonWaitKeyInputBase::OnKeyInputEvent(const FGameplayTag& KeyTag, EAbilityGenericReplicatedEvent::Type InputEvent, const FPredictionKey& PredictionKey)
{
	if (!AbilitySystemComponent.IsValid())
	{
		return;
	}
	ULyraAbilitySystemComponent* HeroAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(AbilitySystemComponent);
	if (!IsValid(HeroAbilitySystemComponent))
	{
		return;
	}
	
	float WaitTime = 0.f;
	if (GetWorld())
	{
		WaitTime = GetWorld()->GetTimeSeconds() - BeginWaitTime;
	}
	if (IsLocallyControlled() && !EventIsLocalOnly)
	{
		//Create Prediction Window
		FScopedPredictionWindow NewScopedWindow(HeroAbilitySystemComponent,true);
		HeroAbilitySystemComponent->Server_TriggerKeyInputEvent(KeyTag,InputEvent,HeroAbilitySystemComponent->ScopedPredictionKey);
	}
	OnTaskInputKeyEvent.Broadcast(WaitTime);

	if (IsOnlyTriggerOnce)
	{
		EndTask();
	}
}

UNeonWaitKeyInputPressed* UNeonWaitKeyInputPressed::NeonWaitKeyInputPressed(UGameplayAbility* OwningAbility, FGameplayTag InputKeyTag, bool OnlyTriggerOnce,bool IsLocalOnly)
{
	UNeonWaitKeyInputPressed* NewTaskInstance = NewAbilityTask<UNeonWaitKeyInputPressed>(OwningAbility);
	if (NewTaskInstance)
	{
		FAbilityKeyInputEvent KeyInputEventData;
		KeyInputEventData.InputKeyTag = InputKeyTag;
		KeyInputEventData.InputEvent = EAbilityGenericReplicatedEvent::Type::InputPressed;
		
		NewTaskInstance->KeyInputData = KeyInputEventData;
		NewTaskInstance->IsOnlyTriggerOnce = OnlyTriggerOnce;
		NewTaskInstance->EventIsLocalOnly = IsLocalOnly;
	}
	return NewTaskInstance;
}

UNeonWaitKeyInputReleased* UNeonWaitKeyInputReleased::NeonWaitKeyInputReleased(UGameplayAbility* OwningAbility, FGameplayTag InputKeyTag, bool OnlyTriggerOnce,bool IsLocalOnly)
{
	UNeonWaitKeyInputReleased* NewTaskInstance = NewAbilityTask<UNeonWaitKeyInputReleased>(OwningAbility);
	if (NewTaskInstance)
	{
		FAbilityKeyInputEvent KeyInputEventData;
		KeyInputEventData.InputKeyTag = InputKeyTag;
		KeyInputEventData.InputEvent = EAbilityGenericReplicatedEvent::Type::InputReleased;
		
		NewTaskInstance->KeyInputData = KeyInputEventData;
		NewTaskInstance->IsOnlyTriggerOnce = OnlyTriggerOnce;
		NewTaskInstance->EventIsLocalOnly = IsLocalOnly;
	}
	return NewTaskInstance;
}
