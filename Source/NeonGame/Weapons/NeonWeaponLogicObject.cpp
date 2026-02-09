// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWeaponLogicObject.h"
#include "NeonShootWeaponInstance.h"
#include "Character/LyraCharacter.h"

void UNeonWeaponLogicObject::Init(ULyraWeaponInstance* WeaponInstance)
{
	OwnerWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponInstance);
	if (OwnerWeaponInstance.IsValid())
	{
		OwnerCharacter = Cast<ALyraCharacter>(OwnerWeaponInstance->GetPawn());
	}

	BindEvents();
}

void UNeonWeaponLogicObject::UnInit(ULyraWeaponInstance* WeaponInstance)
{
	UnBindEvents();
}

void UNeonWeaponLogicObject::BindEvents()
{
}

void UNeonWeaponLogicObject::UnBindEvents()
{
}

void UNeonWeaponLogicObject::Tick(float DeltaTime)
{
}