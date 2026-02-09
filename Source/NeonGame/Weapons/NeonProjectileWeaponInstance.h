// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LyraWeaponInstance.h"
#include "NeonProjectileWeaponInstance.generated.h"

/**
 * ProjectileWeaponInstance
 */
UCLASS()
class  UNeonProjectileWeaponInstance : public ULyraWeaponInstance
{
	GENERATED_BODY()

public:
	// 重写：获取装备动画（拔雷动画）
	virtual UAnimMontage* GetEquipMontageInternal() override;

	// 重写：获取卸载动画（收雷动画）
	virtual UAnimMontage* GetUnequipMontageInternal() override;
};
