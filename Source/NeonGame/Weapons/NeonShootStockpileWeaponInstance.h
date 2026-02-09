// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonShootWeaponInstance.h"
#include "NeonShootStockpileWeaponInstance.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWeaponBoom);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWeaponReachStockpileThrold);


/**
 * 蓄力机制远程武器实例
 */
UCLASS()
class UNeonShootStockpileWeaponInstance : public UNeonShootWeaponInstance
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable,BlueprintPure)
	float GetCurrentStockpileValue();
	
	UFUNCTION(BlueprintNativeEvent)
	void StartStockpile();

	UFUNCTION(BlueprintNativeEvent)
	void StopStockpile();

	void CompareClientAndSetFireStockpileValue(float ClientValue,int32 ReportShootID);

	float GetFireStockpileValue(int32 CheckShootID);

	void RemoveFireStockpileValue(int32 CheckShootID);

	void StockpileBoomInServer();

	FWeaponBoom OnWeaponBoom;

	FWeaponReachStockpileThrold OnWeaponReachStockpileThrold;

	UFUNCTION()
	FLinearColor CalculateStockpileColor(float InStockpileValue, const UNeonShootWeaponDataAsset* InShootWeaponDataAsset) const;

	virtual void ConfigureDelayTraceColor(UFXSystemComponent* FXComponent,const UNeonShootWeaponDataAsset* ShootWeaponDataAsset) override;

	float CaculateStockpileBulletRadius(float InStockpileValue, const UNeonShootWeaponDataAsset* InShootWeaponDataAsset) const;

	virtual float GetBulletRaidus() override;
	virtual float GetDelayTraceScale() override;

	UFUNCTION(BlueprintNativeEvent)
	void PlayBoomEffect();
	
	int32 GetAttackLevel(float CurrentStockpileValue = -1);
protected:
	virtual void Tick(float DeltaSeconds) override;

	virtual void OnUnequipped() override;

	virtual void OnShoot() override;

	virtual bool ShootBulletInner() override;

	//蓄力开始特效
	UPROPERTY()
	TObjectPtr<UFXSystemComponent> StockpileStartFX;
	
	//蓄力特效
	UPROPERTY()
	TObjectPtr<UFXSystemComponent> StockpileFX;
	
	//蓄力值
	UPROPERTY()
	float StockpileValue = 0.f;

	//上一次蓄力值 用于做特效表现
	UPROPERTY()
	float LastStockpileValue = 0.f;

	UPROPERTY()
	bool bIsStartStockpile = false;

	UPROPERTY()
	bool bIsAlreadyPlayMaxStockpileSoundEvent = false;
	
	//开火时刻的蓄力值 用于计算伤害
	UPROPERTY()
	TMap<int32,float> FireStockpileValueMap;

	UFUNCTION(BlueprintNativeEvent)
	void TickStockpile(float DeltaTime);
	
	UPROPERTY()
	TObjectPtr<UCameraShakeBase> LastStockpileShake = nullptr;
	///蓄力------------------end------------------------
};
