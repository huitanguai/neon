// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonShootWeaponLogicObject.h"
#include "Character/LyraCharacter.h"
#include "NeonWeaponStateComponent.h"

void UNeonShootWeaponLogicObject::BindEvents()
{
	Super::BindEvents();
	if (UNeonWeaponStateComponent* WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(OwnerCharacter.Get()))
	{
		if (!WeaponStateComponent -> OnWeaponStartFire.IsAlreadyBound(this, &UNeonShootWeaponLogicObject::OnWeaponStartFire))
		{
			WeaponStateComponent -> OnWeaponStartFire.AddDynamic(this, &UNeonShootWeaponLogicObject::OnWeaponStartFire);
		}

		if (!WeaponStateComponent -> OnWeaponStopFire.IsAlreadyBound(this, &UNeonShootWeaponLogicObject::OnWeaponStopFire))
		{
			WeaponStateComponent -> OnWeaponStopFire.AddDynamic(this, &UNeonShootWeaponLogicObject::OnWeaponStopFire);
		}

		if (!WeaponStateComponent -> OnWeaponShoot.IsAlreadyBound(this, &UNeonShootWeaponLogicObject::OnWeaponShoot))
		{
			WeaponStateComponent -> OnWeaponShoot.AddDynamic(this, &UNeonShootWeaponLogicObject::OnWeaponShoot);
		}
	}
}

void UNeonShootWeaponLogicObject::UnBindEvents()
{
	if (UNeonWeaponStateComponent* WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(OwnerCharacter.Get()))
	{
		if (WeaponStateComponent -> OnWeaponStartFire.IsAlreadyBound(this, &UNeonShootWeaponLogicObject::OnWeaponStartFire))
		{
			WeaponStateComponent -> OnWeaponStartFire.RemoveDynamic(this, &UNeonShootWeaponLogicObject::OnWeaponStartFire);
		}

		if (WeaponStateComponent -> OnWeaponStopFire.IsAlreadyBound(this, &UNeonShootWeaponLogicObject::OnWeaponStopFire))
		{
			WeaponStateComponent -> OnWeaponStopFire.RemoveDynamic(this, &UNeonShootWeaponLogicObject::OnWeaponStopFire);
		}

		if (WeaponStateComponent -> OnWeaponShoot.IsAlreadyBound(this, &UNeonShootWeaponLogicObject::OnWeaponShoot))
		{
			WeaponStateComponent -> OnWeaponShoot.RemoveDynamic(this, &UNeonShootWeaponLogicObject::OnWeaponShoot);
		}
	}
	Super::UnBindEvents();
}

void UNeonShootWeaponLogicObject::OnWeaponStartFire(UNeonShootWeaponInstance* WeaponInstance)
{
}

void UNeonShootWeaponLogicObject::OnWeaponStopFire(UNeonShootWeaponInstance* WeaponInstance)
{
}

void UNeonShootWeaponLogicObject::OnWeaponShoot(UNeonShootWeaponInstance* WeaponInstance)
{
}


