// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility_Weapon.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonGameplayAbility_ShootWeapon.generated.h"

UENUM(BlueprintType)
enum class ENeonShootWeaponGABlueprintSuccess : uint8
{
	Success UMETA(DisplayName = "Success"),
	Failed  UMETA(DisplayName = "Failed")
};

class UNeonAnimInstance;
/**
 * 远程武器GA基类
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_ShootWeapon : public UNeonGameplayAbility_Weapon
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="Neon|Ability")
	UNeonShootWeaponInstance* GetShootWeaponInstance() const;

	UFUNCTION(BlueprintCallable, Category="Neon|Ability")
	UNeonAnimInstance* GetAnimInstance() const;

	UFUNCTION(BlueprintCallable,Category="Neon|Ability",Meta = (ExpandEnumAsExecs = "Branches"))
	const UNeonShootWeaponDataAsset* GetShootWeaponDataAsset(ENeonShootWeaponGABlueprintSuccess& Branches);
	
	const virtual  UNeonShootWeaponDataAsset* GetShootWeaponDataAssetInner() const;

	UFUNCTION(BlueprintCallable, BlueprintPure,Category="Neon|Ability")
	FName GetCurrentFireMontageSectionName() const;

	UFUNCTION(BlueprintCallable, BlueprintPure,Category="Neon|Ability")
	float GetFireMontageRate();

	UFUNCTION(BlueprintCallable, BlueprintPure,Category="Neon|Ability")
	float GetFireMontageWeight();

	UFUNCTION(BlueprintCallable, BlueprintPure,Category="Neon|Ability")
	float GetFireIsNeedDelay(bool& bIsNeed);
};
