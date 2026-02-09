// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCam_Skill_Nuke.h"

#include "Kismet/KismetMathLibrary.h"

void UNeonCam_Skill_Nuke::SetChargeProgress(float Progress)
{
	ChargeProgress = Progress;
}

FTransform UNeonCam_Skill_Nuke::GetPivotToViewTarget(const AActor* ViewTarget)
{
	FTransform PivotToTarget = TargetOffset;
	FTransform BaseTransform = PivotToTarget;

	FTransform CompleteTargetOffset = ChargeCompleteConfig.TargetOffset;
	float Alpha = ChargeProgress;
	PivotToTarget = UKismetMathLibrary::TLerp(BaseTransform, CompleteTargetOffset, Alpha);


	if (TargetOffsetPitchCurve)
	{
		FVector PitchOffset = TargetOffsetPitchCurve->GetVectorValue(CurrentPitch);
		FVector CurrentLocation = PivotToTarget.GetLocation();
		PivotToTarget.SetLocation(CurrentLocation + PitchOffset);
	}
	if (TargetOffsetYawCurve)
	{
		FVector YawOffset = TargetOffsetYawCurve->GetVectorValue(YawDelta);
		FVector CurrentLocation = PivotToTarget.GetLocation();
		PivotToTarget.SetLocation(CurrentLocation + YawOffset);
	}
	DynamicTargetOffset = PivotToTarget.GetLocation();
	return PivotToTarget;
}

FTransform UNeonCam_Skill_Nuke::GetCameraToPivot(const AActor* ViewTarget)
{
	FTransform CamToPivot = GetBaseCameraToPivot(ViewTarget);
	DynamicSocketOffset = CamToPivot.GetLocation();
	DynamicArmLength = ArmLength;


	float Alpha = ChargeProgress;
	DynamicArmLength = UKismetMathLibrary::Lerp(ArmLength, ChargeCompleteConfig.ArmLength, Alpha);

	if (ArmLengthPitchCurve)
	{
		float PitchDelta = ArmLengthPitchCurve->GetFloatValue(CurrentPitch);
		DynamicArmLength += PitchDelta;
	}
	if (ArmLengthYawCurve)
	{
		float YawValue = ArmLengthYawCurve->GetFloatValue(YawDelta);
		DynamicArmLength += YawValue;
	}
	CamToPivot.SetTranslation(
		CamToPivot.GetLocation() - FVector(DynamicArmLength, 0.f, 0.f));
	return CamToPivot;
}

float UNeonCam_Skill_Nuke::ComputeFinalFOV(const AActor* ViewTarget) const
{
	float TargetFOV = FOV;

	float Alpha = ChargeProgress;
	TargetFOV = UKismetMathLibrary::Lerp(FOV, ChargeCompleteConfig.FOV, Alpha);

	return TargetFOV;
}

FTransform UNeonCam_Skill_Nuke::GetBaseCameraToPivot(const AActor* ViewTarget)
{
	FTransform BaseCamToPivot = SocketOffset;

	FTransform CompleteSocketOffset = ChargeCompleteConfig.SocketOffset;
	float Alpha = ChargeProgress;
	BaseCamToPivot = UKismetMathLibrary::TLerp(BaseCamToPivot, CompleteSocketOffset, Alpha);

	if (SocketOffsetPitchCurve)
	{
		FVector PitchOffset = SocketOffsetPitchCurve->GetVectorValue(CurrentPitch);
		FVector CurrentLocation = BaseCamToPivot.GetLocation();
		BaseCamToPivot.SetLocation(CurrentLocation + PitchOffset);
	}

	if (SocketOffsetYawCurve)
	{
		FVector YawOffset = SocketOffsetYawCurve->GetVectorValue(YawDelta);
		FVector CurrentLocation = BaseCamToPivot.GetLocation();
		BaseCamToPivot.SetLocation(CurrentLocation + YawOffset);
	}
	return BaseCamToPivot;
}
