// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCam_DiveAim.h"

#include "Curves/CurveVector.h"
#include "Camera/CameraManager/NeonPlayerCameraManager.h"

void UNeonCam_DiveAim::OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode)
{
	Super::OnBecomeActive(ViewTarget, PreviouslyActiveMode);
	CurrentAdditiveSocketOffset = FVector::ZeroVector;
	bHasAdditiveSocketOffset = false;
}

void UNeonCam_DiveAim::OnRemovedFromStack()
{
	Super::OnRemovedFromStack();
	CurrentAdditiveSocketOffset = FVector::ZeroVector;
	bHasAdditiveSocketOffset = false;
}

void UNeonCam_DiveAim::UpdateCamera(AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime,
                                    FTViewTarget& OutVT)
{
	FVector TargetAdditiveOffset = FVector::ZeroVector;

	if (IsValid(ViewTarget) && PlayerCamera && PlayerCamera->PCOwner && AdditiveSocketOffsetCurve)
	{
		const FVector Velocity = ViewTarget->GetVelocity();
		const FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.f);

		if (HorizontalVelocity.SizeSquared() >= FMath::Square(MinHorizontalSpeedForOffset))
		{
			const float MoveYaw = HorizontalVelocity.Rotation().Yaw;
			const float CameraYaw = PlayerCamera->PCOwner->GetControlRotation().Yaw;
			const float SignedYawDelta = FMath::FindDeltaAngleDegrees(CameraYaw, MoveYaw);
			TargetAdditiveOffset = AdditiveSocketOffsetCurve->GetVectorValue(SignedYawDelta);
		}
	}

	if (!bHasAdditiveSocketOffset || bSkipNextInterpolation || DeltaTime <= UE_KINDA_SMALL_NUMBER)
	{
		CurrentAdditiveSocketOffset = TargetAdditiveOffset;
		bHasAdditiveSocketOffset = true;
	}
	else
	{
		CurrentAdditiveSocketOffset = FMath::VInterpTo(CurrentAdditiveSocketOffset, TargetAdditiveOffset, DeltaTime,
		                                               AdditiveSocketOffsetInterpSpeed);
	}

	Super::UpdateCamera(ViewTarget, CineCamComp, DeltaTime, OutVT);
}

FTransform UNeonCam_DiveAim::GetBaseCameraToPivot(const AActor* ViewTarget)
{
	FTransform BaseCamToPivot = Super::GetBaseCameraToPivot(ViewTarget);
	BaseCamToPivot.SetLocation(BaseCamToPivot.GetLocation() + CurrentAdditiveSocketOffset);
	return BaseCamToPivot;
}
