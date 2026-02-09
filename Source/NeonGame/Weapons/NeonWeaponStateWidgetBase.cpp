// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWeaponStateWidgetBase.h"

#include "NeonShootWeaponDataAsset.h"
#include "NeonWeaponStateComponent.h"
#include "TimerManager.h"
#include "Animation/WidgetAnimation.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"

void UNeonWeaponStateWidgetBase::InitializeFromWeapon(ULyraWeaponInstance* InWeapon)
{
	Super::InitializeFromWeapon(InWeapon);
	//BindEvents
	if (WeaponStateComponent.IsValid())
	{
		if (!WeaponStateComponent->OnWeaponJumpBullet.IsAlreadyBound(
			this, &UNeonWeaponStateWidgetBase::OnWeaponJumpBullet))
		{
			WeaponStateComponent->OnWeaponJumpBullet.AddDynamic(this, &UNeonWeaponStateWidgetBase::OnWeaponJumpBullet);
		}
		if (!WeaponStateComponent->OnWeaponBlockBullet.IsAlreadyBound(
			this, &UNeonWeaponStateWidgetBase::OnWeaponBlockBullet))
		{
			WeaponStateComponent->OnWeaponBlockBullet.
			                      AddDynamic(this, &UNeonWeaponStateWidgetBase::OnWeaponBlockBullet);
		}
	}
	if (Jump.Get())
	{
		Jump->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Block.Get())
	{
		Block->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (JumpPanel.Get())
	{
		JumpPanel->SetRenderOpacity(0.f);
	}
}

void UNeonWeaponStateWidgetBase::NativeDestruct()
{
	//UnBindEvents
	if (WeaponStateComponent.IsValid())
	{
		if (WeaponStateComponent->OnWeaponJumpBullet.IsAlreadyBound(
			this, &UNeonWeaponStateWidgetBase::OnWeaponJumpBullet))
		{
			WeaponStateComponent->OnWeaponJumpBullet.RemoveDynamic(this, &UNeonWeaponStateWidgetBase::OnWeaponJumpBullet);
		}
		if (WeaponStateComponent->OnWeaponBlockBullet.IsAlreadyBound(
			this, &UNeonWeaponStateWidgetBase::OnWeaponBlockBullet))
		{
			WeaponStateComponent->OnWeaponBlockBullet.RemoveDynamic(
				this, &UNeonWeaponStateWidgetBase::OnWeaponBlockBullet);
		}
	}
	Super::NativeDestruct();
}

void UNeonWeaponStateWidgetBase::OnWeaponJumpBullet_Implementation(UNeonShootWeaponInstance* Weapon)
{
	UWorld* World = GetWorld();
	if (!World) return;

	if (AnimJump)
	{
		JumpPanel->SetRenderOpacity(1.f);

		float AnimationLength = AnimJump->GetEndTime();
		TWeakObjectPtr<UWidgetAnimation> NewJumpAnim = AnimJump;
		PlayAnimation(NewJumpAnim.Get());
		TWeakObjectPtr<UCanvasPanel> JumpPanelWeakPtr = JumpPanel;
		GetWorld()->GetTimerManager().SetTimer(
			JumpTimerHandle,
			[JumpPanelWeakPtr,NewJumpAnim]()
			{
				if (JumpPanelWeakPtr.IsValid())
				{
					JumpPanelWeakPtr->SetRenderOpacity(0.f);
				}
				if (NewJumpAnim.IsValid())
				{
					NewJumpAnim->ConditionalBeginDestroy();
				}
			},
			AnimationLength,
			false
		);
	}
}

void UNeonWeaponStateWidgetBase::OnWeaponBlockBullet_Implementation(UNeonShootWeaponInstance* Weapon)
{
	UWorld* World = GetWorld();
	if (!World) return;
	float BlockBulletIconStayTime = 1.f;
	if (ShootWeaponInstance.IsValid())
	{
		if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData()))
		{
			BlockBulletIconStayTime = ShootWeaponDataAsset->BlockBulletIconStayTime;
		}
	}

	if (Jump.Get())
	{
		Jump->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	if (Block.Get())
	{
		Block->SetVisibility(ESlateVisibility::Collapsed);
		if (BlockTimerHandle.IsValid())
		{
			World->GetTimerManager().ClearTimer(BlockTimerHandle);
		}

		TWeakObjectPtr<UImage> BlockWeakPtr = Block;
		GetWorld()->GetTimerManager().SetTimer(
			BlockTimerHandle,
			[BlockWeakPtr]()
			{
				if (BlockWeakPtr.IsValid())
				{
					BlockWeakPtr->SetVisibility(ESlateVisibility::Hidden);
				}
			},
			BlockBulletIconStayTime,
			false
		);
	}
}
