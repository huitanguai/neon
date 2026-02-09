// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_ShootWeapon_PumpReload.h"

#include "NeonShootWeaponInstance.h"

bool UNeonGameplayAbility_ShootWeapon_PumpReload::StartPumpReload()
{
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetAssociatedEquipment());
	if (!ShootWeaponInstance) return false;
	return ShootWeaponInstance -> CallStartPumpReload();
}

void UNeonGameplayAbility_ShootWeapon_PumpReload::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(GetAssociatedEquipment()))
	{
		ShootWeaponInstance-> CallStopPumpReload();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
