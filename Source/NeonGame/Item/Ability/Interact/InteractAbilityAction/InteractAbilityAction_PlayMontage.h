// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Item/Ability/Interact/InteractAbilityAction/InteractAbilityActionBase.h"
#include "GameplayTagContainer.h"
#include "TimerManager.h"
#include "InteractAbilityAction_PlayMontage.generated.h"


class ULyraGameplayAbility;
class UAnimMontage;
class UNeonGameplayAbility_Interact;
class UAbilityTask_PlayMontageAndWait;
struct FGameplayEventData;
struct FGameplayAbilityActorInfo;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;


UCLASS(meta = (DisplayName = "播放蒙太奇"))
class NEONGAME_API UInteractAbilityAction_PlayMontage : public UInteractAbilityActionBase
{
	GENERATED_BODY()
	
public:	

	virtual void StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Config)
	TObjectPtr<UAnimMontage> InteractMontage{ nullptr };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Config)
	bool bPlayCompletedEndAbility{ true };

private:
	UFUNCTION()
	void OnPlayMontageTimeReached(TWeakObjectPtr<UNeonGameplayAbility_Interact> WeakInteractAbility, TWeakObjectPtr<UAbilityTask_PlayMontageAndWait> WeakPlayMontageAndWaitTask);

	FTimerHandle PlayMontageTimerHandle;

	bool HasEnd{ false };
};
