// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"

#include "NeonGameplayAbility_ADS.generated.h"

class ULyraWeaponInstance;
class UObject;
class UNeonShootWeaponInstance;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;


/**
 * UNeonGameplayAbility_ADS
 *
 *	Gameplay ability used for character Rolling.
 */
UCLASS()
class UNeonGameplayAbility_ADS : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_ADS(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UPROPERTY(EditDefaultsOnly)
	float BlockSprintTime = .6f;
protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual bool DoesAbilitySatisfyTagRequirements(const UAbilitySystemComponent& AbilitySystemComponent, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	
	ULyraWeaponInstance* GetAssociatedEquipment() const;
};
