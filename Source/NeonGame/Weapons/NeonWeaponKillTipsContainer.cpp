// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWeaponKillTipsContainer.h"
#include "Engine/World.h"
#include "NeonGlobalWeaponDataAsset.h"
#include "NeonGlobalWeaponSubsystem.h"
#include "NeonWeaponStateComponent.h"
#include "TimerManager.h"

void UNeonWeaponKillTipsContainer::OnWeaponKillTarget_Implementation(UNeonShootWeaponInstance* Weapon,
                                                                     AActor* HitCharacter)
{
	InvalidatePlayDisappearAnimationHandle();
	
	UNeonWepaonContinuKillTips* PreviousTips = GetCurrentVisibleTips();
	
	CurrentContinueKillCount++;
	ResetContinueKillCountTimer = 0.f;
	
	UNeonWepaonContinuKillTips* CurrentTips = RefreshKillLevelVisibilty();
	if (CurrentTips)
	{
		CurrentTips -> SetKillText(CurrentContinueKillCount);
		if (CurrentTips != PreviousTips)
		{
			CurrentTips -> PlayShowAnimation();
		}
		CurrentTips -> CheckStopAnimationWhenShow();
	}
	
}

UNeonWepaonContinuKillTips* UNeonWeaponKillTipsContainer::RefreshKillLevelVisibilty_Implementation()
{
	if (IsValid(WBP_kill_lv1))
	{
		WBP_kill_lv1->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(WBP_kill_lv2))
	{
		WBP_kill_lv2->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(WBP_kill_lv3))
	{
		WBP_kill_lv3->SetVisibility(ESlateVisibility::Collapsed);
	}
	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!GlobalWeaponDataAsset) return nullptr;
	if (CurrentContinueKillCount >= GlobalWeaponDataAsset->ContinueKillLevel3)
	{
		if (IsValid(WBP_kill_lv3))
		{
			WBP_kill_lv3->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		return WBP_kill_lv3;
	}
	
	if (CurrentContinueKillCount >= GlobalWeaponDataAsset->ContinueKillLevel2)
	{
		if (IsValid(WBP_kill_lv2))
		{
			WBP_kill_lv2->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		return WBP_kill_lv2;
	}
	
	if (CurrentContinueKillCount >= GlobalWeaponDataAsset->ContinueKillLevel1)
	{
		if (IsValid(WBP_kill_lv1))
		{
			WBP_kill_lv1->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		return WBP_kill_lv1;
	}

	return nullptr;
}

UNeonWepaonContinuKillTips* UNeonWeaponKillTipsContainer::GetCurrentVisibleTips_Implementation()
{
	if (IsValid(WBP_kill_lv3) && WBP_kill_lv3->GetVisibility() == ESlateVisibility::HitTestInvisible)
		return WBP_kill_lv3;
	if (IsValid(WBP_kill_lv2) && WBP_kill_lv2->GetVisibility() == ESlateVisibility::HitTestInvisible)
		return WBP_kill_lv2;
	if (IsValid(WBP_kill_lv1) && WBP_kill_lv1->GetVisibility() == ESlateVisibility::HitTestInvisible)
		return WBP_kill_lv1;
	return nullptr;
}

void UNeonWeaponKillTipsContainer::NativeConstruct()
{
	Super::NativeConstruct();
	CurrentContinueKillCount = 0;
	ResetContinueKillCountTimer = 0.f;
	RefreshKillLevelVisibilty();
}

void UNeonWeaponKillTipsContainer::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	//GetWeaponStateComponent
	if (!WeaponStateComponent.IsValid())
	{
		if (APawn* Pawn = GetOwningPlayerPawn())
		{
			WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(Pawn);
			if (WeaponStateComponent.Get())
			{
				if (!WeaponStateComponent->OnWeaponKillTarget.IsAlreadyBound(this, &UNeonWeaponKillTipsContainer::OnWeaponKillTarget))
				{
					WeaponStateComponent->OnWeaponKillTarget.AddDynamic(this, &UNeonWeaponKillTipsContainer::OnWeaponKillTarget);
				}
			}
		}
	}


	if (UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this))
	{
		ResetContinueKillCountTimer += InDeltaTime;
		if (ResetContinueKillCountTimer >= GlobalWeaponDataAsset->ContinueKillResetTime && CurrentContinueKillCount > 0)
		{
			CurrentContinueKillCount = 0;
			ResetContinueKillCountTimer = 0.f;

			InvalidatePlayDisappearAnimationHandle();
			
			UNeonWepaonContinuKillTips* PreviousTips = GetCurrentVisibleTips();
			bool bIsPlayAnimation = false;
			if (IsValid(PreviousTips))
			{
				bIsPlayAnimation = PreviousTips -> PlayDisappearAnimation();
			}
			
			if (bIsPlayAnimation)
			{
				UWorld* World = GetWorld();
				if (!World) return;
				
				// 创建定时器回收特效
				World->GetTimerManager().SetTimer(
					PlayDisappearAnimationHandle,
					[this]()
					{
						RefreshKillLevelVisibilty();
					},
					3.f,
					false
				);
			}
			else
			{
				RefreshKillLevelVisibilty();
			}
			
		}
	}
}

void UNeonWeaponKillTipsContainer::NativeDestruct()
{
	if (WeaponStateComponent.Get())
	{
		if (WeaponStateComponent->OnWeaponKillTarget.IsAlreadyBound(this, &UNeonWeaponKillTipsContainer::OnWeaponKillTarget))
		{
			WeaponStateComponent->OnWeaponKillTarget.RemoveDynamic(this, &UNeonWeaponKillTipsContainer::OnWeaponKillTarget);
		}
	}
	
	InvalidatePlayDisappearAnimationHandle();
	
	Super::NativeDestruct();
}

void UNeonWeaponKillTipsContainer::InvalidatePlayDisappearAnimationHandle_Implementation()
{
	if (PlayDisappearAnimationHandle.IsValid())
	{
		UWorld* World = GetWorld();
		if (!World) return;
		World->GetTimerManager().ClearTimer(PlayDisappearAnimationHandle);
	}
}
