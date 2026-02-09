// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"

#include "NeonGameplayAbility_Move.generated.h"

class UObject;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;


/**
 * UNeonGameplayAbility_Move
 *
 *	Gameplay ability used for character Rolling.
 */
UCLASS()
class UNeonGameplayAbility_Move : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_Move(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	void OnGameplayTagNewOrRemovedCallback(const FGameplayTag InTag, int32 NewCount);
public:
	UPROPERTY(EditAnywhere, Category = "Neon|Ability Move")
	float AngleTolerance = 22.5f;

	UPROPERTY(EditAnywhere, Category = "Neon|Ability Move")
	FGameplayTag BlockTag;

	UPROPERTY(EditAnywhere, Category = "Neon|Debug")
	bool bDebug = false;
};
