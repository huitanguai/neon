// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility_ShootWeapon_Reload.h"
#include "NeonGameplayAbility_ShootWeapon_PumpReload.generated.h"

/**
 * 泵动式换弹
 */
UCLASS()
class UNeonGameplayAbility_ShootWeapon_PumpReload : public UNeonGameplayAbility_ShootWeapon_Reload
{
	GENERATED_BODY()

	UFUNCTION(BlueprintCallable)
	bool StartPumpReload();

protected:
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};
