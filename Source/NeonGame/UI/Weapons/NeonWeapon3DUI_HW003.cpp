// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonWeapon3DUI_HW003.h"
#include "Components/ProgressBar.h"
#include "Character/LyraCharacter.h"
#include "Animation/UMGSequencePlayer.h"
#include "Animation/WidgetAnimation.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Weapons/NeonShootStockpileWeaponInstance.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonWeapon3DUI_HW003)


void UNeonWeapon3DUI_HW003::UpateStockpileProgressBar_Implementation(float DeltaTime)
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController)) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PlayerController->GetPawn());
	if (!IsValid(LC)) return;
	UNeonWeaponStateComponent* WSC = LC->GetWeaponStateComponent();
	if (!IsValid(WSC)) return;
	UNeonShootStockpileWeaponInstance* StockpileWeaponInstance = Cast<UNeonShootStockpileWeaponInstance>(WSC->GetActiveEquipItemInstance());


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

void UNeonWeapon3DUI_HW003::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpateStockpileProgressBar(InDeltaTime);
}

void UNeonWeapon3DUI_HW003::NativeConstruct()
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