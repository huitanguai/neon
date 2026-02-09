// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"

#include "NeonGameplayAbility_UseItem.generated.h"


struct FGameplayAbilityActorInfo;
struct FGameplayEventData;
struct FGameplayTag;
struct FGameplayTagContainer;
class ULyraInventoryItemInstance;



/**
 * UNeonGameplayAbility_UseItem
 *
 *
 */
UCLASS()
class UNeonGameplayAbility_UseItem : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:

	UNeonGameplayAbility_UseItem(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintCallable, Category="Lyra|Ability")
	virtual ULyraInventoryItemInstance* GetItemInstance() const;

	//~UGameplayAbility interface
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
	


};
