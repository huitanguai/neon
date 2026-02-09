// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Equipment/LyraGameplayAbility_FromEquipment.h"
#include "NeonGameplayAbility_Weapon.generated.h"

class UNeonWeaponStateComponent;
class UNeonShootWeaponInstance;
/**
 * Neon武器基类GA
 */
UCLASS()
class  UNeonGameplayAbility_Weapon : public ULyraGameplayAbility_FromEquipment
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Neon|Ability")
	UNeonWeaponStateComponent* GetNeonWeaponStateComponent();

	TWeakObjectPtr<UNeonWeaponStateComponent> WeaponStateComponent;

	UFUNCTION(BlueprintCallable, Category="Neon|Ability")
	USkeletalMeshComponent* GetNeonShowWeaponSkeletalMeshComponent();
};
