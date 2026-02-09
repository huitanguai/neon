// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCam_Sprint.h"

void UNeonCam_Sprint::OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode)
{
	Super::OnBecomeActive(ViewTarget, PreviouslyActiveMode);
	AccTime = 0.f;
}

void UNeonCam_Sprint::UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime, struct FTViewTarget& OutVT)
{
	Super::UpdateCamera(ViewTarget, CineCamComp, DeltaTime, OutVT);
	AccTime += DeltaTime;
}

FTransform UNeonCam_Sprint::ComputeCameraToWorld(const AActor* ViewTarget, FTransform const& PivotToWorld)
{
	FTransform BaseTransform = Super::ComputeCameraToWorld(ViewTarget, PivotToWorld);
	
	float TargetExtraLength = 0.f;
	if (ExtraArmLengthCurve)
	{
		TargetExtraLength = ExtraArmLengthCurve->GetFloatValue(AccTime);
	}
	
	FVector TowardsCharacter = (LastPivotToWorld.GetLocation() - BaseTransform.GetLocation()).GetSafeNormal();

	FVector NewLocation = BaseTransform.GetLocation() + (TowardsCharacter * TargetExtraLength);
	BaseTransform.SetLocation(NewLocation);
    
	return BaseTransform;
}
