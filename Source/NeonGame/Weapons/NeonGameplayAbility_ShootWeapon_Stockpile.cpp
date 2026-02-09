// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_ShootWeapon_Stockpile.h"

#include "NeonShootStockpileWeaponInstance.h"
#include "NeonShootWeaponInstance.h"
#include "NeonWeaponStateComponent.h"


void UNeonGameplayAbility_ShootWeapon_Stockpile::StartStockpile_Implementation()
{
	if (UNeonShootStockpileWeaponInstance* ShootWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(GetShootWeaponInstance()))
	{
		ShootWeaponInstance -> StartStockpile();
	}
}

void UNeonGameplayAbility_ShootWeapon_Stockpile::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	UNeonWeaponStateComponent* NeonWeaponStateComponent = GetNeonWeaponStateComponent();
	if (!NeonWeaponStateComponent)
	{
		K2_EndAbility();
		return;
	}

	UNeonShootStockpileWeaponInstance* ShootWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(GetShootWeaponInstance());
	if (!ShootWeaponInstance)
	{
		K2_EndAbility();
		return;
	}

	if (!NeonWeaponStateComponent -> GetbIsPressFireBtn())
	{
		K2_EndAbility();
		return;
	}
	
	if (!ShootWeaponInstance -> OnWeaponBoom.IsAlreadyBound(this,&ThisClass::OnWepaonBoom))
	{
		ShootWeaponInstance -> OnWeaponBoom.AddDynamic(this,&ThisClass::OnWepaonBoom);
	}

	if (!ShootWeaponInstance -> OnWeaponReachStockpileThrold.IsAlreadyBound(this,&ThisClass::OnWeaponReachStockpileThrold))
	{
		ShootWeaponInstance -> OnWeaponReachStockpileThrold.AddDynamic(this,&ThisClass::OnWeaponReachStockpileThrold);
	}
	
	if (!NeonWeaponStateComponent -> OnWeaponInputChange.IsAlreadyBound(this,&ThisClass::OnWepaonInputFireChange))
	{
		NeonWeaponStateComponent -> OnWeaponInputChange.AddDynamic(this,&ThisClass::OnWepaonInputFireChange);
	}

	StartStockpile();
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_ShootWeapon_Stockpile::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	StopStockpile();
	
	UNeonWeaponStateComponent* NeonWeaponStateComponent = GetNeonWeaponStateComponent();
	if (NeonWeaponStateComponent)
	{
		if (NeonWeaponStateComponent -> OnWeaponInputChange.IsAlreadyBound(this,&ThisClass::OnWepaonInputFireChange))
		{
			NeonWeaponStateComponent -> OnWeaponInputChange.RemoveDynamic(this,&ThisClass::OnWepaonInputFireChange);
		}
	}

	if (UNeonShootStockpileWeaponInstance* ShootWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(GetShootWeaponInstance()))
	{
		if (ShootWeaponInstance -> OnWeaponBoom.IsAlreadyBound(this,&ThisClass::OnWepaonBoom))
		{
			ShootWeaponInstance -> OnWeaponBoom.RemoveDynamic(this,&ThisClass::OnWepaonBoom);
		}

		if (ShootWeaponInstance -> OnWeaponReachStockpileThrold.IsAlreadyBound(this,&ThisClass::OnWeaponReachStockpileThrold))
		{
			ShootWeaponInstance -> OnWeaponReachStockpileThrold.RemoveDynamic(this,&ThisClass::OnWeaponReachStockpileThrold);
		}
	}
	
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_ShootWeapon_Stockpile::OnWeaponReachStockpileThrold_Implementation()
{
	if (UNeonShootStockpileWeaponInstance* ShootWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(GetShootWeaponInstance()))
	{
		if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance -> GetWeaponData()))
		{
			if (ShootWeaponDataAsset->ReachStockpileThroldAutoFire)
			{
				TriggerFire();
				K2_EndAbility();
			}	
		}
	}
}

void UNeonGameplayAbility_ShootWeapon_Stockpile::OnWepaonBoom_Implementation()
{
	K2_EndAbility();
}

void UNeonGameplayAbility_ShootWeapon_Stockpile::StopStockpile_Implementation()
{
	if (UNeonShootStockpileWeaponInstance* ShootWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(GetShootWeaponInstance()))
	{
		ShootWeaponInstance -> StopStockpile();
	}
}

void UNeonGameplayAbility_ShootWeapon_Stockpile::OnWepaonInputFireChange_Implementation(bool bPress)
{
	if (!bPress)
	{
		if (UNeonShootStockpileWeaponInstance* ShootWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(GetShootWeaponInstance()))
		{
			if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance -> GetWeaponData()))
			{
				//过载检测
				UNeonWeaponStateComponent* NeonWeaponStateComponent = GetNeonWeaponStateComponent();
				if (NeonWeaponStateComponent && ShootWeaponInstance -> GetCurrentStockpileValue() >= ShootWeaponDataAsset -> StockpileBoomValue)
				{
					NeonWeaponStateComponent -> NotifyWeaponStockpileBoom(ShootWeaponInstance);
				}
				else if (ShootWeaponInstance -> GetCurrentStockpileValue() >= ShootWeaponDataAsset -> StockpileThroldValue)
				{
					TriggerFire();
				}
			}
		}
		
		K2_EndAbility();
	}
}
