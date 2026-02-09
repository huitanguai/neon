// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "UObject/Object.h"
#include "InteractAbilityConditionBase.generated.h"




class ULyraGameplayAbility;

struct FGameplayEventData;
struct FGameplayAbilityActorInfo;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;


UCLASS(Blueprintable, EditInlineNew)
class NEONGAME_API UInteractAbilityConditionBase : public UObject
{
	GENERATED_BODY()
	
public:	

	// 验证条件
	virtual bool VerifyCondition(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData);

	UFUNCTION(BlueprintNativeEvent)
	bool VerifyConditionAs(ULyraGameplayAbility* Ability);
};
