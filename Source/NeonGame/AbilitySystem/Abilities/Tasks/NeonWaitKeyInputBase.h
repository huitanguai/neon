// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "NeonWaitKeyInputBase.generated.h"

/**
 * 
 */


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTaskInputKeyEvent,float,Time);


UCLASS()
class NEONGAME_API UNeonWaitKeyInputBase : public UAbilityTask
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintAssignable)
	FOnTaskInputKeyEvent OnTaskInputKeyEvent;
	
protected:
	virtual void Activate() override;
	virtual void BeginDestroy() override;
	UFUNCTION()
	virtual void OnKeyInputEvent(const FGameplayTag& KeyTag,EAbilityGenericReplicatedEvent::Type InputEvent,const FPredictionKey& PredictionKey);
	
protected:
	UPROPERTY()
	bool IsOnlyTriggerOnce = true;
	UPROPERTY()
	bool EventIsLocalOnly = false;
	UPROPERTY()
	FAbilityKeyInputEvent KeyInputData;
	
	UPROPERTY()
	float BeginWaitTime;
};


UCLASS(BlueprintType)
class NEONGAME_API UNeonWaitKeyInputPressed : public UNeonWaitKeyInputBase
{
	GENERATED_BODY()
	UFUNCTION(BlueprintCallable, Category="Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UNeonWaitKeyInputPressed* NeonWaitKeyInputPressed(UGameplayAbility* OwningAbility,UPARAM(meta=(GameplayTagFilter="InputTag"))FGameplayTag InputKeyTag,bool OnlyTriggerOnce,bool IsLocalOnly);
};

UCLASS(BlueprintType)
class NEONGAME_API UNeonWaitKeyInputReleased : public UNeonWaitKeyInputBase
{
	GENERATED_BODY()
	UFUNCTION(BlueprintCallable, Category="Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UNeonWaitKeyInputReleased* NeonWaitKeyInputReleased(UGameplayAbility* OwningAbility,UPARAM(meta=(GameplayTagFilter="InputTag"))FGameplayTag InputKeyTag,bool OnlyTriggerOnce,bool IsLocalOnly);
};