// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "UObject/Object.h"
#include "InteractAbilityActions.generated.h"
	
class ULyraGameplayAbility;
class UInteractAbilityActionBase;
class UInteractAbilityConditionBase;

struct FGameplayEventData;
struct FGameplayAbilityActorInfo;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;

UCLASS(Blueprintable, EditInlineNew, meta = (DisplayName = "交互能力行为"))
class NEONGAME_API UInteractAbilityActions : public UObject
{
	GENERATED_BODY()
	
public:	

	bool CanStartActions(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData);

	void StartActions(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData);

	void EndActions(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled);

	bool CanEndActions(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled);

	/// 描述
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText Display;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, meta = (DisplayName = "条件列表"))
	TArray<TObjectPtr<UInteractAbilityConditionBase>> ConditionList;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, meta = (DisplayName = "行为列表"))
	TArray<TObjectPtr<UInteractAbilityActionBase>> ActionList;
};
