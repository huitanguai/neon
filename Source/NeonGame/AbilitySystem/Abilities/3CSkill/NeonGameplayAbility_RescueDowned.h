// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "NeonGameplayAbility_RescueDowned.generated.h"

class UNeonAbilityTask_PlayMontageWaitForEvent;
class UAbilityTask_WaitInputRelease;
class ULyraHealthComponent;

/**
 * UNeonGameplayAbility_RescueDowned
 *
 *  LocalPredicted GA: Press to start rescuing nearby downed teammate, release to cancel.
 *  Holds for configured X seconds to complete. Rescue progress percent is replicated via target's HealthComponent.
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_RescueDowned : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_RescueDowned(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr,
	                                const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual bool OnTick(float DeltaTime) override;

	UFUNCTION()
	void OnRescueInputRelease(float TimeHeld);

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UAnimMontage> RescueMontage;

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UAnimMontage> RescueWalkMontage;

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UAnimMontage> RescueEndMontage;

private:
	UPROPERTY(EditDefaultsOnly)
	FName RescueLoopSectionName = FName(TEXT("Loop"));

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitInputRelease> WaitInputReleaseTask;

	// Target being rescued
	UPROPERTY()
	TWeakObjectPtr<ULyraHealthComponent> TargetHealth = nullptr;

	UFUNCTION()
	void OnRescueTargetDownedEnded(ULyraHealthComponent* InHealth);

	FTimerHandle RescueEndTimerHandle;
	bool bRescueEnding = false;
	bool bRescueEndingCancelled = false;
	bool bLastHasMovementInput = false;
	int32 PredictionMontageLocalID = 0;

	void StartRescueEnding(bool bWasCancelled);
	bool HasMovementInput() const;
	void PlayRescueMontage(UAnimMontage* Montage, FName StartSection);

	UFUNCTION()
	void OnRescueEndTimerExpired();
};
