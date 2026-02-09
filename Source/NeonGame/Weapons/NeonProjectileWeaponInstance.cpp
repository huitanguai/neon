// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonProjectileWeaponInstance.h"
#include "NeonWeaponDefine.h"
#include "NeonProjectileWeaponDataAsset.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Character/LyraCharacter.h"
#include "Character/NeonCharacterDefines.h"

UAnimMontage* UNeonProjectileWeaponInstance::GetEquipMontageInternal()
{
	// 从Chooser表获取GrenadeEquip蒙太奇（拔雷动画）
	UNeonProjectileWeaponDataAsset* ProjectileWeaponDataAsset = Cast<UNeonProjectileWeaponDataAsset>(GetWeaponData());
	if (ProjectileWeaponDataAsset && ProjectileWeaponDataAsset->ThrowMontageChooser)
	{
		// 构建过滤条件
		FNeonWeaponMontageInFilter InFilter;
		InFilter.MontageState = ENeonWeaponMontageState::GrenadeEquip;
		InFilter.Owner = GetPawn();

		// 设置角色信息
		if (ALyraCharacter* Character = Cast<ALyraCharacter>(GetPawn()))
		{
			InFilter.bIsCrouch = Character->GetNeonCharacterState().HasState(ENeonCharacterState::Crouch);
			InFilter.bIsProne = Character->GetNeonCharacterState().HasState(ENeonCharacterState::Prone);
			InFilter.bIsAiming = Character->GetNeonCharacterState().HasState(ENeonCharacterState::GunADS);
			InFilter.HeroID = GetOwningHeroID();
			// InFilter.bIsMale = GetOwningIsMale();
			//临时先都设为男
			InFilter.bIsMale = true;
		}

		FNeonWeaponMontageOutFilter OutFilter;
		UAnimMontage* Result = UNeonBlueprintFunctionLibrary::EvaluateAnimationFromWeaponMontageFilter(
			ProjectileWeaponDataAsset->ThrowMontageChooser, InFilter, OutFilter);

		if (Result)
		{
			return Result;
		}

		// 如果没有GrenadeEquip，尝试普通Equip
		InFilter.MontageState = ENeonWeaponMontageState::Equip;
		Result = UNeonBlueprintFunctionLibrary::EvaluateAnimationFromWeaponMontageFilter(
			ProjectileWeaponDataAsset->ThrowMontageChooser, InFilter, OutFilter);

		if (Result)
		{
			return Result;
		}
	}

	// 最后使用父类的默认实现
	return Super::GetEquipMontageInternal();
}

UAnimMontage* UNeonProjectileWeaponInstance::GetUnequipMontageInternal()
{
	// 从Chooser表获取GrenadeUnEquip蒙太奇（收雷动画）
	UNeonProjectileWeaponDataAsset* ProjectileWeaponDataAsset = Cast<UNeonProjectileWeaponDataAsset>(GetWeaponData());
	if (ProjectileWeaponDataAsset && ProjectileWeaponDataAsset->ThrowMontageChooser)
	{
		// 构建过滤条件
		FNeonWeaponMontageInFilter InFilter;
		InFilter.MontageState = ENeonWeaponMontageState::GrenadeUnEquip;
		InFilter.Owner = GetPawn();

		// 设置角色信息
		if (ALyraCharacter* Character = Cast<ALyraCharacter>(GetPawn()))
		{
			InFilter.bIsCrouch = Character->GetNeonCharacterState().HasState(ENeonCharacterState::Crouch);
			InFilter.bIsProne = Character->GetNeonCharacterState().HasState(ENeonCharacterState::Prone);
			InFilter.bIsAiming = Character->GetNeonCharacterState().HasState(ENeonCharacterState::GunADS);
			InFilter.HeroID = GetOwningHeroID();
			// InFilter.bIsMale = GetOwningIsMale();
			//临时先都设为男
			InFilter.bIsMale = true;
		}

		FNeonWeaponMontageOutFilter OutFilter;
		UAnimMontage* Result = UNeonBlueprintFunctionLibrary::EvaluateAnimationFromWeaponMontageFilter(
			ProjectileWeaponDataAsset->ThrowMontageChooser, InFilter, OutFilter);

		if (Result)
		{
			return Result;
		}

		// 如果没有GrenadeUnEquip，尝试普通UnEquip
		InFilter.MontageState = ENeonWeaponMontageState::UnEquip;
		Result = UNeonBlueprintFunctionLibrary::EvaluateAnimationFromWeaponMontageFilter(
			ProjectileWeaponDataAsset->ThrowMontageChooser, InFilter, OutFilter);

		if (Result)
		{
			return Result;
		}
	}

	// 最后使用父类的默认实现
	return Super::GetUnequipMontageInternal();
}
