// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"

#include "NeonGameplayAbility_LookMouseOrStick.generated.h"

class UObject;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;


/**
 * UNeonGameplayAbility_LookMouseOrStick
 *
 *	Gameplay ability used for character Rolling.
 */
UCLASS()
class UNeonGameplayAbility_LookMouseOrStick : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_LookMouseOrStick(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

public:
	UPROPERTY(EditAnywhere, Category = "Neon|Ability Move")
	float AngleTolerance = 22.5f;
};
