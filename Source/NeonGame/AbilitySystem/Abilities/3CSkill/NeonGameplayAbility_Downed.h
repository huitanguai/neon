// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "NeonGameplayAbility_Downed.generated.h"

class ULyraHealthComponent;
class UAnimMontage;

/**
 * ULyraGameplayAbility_Downed
 *
 *  Gameplay ability used for handling downed/incapacitated state.
 *  Ability is activated via the "GameplayEvent.Downed" trigger tag.
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Downed : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_Downed(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	// 倒地开始播放的蒙太奇
	UPROPERTY(EditDefaultsOnly, Category="Downed|Montage")
	TObjectPtr<UAnimMontage> DownedMontage;

	// 起身结束播放的蒙太奇
	UPROPERTY(EditDefaultsOnly, Category="Downed|Montage")
	TObjectPtr<UAnimMontage> StandUpMontage;
	
	UPROPERTY(EditDefaultsOnly, Category="Downed|Message")
	FGameplayTag DownedMessageTag;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual bool OnTick(float DeltaTime) override;
	UFUNCTION()
	void OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnServerNetCleanup(AActor* InPlayerController);

	UFUNCTION()
	void OnSelfDownedEnded(ULyraHealthComponent* InHealth);
};
