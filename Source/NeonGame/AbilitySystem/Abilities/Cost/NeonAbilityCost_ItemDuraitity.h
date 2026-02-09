// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "LyraAbilityCost.h"
#include "ScalableFloat.h"
#include "Templates/SubclassOf.h"

#include "NeonAbilityCost_ItemDuraitity.generated.h"

struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;

class ULyraGameplayAbility;
class ULyraInventoryItemDefinition;
class UObject;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;

/**
 * 道具耐久消耗
 */
UCLASS(meta=(DisplayName="Item Duraitity"))
class UNeonAbilityCost_ItemDuraitity : public ULyraAbilityCost
{
	GENERATED_BODY()

public:
	UNeonAbilityCost_ItemDuraitity();

	//~ULyraAbilityCost interface
	virtual bool CheckCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ApplyCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
	//~End of ULyraAbilityCost interface

protected:
	/** How much of the item to spend (keyed on ability level) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=AbilityCost)
	FScalableFloat Quantity;

	/** Which item to consume */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = AbilityCost)
	int32 ItemID = -1;

	/** 道具消耗的CD */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = AbilityCost)
	float ItemCostCoolDown{ 0.5f };

	double LastCostTime{-DBL_MAX};
};
