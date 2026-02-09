// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCam_Jump.h"

void UNeonCam_Jump::ProcessPivotToWorld(FTransform& InPivotToWorld, float DeltaTime)
{
	FVector TargetLocation = InPivotToWorld.GetLocation();
	if (CurrentLocation == FVector::ZeroVector)
	{
		CurrentLocation = TargetLocation;
	}
	float ZDiff = TargetLocation.Z - CurrentLocation.Z;

	FVector NewLocation = CurrentLocation;
	NewLocation.X = TargetLocation.X;
	NewLocation.Y = TargetLocation.Y;

	if (FMath::Abs(ZDiff) > MaxLagDistance)
	{
		float Sign = (ZDiff > 0) ? 1.0f : -1.0f;
		NewLocation.Z = TargetLocation.Z - (Sign * MaxLagDistance);
	}
	else
	{
		NewLocation.Z = FMath::FInterpTo(CurrentLocation.Z, TargetLocation.Z, DeltaTime, InterpSpeed);
	}

	CurrentLocation = NewLocation;

	InPivotToWorld.SetLocation(CurrentLocation);
}

void UNeonCam_Jump::OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode)
{
	Super::OnBecomeActive(ViewTarget, PreviouslyActiveMode);
	CurrentLocation = FVector::ZeroVector;
}
