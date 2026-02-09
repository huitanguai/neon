// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "NeonCommonUserWidgetBase.generated.h"

class ULyraInventoryItemInstance;
class UNeonShootWeaponInstance;
class UNeonWeaponStateComponent;
class ULyraWeaponInstance;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCommonUserWidgetBase : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent)
	void OnShow();

	UFUNCTION(BlueprintNativeEvent)
	void OnHide();
};
