// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"

#include "NeonGameplayAbility_Rolling.generated.h"

class UObject;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;


/**
 * UNeonGameplayAbility_Rolling
 *
 *	Gameplay ability used for character Rolling.
 */
UCLASS()
class UNeonGameplayAbility_Rolling : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_Rolling(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	UFUNCTION()
	void OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);

	virtual bool OnTick(float DeltaTime) override;
	
	UPROPERTY(EditAnywhere, Category="Roll")
	TObjectPtr<UAnimMontage> RollMontage;
	UPROPERTY(EditAnywhere, Category="Roll")
	float RollMontagePlayRate = 1.0f;
	// UPROPERTY(EditAnywhere, Category="Roll")
	// float RollCharacterCapsuleRadius = 30.f;
	// UPROPERTY(EditAnywhere, Category="Roll")
	// float RollCharacterCapsuleHalfHeight = 43.f;

	float CurMontageTime = 0.f;
	// float InitCharacterCapsuleRadius;
	// float InitCharacterCapsuleHalfHeight;
	// FVector InitCharacterMeshRelativeLocation;

	// int InstanceID = 0;

	UPROPERTY(Transient)
	TObjectPtr<UObject> TaskObject;

	
};
