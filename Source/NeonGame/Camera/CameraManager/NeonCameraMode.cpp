// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonCameraMode.h"
#include "NeonPlayerCameraManager.h"
#include "Camera/CameraShakeBase.h"
#include "Player/NeonPlayerController.h"

UNeonCameraMode::UNeonCameraMode()
{
}

FString  UNeonCameraMode::DisplayDebug()
{
	return FString();
}

void UNeonCameraMode::UpdateCameraModeData(const FNeonCameraData* InCameraData)
{
}

ANeonPlayerController* UNeonCameraMode::GetOwningNeonPC() const
{
	return PlayerCamera ? Cast<ANeonPlayerController>(PlayerCamera->PCOwner) : nullptr;
}

void UNeonCameraMode::SkipNextInterpolation()
{
	bSkipNextInterpolation = true;
}

void UNeonCameraMode::OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode)
{
	if (PlayerCamera != nullptr)
	{
		PlayerCamera->ResetViewPitchLimits();
	}

	bIsActive = true;
}

void UNeonCameraMode::OnBecomeInactive(AActor* ViewTarget, UNeonCameraMode* NewActiveMode)
{
	bIsActive = false;
}

void UNeonCameraMode::OnCreated()
{
}

void UNeonCameraMode::UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime, FTViewTarget& OutVT)
{
	auto DA = PostProcessData.LoadSynchronous();
	if (IsValid(DA))
	{
		OutVT.POV.PostProcessSettings = DA->PostProcessSettings;
	}
	else
	{
		OutVT.POV.PostProcessSettings = FPostProcessSettings();
	}
}

bool UNeonCameraMode::ShouldLockOutgoingPOV() const
{
	return TransitionParams.bLockOutgoing;
}

void UNeonCameraMode::CameraShakeNotify(FTimerHandle& TimerHandle,ECameraEffectType EffectType,UCurveBase* Curve,float TimeStamp)
{
	
}
