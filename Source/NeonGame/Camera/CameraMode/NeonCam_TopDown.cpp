// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCam_TopDown.h"

#include "Camera/CameraManager/NeonPlayerCameraManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "Player/NeonPlayerController.h"

void UNeonCam_TopDown::RotationYawFollowController(bool Enable)
{
	bRotationYawFollowController = Enable;
}

void UNeonCam_TopDown::AddCameraArmLengthInput(float Value)
{
	TargetCameraArmLength += (Value * ArmChangeSpeed);
	TargetCameraArmLength = UKismetMathLibrary::Clamp(TargetCameraArmLength,MinArmLength,MaxArmLength);
}

void UNeonCam_TopDown::UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime, struct FTViewTarget& OutVT)
{
	Super::UpdateCamera(ViewTarget, CineCamComp, DeltaTime, OutVT);

	if (!ViewTarget)
	{
		return;
	}
	if (!IsValid(GetOwningNeonPC()))
	{
		return;
	}
	
	CurrentCameraArmLength = UKismetMathLibrary::FInterpTo_Constant(CurrentCameraArmLength,TargetCameraArmLength,DeltaTime,ArmLerpSpeed);
	
	FRotator ControllerRotation = GetOwningNeonPC()->GetControlRotation();
	FVector TargetLocation = ViewTarget->GetActorLocation();
	
	float PitchRadians = FMath::DegreesToRadians(PitchAngle);
	FVector CameraRelativeOffset = FVector(
		-CurrentCameraArmLength * FMath::Cos(PitchRadians),
		0.f,
		CurrentCameraArmLength * FMath::Sin(PitchRadians)
	);
	
	FVector NewCameraLocation = TargetLocation + CameraRelativeOffset;
	FRotator NewCameraRotation = UKismetMathLibrary::FindLookAtRotation(NewCameraLocation,TargetLocation);
	FVector CameraRigVector = NewCameraRotation.Vector();
	if (bRotationYawFollowController)
	{
		CameraRigVector = UKismetMathLibrary::GreaterGreater_VectorRotator(CameraRigVector, FRotator(0.f, ControllerRotation.Yaw, 0.f));
		LastControllerRotation = ControllerRotation;
	}
	else
	{
		CameraRigVector = UKismetMathLibrary::GreaterGreater_VectorRotator(CameraRigVector, FRotator(0.f, LastControllerRotation.Yaw, 0.f));
	}
	NewCameraLocation = TargetLocation + CameraRigVector * -CurrentCameraArmLength;
	NewCameraRotation = UKismetMathLibrary::FindLookAtRotation(NewCameraLocation,TargetLocation);
	
	GetOwningNeonPC()->SetControlRotation(NewCameraRotation);
	OutVT.POV.Location = NewCameraLocation;
	OutVT.POV.Rotation = NewCameraRotation;
	OutVT.POV.FOV = TopDownFOV;
}

void UNeonCam_TopDown::OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode)
{
	Super::OnBecomeActive(ViewTarget, PreviouslyActiveMode);
	if (IsValid(GetOwningNeonPC()))
	{
		LastControllerRotation = GetOwningNeonPC()->GetControlRotation();
	}
	CurrentCameraArmLength = ArmLength;
	TargetCameraArmLength = ArmLength;
	bRotationYawFollowController = false;
}
