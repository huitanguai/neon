// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/CharacterComponent/NeonHeroHitComponent.h"
#include "NeonGameplayAbility_Ragdoll.generated.h"

/**
 * Data structure for passing ragdoll parameters to the ability.
 */

UCLASS()
class NEONGAME_API UNeonGameplayAbility_Ragdoll : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_Ragdoll();
	void StopRagdollAndGetup();

	virtual bool OnTick(float DeltaTime) override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr,
	                                const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
	                        bool bWasCancelled) override;

private:
	UPROPERTY()
	float CurrentTime = 0.0f;

	UPROPERTY()
	bool bStartedChecking = false;

	UPROPERTY()
	bool bIsRagdoll = false;

	UPROPERTY()
	TWeakObjectPtr<ALyraCharacter> CurrentCharacter;

	UPROPERTY()
	TWeakObjectPtr<UNeonHeroHitComponent> HitComponent;
	
	UFUNCTION()
	void OnMontageCompleted(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageCancelled(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageInterrupted(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void EndAbilityAfterGetUp();
};
