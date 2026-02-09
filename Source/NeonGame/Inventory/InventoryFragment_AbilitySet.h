// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/LyraAbilitySet.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "InventoryFragment_AbilitySet.generated.h"

class ULyraInventoryItemInstance;
class UObject;
struct FGameplayTag;

UCLASS()
class UInventoryFragment_AbilitySet : public ULyraInventoryItemFragment
{
	GENERATED_BODY()
public:
	// Gameplay ability sets to grant when this is equipped
	UPROPERTY(EditDefaultsOnly, meta = (ShowOnlyInnerProperties))
	TArray<TObjectPtr<const ULyraAbilitySet>> AbilitySetsToGrant;
};
