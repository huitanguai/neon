// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonReticleWidgetBase.h"
#include "NeonWeaponStockpileReticleWidget.generated.h"

class UProgressBar;
/**
 * 
 */
UCLASS()
class  UNeonWeaponStockpileReticleWidget : public UNeonReticleWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual void NativeConstruct() override;
	
	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar;

	UFUNCTION(BlueprintNativeEvent)
	void UpateStockpileProgressBar(float DeltaTime);
	
	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimOnEnergy;
	
	float LastStockpilePercent = -1.f;

private:
	UPROPERTY(Transient)
	FWidgetAnimationHandle AnimOnEnergyHandle;
};
