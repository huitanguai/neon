// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility_ShootWeapon_Fire.h"
#include "NeonGameplayAbility_ShootWeapon_SegementFire.generated.h"

/**
 * 单子弹分段射击 zizibengbeng~
 */
UCLASS()
class UNeonGameplayAbility_ShootWeapon_SegementFire : public UNeonGameplayAbility_ShootWeapon_Fire
{
	GENERATED_BODY()

protected:

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable,BlueprintPure)
	float GetServerHoldTime();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable,BlueprintPure)
	int32 GetSegmentFireCount();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable,BlueprintPure)
	float GetSegmentFireInterval();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void OnceSegementShootNotify();
};
