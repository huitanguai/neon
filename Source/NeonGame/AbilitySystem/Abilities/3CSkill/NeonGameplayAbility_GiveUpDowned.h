// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "NeonGameplayAbility_GiveUpDowned.generated.h"

class UAbilityTask_WaitInputRelease;

/**
 * UNeonGameplayAbility_GiveUpDowned
 *
 *  Local-only GA that consumes local give-up-downed energy while pressed,
 *  ends on release. Recovery is handled by LyraHealthComponent tick.
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_GiveUpDowned : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_GiveUpDowned(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr,
	                                const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	UFUNCTION()
	void OnRelease(float TimeHeld);

private:
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitInputRelease> WaitInputReleaseTask;

};
