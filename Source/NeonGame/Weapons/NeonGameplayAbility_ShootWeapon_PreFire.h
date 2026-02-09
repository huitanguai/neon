// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility_ShootWeapon.h"
#include "NeonGameplayAbility_ShootWeapon_PreFire.generated.h"

/**
 * 
 */
UCLASS()
class UNeonGameplayAbility_ShootWeapon_PreFire : public UNeonGameplayAbility_ShootWeapon
{
	GENERATED_BODY()
protected:
	UPROPERTY()
	int32 SingleShootForbiddenFirePressID = 0;
	UPROPERTY()
	bool bIsLockFire = false;
	
	UPROPERTY()
	int32 OnePressShootLeftNum = 0;
	
	virtual void NativeOnAbilityFailedToActivate(const FGameplayTagContainer& FailedReason) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual bool DoesAbilitySatisfyTagRequirements(const UAbilitySystemComponent& AbilitySystemComponent, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	UFUNCTION(BlueprintCallable,BlueprintPure)
	bool GetIsStockpileGun();

	UFUNCTION(BlueprintCallable,BlueprintPure)
	bool GetIsFireGAIsActive();

	UFUNCTION(BlueprintCallable)
	bool CheckShouldEndAbilityOrLoop();
	
	UFUNCTION(BlueprintCallable)
	void ReduceOnePressShootLeftNum();

	UFUNCTION(BlueprintCallable,BlueprintPure)
	float GetCurrentWeaponFireInterval();

	UFUNCTION(BlueprintCallable)
	void GetGunFireGameplayEventData(FGameplayEventData& NewEventData);

	UFUNCTION(BlueprintCallable,BlueprintPure)
	bool GetFireIsNeedWaitADSDelay();
};
