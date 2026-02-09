// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonWeaponWidgetBase.h"
#include "NeonWeaponStateWidgetBase.generated.h"

class UCanvasPanel;
class UImage;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonWeaponStateWidgetBase : public UNeonWeaponWidgetBase
{
	GENERATED_BODY()

	virtual void InitializeFromWeapon(ULyraWeaponInstance* InWeapon) override;

	virtual void NativeDestruct() override;

protected:
	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UImage> Block;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UImage> Jump;

	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimJump;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> JumpPanel;
	
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponJumpBullet(UNeonShootWeaponInstance* Weapon);

	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponBlockBullet(UNeonShootWeaponInstance* Weapon);

	FTimerHandle BlockTimerHandle;
	FTimerHandle JumpTimerHandle;
};
