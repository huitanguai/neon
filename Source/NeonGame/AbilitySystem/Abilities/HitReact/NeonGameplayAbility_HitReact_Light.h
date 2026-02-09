// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/CharacterComponent/NeonHeroHitComponent.h"
#include "GameplayTagContainer.h"
#include "NeonGameplayAbility_HitReact_Light.generated.h"

class UNeonAbilityTask_PlayMontageWaitForEvent;
class ACharacter;
/**
 * UNeonGameplayAbility_HitReaction
 *
 * Gameplay ability for character hit reactions.
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_HitReact_Light : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_HitReact_Light();
	void ApplyRootMotionSource(const FNeonGameplayAbilityTargetData_HitReaction* HitReactionData, const UNeonHitDataAsset* HitConfig, const UCurveFloat* DisplacementCurve,
	                           const UCurveFloat* DurationCurve,
	                           bool& bMoving, const FGameplayTagContainer& OwnerTags);

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
	                        bool bWasCancelled) override;

	virtual bool OnTick(float DeltaTime) override;

	UPROPERTY(EditDefaultsOnly, Category = "HitReact")
	FGameplayTagContainer IgnoreDisplacementOwnerTags;

private:
	UFUNCTION()
	void OnTimerExpired();

	FTimerHandle TimerHandle;

	EHeroHitType CacheHitType;

	bool bIsPlaying = false;

	TWeakObjectPtr<ALyraCharacter> CacheCharacter;

	TWeakObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> CacheTask;
};
