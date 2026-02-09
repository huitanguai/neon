// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonShootStockpileWeaponInstance.h"
#include "NeonShootWeaponInstance.h"
#include "AbilitySystem/Abilities/NeonGameplayAbility_Range.h"
#include "NeonRocketWeaponInstance.generated.h"

class UNeonBackblastDataAsset;
enum class EGrenadeDetonationType : uint8;
class ANeonProjectileBase;
/**
 * 
 */
UCLASS()
class UNeonRocketWeaponInstance : public UNeonShootStockpileWeaponInstance
{
	GENERATED_BODY()

	virtual bool ShootBulletInner() override;

	virtual bool ShootBulletOnceInner(FNeonAIShootTargetInfo& ShootTargetInfo) override;

	virtual void PlayFireEffectInner() override;
	
	void UpdateAmmunitionBones(int32 CurrentLeftBulletNum);

	virtual void OnShoot() override;

	virtual void OnInstigatorSet() override;
	
	virtual void OnEquipped() override;

	virtual void OnReloadStartInner() override;
	
	virtual void OnReload(int32 ServerNotifyLeftBulletNum,int32 ServerNotifySpareBulletNum) override;

	void ServerHandleBackblastEffect();

	UPROPERTY(EditDefaultsOnly, Category = "Backblast")
	TSoftObjectPtr<UNeonBackblastDataAsset> BackblastDataAsset;


public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config|Constraint")
	FProjectileCalculationParams CalculationParams = FProjectileCalculationParams();
	
	UFUNCTION(BlueprintNativeEvent)
	void RocketPerformShoot(int32 CurrentLeftBulletNum);

	UFUNCTION()
	bool ServerCheckStockpileIsCanShoot(int32 RocketShootID);
};
