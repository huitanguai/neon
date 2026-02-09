// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWeaponWidgetBase.h"

#include "AbilitySystemComponent.h"
#include "NeonWeaponGlobalGameSetting.h"
#include "NeonWeaponStateComponent.h"
#include "Character/LyraCharacter.h"
#include "Inventory/LyraInventoryItemInstance.h"

void UNeonWeaponWidgetBase::InitializeFromWeapon(ULyraWeaponInstance* InWeapon)
{
	WeaponInstance = InWeapon;
	InventoryInstance = nullptr;
	if (WeaponInstance.IsValid())
	{
		InventoryInstance = Cast<ULyraInventoryItemInstance>(WeaponInstance->GetInstigator());
		ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponInstance);
		WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(WeaponInstance->GetPawn());
	}
}

bool UNeonWeaponWidgetBase::GetIsAiming()
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return false;
	if (!WeaponStateComponent.IsValid()) return false;
	ALyraCharacter* OwnerCharacter = WeaponStateComponent->GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return false;
	UAbilitySystemComponent* AbilitySystemComponent = OwnerCharacter->GetAbilitySystemComponent();
	if (!AbilitySystemComponent) return false;
	return AbilitySystemComponent->HasMatchingGameplayTag(GlobalSettings -> ADSTag);
}
