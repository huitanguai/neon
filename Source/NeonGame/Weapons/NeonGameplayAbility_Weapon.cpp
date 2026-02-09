// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_Weapon.h"

#include "NeonEquipmentShowActor.h"
#include "NeonShootWeaponInstance.h"
#include "NeonWeaponStateComponent.h"

UNeonWeaponStateComponent* UNeonGameplayAbility_Weapon::GetNeonWeaponStateComponent()
{
	if (WeaponStateComponent.IsValid())
	{
		return WeaponStateComponent.Get();
	}
	
	WeaponStateComponent =  UNeonWeaponStateComponent::FindWeaponStateComponent(GetAvatarActorFromActorInfo());
	return WeaponStateComponent.Get();
}

USkeletalMeshComponent* UNeonGameplayAbility_Weapon::GetNeonShowWeaponSkeletalMeshComponent()
{
	if (ULyraEquipmentInstance* EquipmentInstance = GetAssociatedEquipment())
	{
		if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(EquipmentInstance->GetShowActor()))
		{
			return ShowActor -> GetShowSkeletalMesh();
		}
	}
	return nullptr;
}
