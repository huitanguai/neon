// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_ShootWeapon.h"

#include "AbilitySystemComponent.h"
#include "NeonShootWeaponInstance.h"
#include "NeonWeaponStateComponent.h"
#include "Animation/NeonAnimInstance.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

UNeonShootWeaponInstance* UNeonGameplayAbility_ShootWeapon::GetShootWeaponInstance() const
{
	return Cast<UNeonShootWeaponInstance>(GetAssociatedEquipment());
}

UNeonAnimInstance* UNeonGameplayAbility_ShootWeapon::GetAnimInstance() const
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetAvatarActorFromActorInfo());
	if (LyraCharacter)
	{
		USkeletalMeshComponent* Mesh = LyraCharacter->GetMesh();
		if (Mesh)
		{
			return Cast<UNeonAnimInstance>(Mesh->GetAnimInstance());
		}
	}
	return nullptr;
}

const UNeonShootWeaponDataAsset* UNeonGameplayAbility_ShootWeapon::GetShootWeaponDataAsset(
	ENeonShootWeaponGABlueprintSuccess& Branches)
{
	if (const UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetShootWeaponDataAssetInner())
	{
		Branches = ENeonShootWeaponGABlueprintSuccess::Success;
		return ShootWeaponDataAsset;
	}
	Branches = ENeonShootWeaponGABlueprintSuccess::Failed;
	return nullptr;
}

const UNeonShootWeaponDataAsset* UNeonGameplayAbility_ShootWeapon::GetShootWeaponDataAssetInner() const
{
	if (UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance())
	{
		if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
		{
			return ShootWeaponDataAsset;
		}
		NEON_UE_LOG(GetAvatarActorFromActorInfo(),LogNeonWeapon, Warning, TEXT(" UNeonGameplayAbility_ShootWeapon ShootWeaponDataAsset is nullptr"));
		return nullptr;
	}
	NEON_UE_LOG(GetAvatarActorFromActorInfo(),LogNeonWeapon, Warning, TEXT("UNeonGameplayAbility_ShootWeapon ShootWeaponInstance is nullptr"));
	return nullptr;
}

FName UNeonGameplayAbility_ShootWeapon::GetCurrentFireMontageSectionName() const
{
	FName CurrentFireMontageSectionName = FName("Loop");
	if (UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance())
	{
		return ShootWeaponInstance -> GetCurrentFireMontageSectionName();
	}

	return CurrentFireMontageSectionName;
}

float UNeonGameplayAbility_ShootWeapon::GetFireMontageRate()
{
	if (UNeonWeaponStateComponent* NeonWeaponStateComponent = GetNeonWeaponStateComponent())
	{
		if (UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance())
		{
			return ShootWeaponInstance -> GetFireMontageRate();
		}
	}
	
	return 1.f;
}

float UNeonGameplayAbility_ShootWeapon::GetFireMontageWeight()
{
	if (UNeonWeaponStateComponent* NeonWeaponStateComponent = GetNeonWeaponStateComponent())
	{
		if (UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance())
		{
			if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
			{
				if (NeonWeaponStateComponent -> GetIsContinueShootState())
				{
					return ShootWeaponDataAsset -> FireContinueShootMontageWeight;
				}
				else
				{
					return ShootWeaponDataAsset -> FireOnceShootMontageWeight;
				}
			}
		}
	}
	
	return 1.f;
}

float UNeonGameplayAbility_ShootWeapon::GetFireIsNeedDelay(bool& bIsNeed)
{
	bIsNeed = false;
	ANeonCharacterBase* NeonCharacterBase = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo());
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsNotHostAtServer(NeonCharacterBase))
	{
		bIsNeed = false;
		return 0.1f;
	}

	UNeonWeaponStateComponent* NeonWeaponStateComponent = GetNeonWeaponStateComponent();
	if (UNeonShootWeaponInstance* ShootWeaponInstance = GetShootWeaponInstance())
	{
		if (NeonCharacterBase && NeonWeaponStateComponent)
		{
				if (NeonWeaponStateComponent -> GetIsFirstShootState() && UNeonBlueprintFunctionLibrary::CheckIsPivotalRotationMode4GameplayTag(NeonCharacterBase))
			{
				bIsNeed = true;
				return ShootWeaponInstance->GetPivotDelayFireTime();
			}
		}
	}
	return 0.1f;
}
