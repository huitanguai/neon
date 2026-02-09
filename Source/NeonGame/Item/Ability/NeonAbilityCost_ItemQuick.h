// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/Cost/LyraAbilityCost.h"
#include "ScalableFloat.h"
#include "Templates/SubclassOf.h"
#include "Item/NeonBackpackComponent.h"
#include "NeonAbilityCost_ItemQuick.generated.h"

struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;

class ULyraGameplayAbility;
class ULyraInventoryItemDefinition;
class UObject;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;

/**
 * Represents a cost that requires expending a quantity of an inventory item
 */
UCLASS(meta=(DisplayName="ItemQuickUseCost"))
class UNeonAbilityCost_ItemQuick : public ULyraAbilityCost
{
	GENERATED_BODY()

public:
	UNeonAbilityCost_ItemQuick();

	//~ULyraAbilityCost interface
	virtual bool CheckCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ApplyCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
	//~End of ULyraAbilityCost interface

protected:
	/** How much of the item to spend (keyed on ability level) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=AbilityCost)
	FScalableFloat Quantity;

	/** 道具消耗的CD */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = AbilityCost)
	float ItemCostCoolDown{ 0.5f };

	double LastCostTime{-DBL_MAX};
};
