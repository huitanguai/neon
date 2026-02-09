// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonWeaponWidgetBase.h"
#include "UI/Weapons/CircumferenceMarkerWidget.h"
#include "NeonPersistentReticleWidget.generated.h"

/**
 * 常驻准心
 */
UCLASS()
class  UNeonPersistentReticleWidget : public UNeonWeaponWidgetBase
{
	GENERATED_BODY()

protected:
	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UCircumferenceMarkerWidget> Hit_Elimaination;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UCircumferenceMarkerWidget> Kill_Elimaination;

	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimOnHit;

	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimOnKill;
	
	virtual void InitializeFromWeapon(ULyraWeaponInstance* InWeapon) override;

	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void OnHitTarget(UNeonShootWeaponInstance* HitWeaponInstance,AActor* HitCharacter);

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void OnKillTarget(UNeonShootWeaponInstance* HitWeaponInstance,AActor* HitCharacter);

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void ReplayAnimation(UWidgetAnimation* Animation);
};
