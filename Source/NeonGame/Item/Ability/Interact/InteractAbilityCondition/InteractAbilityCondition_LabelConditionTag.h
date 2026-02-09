// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Item/Ability/Interact/InteractAbilityCondition/InteractAbilityConditionBase.h"
#include "GameplayTagContainer.h"
#include "InteractAbilityCondition_LabelConditionTag.generated.h"




class ULyraGameplayAbility;

struct FGameplayEventData;
struct FGameplayAbilityActorInfo;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;


UCLASS(meta = (DisplayName = "给技能标上自定义tag"))
class NEONGAME_API UInteractAbilityCondition_LabelConditionTag : public UInteractAbilityConditionBase
{
	GENERATED_BODY()
	
public:	

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Config)
	FGameplayTag AbilityCustomAssetTag;
};
