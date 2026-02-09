#include "NeonWeaponReloadWidgetBase.h"

#include "NeonShootWeaponDataAsset.h"
#include "NeonWeaponStateComponent.h"
#include "Animation/WidgetAnimation.h"
#include "Components/CanvasPanel.h"

void UNeonWeaponReloadWidgetBase::InitializeFromWeapon(ULyraWeaponInstance* InWeapon)
{
	Super::InitializeFromWeapon(InWeapon);

	if (WeaponStateComponent.IsValid())
	{
		if (!WeaponStateComponent->OnWeaponReloadStart.IsAlreadyBound(
			this, &UNeonWeaponReloadWidgetBase::OnWeaponReloadStartEvent))
		{
			WeaponStateComponent->OnWeaponReloadStart.AddDynamic(this, &UNeonWeaponReloadWidgetBase::OnWeaponReloadStartEvent);
		}
		
		if (!WeaponStateComponent->OnWeaponReloadEnd.IsAlreadyBound(
			this, &UNeonWeaponReloadWidgetBase::OnWeaponReloadEndEvent))
		{
			WeaponStateComponent->OnWeaponReloadEnd.AddDynamic(this, &UNeonWeaponReloadWidgetBase::OnWeaponReloadEndEvent);
		}
	}
	
	if (ReloadPanel)
	{
		ReloadPanel->SetRenderOpacity(0.f);
	}
}


void UNeonWeaponReloadWidgetBase::NativeDestruct()
{
	Super::NativeDestruct();
	if (WeaponStateComponent.IsValid())
	{
		if (!WeaponStateComponent->OnWeaponReloadStart.IsAlreadyBound(this, &ThisClass::OnWeaponReloadStartEvent))
		{
			WeaponStateComponent->OnWeaponReloadStart.AddDynamic(this, &ThisClass::OnWeaponReloadStartEvent);
		}
		if (!WeaponStateComponent->OnWeaponReloadEnd.IsAlreadyBound(this, &ThisClass::OnWeaponReloadEndEvent))
		{
			WeaponStateComponent->OnWeaponReloadEnd.AddDynamic(this, &ThisClass::OnWeaponReloadEndEvent);
		}
	}
}

void UNeonWeaponReloadWidgetBase::OnWeaponReloadEndEvent_Implementation(UNeonShootWeaponInstance* Weapon)
{
	if (ReloadPanel)
	{
		ReloadPanel->SetRenderOpacity(0.f);
	}
	
	if (AnimReload && IsAnimationPlaying(AnimReload))
	{
		StopAnimation(AnimReload);
	}

	
	// // 3. 清理（停止）我们之前设置的计时器
	// // 这是非常重要的一步，防止计时器在未来错误地触发
	// if (GetWorld())
	// {
	// 	GetWorld()->GetTimerManager().ClearTimer(JumpTimerHandle);
	// }
}

void UNeonWeaponReloadWidgetBase::OnWeaponReloadStartEvent_Implementation(UNeonShootWeaponInstance* Weapon)
{
	float DesiredPlayLength = 1.f; 
	if (ShootWeaponInstance.IsValid())
	{
		if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
		{
			DesiredPlayLength = ShootWeaponDataAsset->ReloadTime;
		}
	}
	if (AnimReload && ReloadPanel)
	{
		if (DesiredPlayLength > 0.0f)
		{
			const float OriginalAnimationLength = AnimReload->GetEndTime();

			const float NewPlayRate = OriginalAnimationLength / DesiredPlayLength;

			ReloadPanel->SetRenderOpacity(1.f);
        
			// // 这是一个好习惯，防止连续快速调用时计时器叠加
			// GetWorld()->GetTimerManager().ClearTimer(JumpTimerHandle);

			// 注意：这里不再需要保存 Handle，因为我们用自己的计时器来管理结束事件
			PlayAnimation(AnimReload, 0.f, 1, EUMGSequencePlayMode::Forward, NewPlayRate);

			// TWeakObjectPtr<UCanvasPanel> JumpPanelWeakPtr = JumpPanel;
			// GetWorld()->GetTimerManager().SetTimer(
			// 	JumpTimerHandle,
			// 	[JumpPanelWeakPtr]() // Lambda中不再需要捕获动画，因为动画的生命周期由UMG自己管理
			// 	{
			// 		if (JumpPanelWeakPtr.IsValid())
			// 		{
			// 			// 动画播放完毕后，隐藏UI
			// 			JumpPanelWeakPtr->SetRenderOpacity(0.f);
			// 		}
			// 	},
			// 	DesiredPlayLength, // 使用我们期望的播放时长
			// 	false
			// );
		}
		else
		{
			// 如果期望时长为0或负数，直接设置为最终状态
			ReloadPanel->SetRenderOpacity(0.f);
		}
	}
}
