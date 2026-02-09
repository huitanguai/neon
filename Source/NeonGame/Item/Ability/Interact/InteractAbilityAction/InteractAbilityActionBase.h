// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "UObject/Object.h"
#include "InteractAbilityActionBase.generated.h"



class ULyraGameplayAbility;

struct FGameplayEventData;
struct FGameplayAbilityActorInfo;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;


UCLASS(Blueprintable, EditInlineNew)
class NEONGAME_API UInteractAbilityActionBase : public UObject
{
	GENERATED_BODY()
	
public:

	virtual void StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData);

	virtual void EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled);

	virtual bool CanEndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled);
	
	UFUNCTION(BlueprintImplementableEvent)
	void StartActionAs(ULyraGameplayAbility* Ability);

	UFUNCTION(BlueprintImplementableEvent)
	void EndActionAs(ULyraGameplayAbility* Ability, bool bReplicateEndAbility, bool bWasCancelled);
	
	UFUNCTION(BlueprintNativeEvent)
	bool CanEndActionAs(ULyraGameplayAbility* Ability, bool bReplicateEndAbility, bool bWasCancelled);
};

