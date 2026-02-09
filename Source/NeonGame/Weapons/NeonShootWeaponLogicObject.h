// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonShootWeaponInstance.h"
#include "NeonWeaponLogicObject.h"
#include "NeonShootWeaponLogicObject.generated.h"

/**
 * 远程武器logic基类
 */
UCLASS()
class UNeonShootWeaponLogicObject : public UNeonWeaponLogicObject
{
	GENERATED_BODY()
public:
	virtual void BindEvents() override;
	virtual void UnBindEvents() override;
	UFUNCTION()
	virtual void OnWeaponStartFire(UNeonShootWeaponInstance* WeaponInstance);
	UFUNCTION()
	virtual void OnWeaponStopFire(UNeonShootWeaponInstance* WeaponInstance);
	UFUNCTION()
	virtual void OnWeaponShoot(UNeonShootWeaponInstance* WeaponInstance);

	UNeonShootWeaponDataAsset* GetWeaponData() const
	{
		if (OwnerWeaponInstance.IsValid())
		{
			return Cast<UNeonShootWeaponDataAsset>(OwnerWeaponInstance -> GetWeaponData());
		}
		return nullptr;
	}
};
