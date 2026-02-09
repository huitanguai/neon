// Fill out your copyright notice in the Description page of Project Settings.


#include "UNeonGameplayAbility_ShootWeapon_AutoReload.h"

#include "NeonShootWeaponInstance.h"
#include "Character/LyraCharacter.h"
#include "Equipment/LyraEquipmentManagerComponent.h"

bool UUNeonGameplayAbility_ShootWeapon_AutoReload::CheckShouldReload_Implementation()
{
	//UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance(); //不获取GA的owner武器
	ALyraCharacter * LyraCharacter = GetLyraCharacterFromActorInfo();
	if (!LyraCharacter) return false;
	ULyraEquipmentManagerComponent* EquipmentManagerComp = LyraCharacter->GetEquipmentManagerComponent();
	if (!EquipmentManagerComp) return false;
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(EquipmentManagerComp->GetMainHandActiveEquipmentInstance());//获取全局的 即使有其它模块用错了 也不会导致当前手持武器自动换弹
	if (!IsValid(ShootWeaponInstance)) return false;
	int32 LeftBulletNum = ShootWeaponInstance -> GetLeftBulletNum();
	int32 SpareBulletNum = ShootWeaponInstance -> GetSpareBulletNum();
	int32 FilterBulletBoxItemID = -1;
	if (SpareBulletNum == 0)
	{
		FilterBulletBoxItemID = ShootWeaponInstance -> FilterSpareBulletBoxItemID();
	}
	
	if (LeftBulletNum <= 0 && (SpareBulletNum > 0 || FilterBulletBoxItemID != -1))
	{
		return true;
	}
	return false;
}
