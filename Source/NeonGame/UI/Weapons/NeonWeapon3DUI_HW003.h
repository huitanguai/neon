// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "NeonWeapon3DUI_HW003.generated.h"

class UProgressBar;;




UCLASS(Blueprintable)
class UNeonWeapon3DUI_HW003 : public UUserWidget
{
	GENERATED_BODY()


protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar;

	UFUNCTION(BlueprintNativeEvent)
	void UpateStockpileProgressBar(float DeltaTime);

	UPROPERTY(Transient, BlueprintReadWrite, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimOnEnergy;

	float LastStockpilePercent = -1.f;

private:
	UPROPERTY(Transient)
	FWidgetAnimationHandle AnimOnEnergyHandle;
};
