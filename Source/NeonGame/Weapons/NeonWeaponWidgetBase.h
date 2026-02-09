// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "UMGExtCore/UMGExtUserWidget.h"
#include "NeonWeaponWidgetBase.generated.h"

class ULyraInventoryItemInstance;
class UNeonShootWeaponInstance;
class UNeonWeaponStateComponent;
class ULyraWeaponInstance;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonWeaponWidgetBase : public UUMGExtUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	virtual void InitializeFromWeapon(ULyraWeaponInstance* InWeapon);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool GetIsAiming();
protected:
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<ULyraWeaponInstance> WeaponInstance;

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<ULyraInventoryItemInstance> InventoryInstance;
	
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UNeonShootWeaponInstance> ShootWeaponInstance;

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UNeonWeaponStateComponent> WeaponStateComponent;
};
