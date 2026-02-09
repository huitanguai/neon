// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonWeaponWidgetBase.h"
#include "NeonWepaonContinuKillTips.h"
#include "NeonWeaponKillTipsContainer.generated.h"

class ANeonCharacterBase;
/**
 * 
 */
UCLASS()
class UNeonWeaponKillTipsContainer : public UNeonWeaponWidgetBase
{
	GENERATED_BODY()

protected:
	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UNeonWepaonContinuKillTips> WBP_kill_lv1;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UNeonWepaonContinuKillTips> WBP_kill_lv2;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UNeonWepaonContinuKillTips> WBP_kill_lv3;

	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponKillTarget(UNeonShootWeaponInstance* Weapon,AActor* HitCharacter);
	
	UFUNCTION(BlueprintNativeEvent)
	UNeonWepaonContinuKillTips* RefreshKillLevelVisibilty();

	UFUNCTION(BlueprintNativeEvent)
	UNeonWepaonContinuKillTips* GetCurrentVisibleTips();
	
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

	int32 CurrentContinueKillCount = 0;
	float ResetContinueKillCountTimer = 0.f;

	FTimerHandle PlayDisappearAnimationHandle;
	
	UFUNCTION(BlueprintNativeEvent)
	void InvalidatePlayDisappearAnimationHandle();
};
