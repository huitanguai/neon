// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonPersistentReticleWidget.h"

#include "NeonWeaponStateComponent.h"
#include "Base/Character/NeonCharacterBase.h"

void UNeonPersistentReticleWidget::InitializeFromWeapon(ULyraWeaponInstance* InWeapon)
{
	Super::InitializeFromWeapon(InWeapon);
	//BindEvents
	if (WeaponStateComponent.IsValid())
	{
		if (!WeaponStateComponent->OnWeaponHitTarget.IsAlreadyBound(this, &UNeonPersistentReticleWidget::OnHitTarget))
		{
			WeaponStateComponent->OnWeaponHitTarget.AddDynamic(this, &UNeonPersistentReticleWidget::OnHitTarget);
		}

		if (!WeaponStateComponent->OnWeaponKillTarget.IsAlreadyBound(this, &UNeonPersistentReticleWidget::OnKillTarget))
		{
			WeaponStateComponent->OnWeaponKillTarget.AddDynamic(this, &UNeonPersistentReticleWidget::OnKillTarget);
		}

		WeaponStateComponent -> SetPersistentReticleWidget(this);
	}
}

void UNeonPersistentReticleWidget::NativeDestruct()
{
	Super::NativeDestruct();
	if (WeaponStateComponent.IsValid())
	{
		if (WeaponStateComponent->OnWeaponHitTarget.IsAlreadyBound(this, &UNeonPersistentReticleWidget::OnHitTarget))
		{
			WeaponStateComponent->OnWeaponHitTarget.RemoveDynamic(this, &UNeonPersistentReticleWidget::OnHitTarget);
		}
	
		if (WeaponStateComponent->OnWeaponKillTarget.IsAlreadyBound(this, &UNeonPersistentReticleWidget::OnKillTarget))
		{
			WeaponStateComponent->OnWeaponKillTarget.RemoveDynamic(this, &UNeonPersistentReticleWidget::OnKillTarget);
		}
	}
}

void UNeonPersistentReticleWidget::ReplayAnimation_Implementation(UWidgetAnimation* Animation)
{
	if (!Animation) return;
	if (!Hit_Elimaination) return;
	if (!Kill_Elimaination) return;

	if (Animation == AnimOnKill)
	{
		if (IsAnimationPlaying(AnimOnHit))
		{
			StopAnimation(AnimOnHit);
			Hit_Elimaination->SetVisibility(ESlateVisibility::Collapsed);
		}
		Kill_Elimaination->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (Animation == AnimOnHit)
	{
		if (IsAnimationPlaying(AnimOnKill))
		{
			return;
		}
		Hit_Elimaination->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (IsAnimationPlaying(Animation))
	{
		StopAnimation(Animation);
	}

	SetAnimationCurrentTime(Animation, 0.f);
	PlayAnimationForward(Animation);
}

void UNeonPersistentReticleWidget::OnHitTarget_Implementation(UNeonShootWeaponInstance* HitWeaponInstance,
                                                              AActor* HitCharacter)
{
	if (!IsValid(HitCharacter)) return;
	if (ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(HitCharacter))
	{
		if (!CharacterBase->IsAlive()) return;
	}
	ReplayAnimation(AnimOnHit);
}

void UNeonPersistentReticleWidget::OnKillTarget_Implementation(UNeonShootWeaponInstance* HitWeaponInstance,
	AActor* HitCharacter)
{
	ReplayAnimation(AnimOnKill);
}
