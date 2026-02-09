// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWeaponStockpileReticleWidget.h"
#include "LyraWeaponInstance.h"
#include "NeonShootStockpileWeaponInstance.h"
#include "NeonShootWeaponDataAsset.h"
#include "Animation/UMGSequencePlayer.h"
#include "Animation/WidgetAnimation.h"
#include "Components/ProgressBar.h"

void UNeonWeaponStockpileReticleWidget::UpateStockpileProgressBar_Implementation(float DeltaTime)
{
	if (!WeaponInstance.IsValid())
		return;

	UNeonShootStockpileWeaponInstance* StockpileWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(WeaponInstance.Get());
	if (!StockpileWeaponInstance)
		return;

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(StockpileWeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset)
		return;

	if (ShootWeaponDataAsset->StockpileThroldValue <= 0.f)
		return;

	float Percent = StockpileWeaponInstance->GetCurrentStockpileValue() / ShootWeaponDataAsset->StockpileMaxValue;
	Percent = FMath::Clamp(Percent, 0.f, 1.f);

	
	if (FMath::IsNearlyEqual(Percent, LastStockpilePercent, 0.001f))
	{
		return;
	}
	LastStockpilePercent = Percent;

	if (IsValid(ProgressBar))
	{
		ProgressBar->SetPercent(Percent);
	}
	
	if (AnimOnEnergy)
	{
		bool bAnimIsActive = false;
		float AnimationLength = AnimOnEnergy->GetEndTime();
		float TargetTime = Percent * AnimationLength;
		
		if (AnimOnEnergyHandle.IsValid())
		{
			if (FWidgetAnimationState* AnimationState = AnimOnEnergyHandle.GetAnimationState())
			{
				AnimationState->SetCurrentTime(TargetTime);
				AnimationState->Pause();
				bAnimIsActive = true;
			}
		}
		
		if (!bAnimIsActive)
		{
			AnimOnEnergyHandle = PlayAnimation(AnimOnEnergy, TargetTime, 1, EUMGSequencePlayMode::Forward, 0.f, true);
			PauseAnimation(AnimOnEnergy);
		}
	}
}

void UNeonWeaponStockpileReticleWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpateStockpileProgressBar(InDeltaTime);
}

void UNeonWeaponStockpileReticleWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (AnimOnEnergy)
	{
		AnimOnEnergyHandle = PlayAnimation(AnimOnEnergy, 0.f, 1, EUMGSequencePlayMode::Forward, 0.f, true);
		LastStockpilePercent = -1.f;
		if (IsValid(ProgressBar))
		{
			ProgressBar->SetPercent(0.f);
		}
	}
}
