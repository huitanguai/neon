// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility_ShootWeapon.h"
#include "NeonGameplayAbility_ShootWeapon_Stockpile.generated.h"

/**
 * 远程武器蓄力
 */
UCLASS()
class UNeonGameplayAbility_ShootWeapon_Stockpile : public UNeonGameplayAbility_ShootWeapon
{
	GENERATED_BODY()

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void StartStockpile();
	
	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void StopStockpile();

	UFUNCTION(BlueprintNativeEvent)
	void OnWepaonInputFireChange(bool bPress);

	UFUNCTION(BlueprintNativeEvent)
	void OnWepaonBoom();

	
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponReachStockpileThrold();
	
	UFUNCTION(BlueprintImplementableEvent)
	void TriggerFire();
};
