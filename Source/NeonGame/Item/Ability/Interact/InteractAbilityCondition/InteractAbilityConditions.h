// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "UObject/Object.h"
#include "InteractAbilityConditions.generated.h"



class ULyraGameplayAbility;
class UInteractAbilityConditionBase;

struct FGameplayAbilityActorInfo;
struct FGameplayEventData;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;


UCLASS(Blueprintable, EditInlineNew, Abstract)
class NEONGAME_API UInteractAbilityConditions : public UObject
{
	GENERATED_BODY()
	
public:	

	// 验证条件
	virtual bool VerifyCondition(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Config)
	TArray<TObjectPtr<UInteractAbilityConditionBase>> ConditionList;
};
