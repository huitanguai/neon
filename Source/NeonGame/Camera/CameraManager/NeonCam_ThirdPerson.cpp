// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonCam_ThirdPerson.h"

#include "CineCameraComponent.h"
#include "Curves/CurveVector.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NeonPlayerCameraManager.h"
#include "TimerManager.h"
#include "Camera/CameraModifier.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Player/NeonPlayerController.h"
#include "Engine/Engine.h"

static int DrawCameraDebugInfo = 0;
FAutoConsoleVariableRef CVar_DrawCameraDebugInfo(
	TEXT("CitySample.DrawCameraDebugInfo"), DrawCameraDebugInfo, TEXT("True to draw camera debugging info."),
	ECVF_Cheat);

TAutoConsoleVariable<int32> CvarLockCamera(
	TEXT("NeonCamera.Lock"),
	0,
	TEXT("是否锁定摄像机 关:0 开:1"),
	ECVF_Default
);

UNeonCam_ThirdPerson::UNeonCam_ThirdPerson(): LastControlRotation(), RotationOffset(), CurrentDistance(0),
                                              bShouldPreventExtend(false),
                                              CurrentPitch(0),
                                              YawDelta(0), DynamicTargetOffset(),
                                              DynamicSocketOffset(),
                                              DynamicArmLength(0), CollisionOffset()
{
	SocketOffset.SetTranslation(FVector(-300.f, 0.f, 0.f));
	FOV = 75.f;

	PivotPitchLimits = FVector2D(-80.f, 80.f);
}

void UNeonCam_ThirdPerson::UpdateCameraModeData(const FNeonCameraData* InCameraData)
{
	float PrevDistance = CurrentDistance;
	Super::UpdateCameraModeData(InCameraData);

	if (InCameraData)
	{
		FOV = InCameraData->FOV;
		TargetOffset.SetLocation(InCameraData->TargetOffset);
		SocketOffset.SetLocation(InCameraData->SocketOffset);
		RotationOffset = InCameraData->RotationOffset;
		ArmLength = InCameraData->ArmLength;
		if (PrevDistance == 0.f)
		{
			CurrentDistance = ArmLength;
		}
		else
		{
			CurrentDistance = PrevDistance; // 保持之前的距离
		}
		PivotPitchLimits = InCameraData->PivotPitchLimits;
		ArmLengthPitchCurve = InCameraData->ArmLengthPitchCurve;
		ArmLengthYawCurve = InCameraData->ArmLengthYawCurve;
		SocketOffsetPitchCurve = InCameraData->SocketOffsetPitchCurve;
		SocketOffsetYawCurve = InCameraData->SocketOffsetYawCurve;
		TargetOffsetPitchCurve = InCameraData->TargetOffsetPitchCurve;
		TargetOffsetYawCurve = InCameraData->TargetOffsetYawCurve;
		CollisionOffset = InCameraData->CollisionOffset;
	}
}

FVector UNeonCam_ThirdPerson::GetFootWorldLocation()
{
	if (!Hero.IsValid())
	{
		return FVector::ZeroVector;
	}

	USkeletalMeshComponent* Mesh = Hero->GetMesh();
	if (!Mesh)
	{
		return FVector::ZeroVector;
	}

	const bool bMeshSimulatingPhysics = Mesh->IsSimulatingPhysics(FName(TEXT("pelvis")));
	const FName BoneToUse = bMeshSimulatingPhysics ? FName(TEXT("pelvis")) : RootBoneName;

	const FVector TargetWorldLocation = Mesh->GetSocketTransform(BoneToUse, RTS_World).GetLocation();

	const float DeltaSeconds = Hero->GetWorld() ? Hero->GetWorld()->GetDeltaSeconds() : 0.f;

	const float InterpSpeed = bMeshSimulatingPhysics ? RagdollInterpSpeed : NormalInterpSpeed;

	if (!bHasFootWorldLocation)
	{
		LastFootWorldLocation = TargetWorldLocation;
		bHasFootWorldLocation = true;
	}
	else
	{
		LastFootWorldLocation = FMath::VInterpTo(LastFootWorldLocation, TargetWorldLocation, DeltaSeconds, InterpSpeed);
	}
	return LastFootWorldLocation;
}

FTransform UNeonCam_ThirdPerson::GetViewTargetToWorld(const AActor* ViewTarget)
{
	if (GetWorld())
	{
		FTransform ViewTargetToWorld = ViewTarget->GetActorTransform();
		FVector TargetViewLocation = GetFootWorldLocation();

		if (CurrentViewLocation == FVector::ZeroVector)
		{
			CurrentViewLocation = TargetViewLocation;
		}

		CurrentViewLocation.Z = UKismetMathLibrary::FInterpTo(CurrentViewLocation.Z, TargetViewLocation.Z,
		                                                      GetWorld()->GetDeltaSeconds(), InterpSpeedZ);

		TargetViewLocation.Z = CurrentViewLocation.Z;
		ViewTargetToWorld.SetLocation(TargetViewLocation);
		return ViewTargetToWorld;
	}
	return FTransform::Identity;
}

FTransform UNeonCam_ThirdPerson::ComputeCameraToWorld(const AActor* ViewTarget, FTransform const& PivotToWorld)
{
	return GetCameraToPivot(ViewTarget) * PivotToWorld;
}

void UNeonCam_ThirdPerson::OnRemovedFromStack()
{
	Super::OnRemovedFromStack();
	CurrentViewLocation = FVector::ZeroVector;
	bHasPivotLagState = false;
}

FTransform UNeonCam_ThirdPerson::ComputePivotToWorld(const AActor* ViewTarget)
{
	const ANeonPlayerController* const PC = PlayerCamera ? Cast<ANeonPlayerController>(PlayerCamera->PCOwner) : nullptr;
	if (PC == nullptr)
	{
		return LastPivotToWorld;
	}

	FTransform ViewTargetToWorld = GetViewTargetToWorld(ViewTarget);
	FTransform PivotToWorld = GetPivotToViewTarget(ViewTarget) * ViewTargetToWorld;

	// use control rotation by default, this may get overridden below
	PivotToWorld.SetRotation(PlayerCamera->PCOwner->GetControlRotation().Quaternion());

	// Clamp final rotation values
	FRotator P2WRot = PivotToWorld.Rotator();
	PlayerCamera->LimitViewPitch(P2WRot, PivotPitchLimits.X, PivotPitchLimits.Y);

	P2WRot.Roll = 0.f;
	PivotToWorld.SetRotation(P2WRot.Quaternion());

	return PivotToWorld;
}


void UNeonCam_ThirdPerson::UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime,
                                        FTViewTarget& OutVT)
{
	Super::UpdateCamera(ViewTarget, CineCamComp, DeltaTime, OutVT);
	UWorld const* const World = ViewTarget ? ViewTarget->GetWorld() : nullptr;

	if (!IsValid(ViewTarget) || !PlayerCamera || !PlayerCamera->PCOwner || !World)
	{
		return;
	}

	const ANeonPlayerController* const PC = PlayerCamera
		                                        ? Cast<ANeonPlayerController>(PlayerCamera->PCOwner)
		                                        : nullptr;
	if (PC == nullptr)
	{
		return;
	}

	if (!Hero.IsValid())
	{
		Hero = Cast<ALyraCharacter>(ViewTarget);
	}

	if (!Hero.IsValid())
	{
		return;
	}

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if (CvarLockCamera.GetValueOnGameThread() > 0)
	{
		GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Red,
		                                 FString::Printf(TEXT("目前处于摄像机锁定模式，输入 NeonCamera.Lock 0 退出")));
		return;
	}
#endif

	CameraCollisionSettings = UNeonCameraSettings::Get()->CameraCollisionSettings;
	CameraGlobalSettings = UNeonCameraSettings::Get()->CameraGlobalSettings;
	CurrentPitch = FRotator::NormalizeAxis(PC->GetControlRotation().Pitch);

	float ActorYaw = ViewTarget->GetActorRotation().Yaw;
	float CameraYaw = PC->GetControlRotation().Yaw;
	YawDelta = FMath::FindDeltaAngleDegrees(CameraYaw, ActorYaw);

	FTransform PivotToWorld = ComputePivotToWorld(ViewTarget);
	
	ProcessPivotToWorld(PivotToWorld, DeltaTime);
	LastPivotToWorld = PivotToWorld;

	FTransform const CameraToWorld = ComputeCameraToWorld(ViewTarget, PivotToWorld);
	FVector const CameraGoalLoc = CameraToWorld.GetLocation();

	FRotator FinalCameraRot = CameraToWorld.Rotator();

	FinalCameraRot += RotationOffset;

	OutVT.POV.Location = CameraGoalLoc;
	OutVT.POV.Rotation = FinalCameraRot;
	OutVT.POV.FOV = ComputeFinalFOV(ViewTarget);
	OutVT.POV.AspectRatio = CameraGlobalSettings.AspectRatio;

	for (TObjectPtr<UCameraModifier> CameraModifier : Modifiers)
	{
		if (CameraModifier && !CameraModifier->IsDisabled())
		{
			if (CameraModifier->ModifyCamera(DeltaTime, OutVT.POV))
			{
				break;
			}
		}
	}

	FTransform ViewTargetToWorld = GetViewTargetToWorld(ViewTarget);

	FVector StartLocation = ViewTargetToWorld.GetLocation() + ViewTargetToWorld.TransformVector(DynamicTargetOffset);

	SphereCameraPenetration(ViewTarget, StartLocation, OutVT.POV.Location, DeltaTime, OutVT.POV.Location, OutVT.POV.Rotation);

	LastCameraToWorld = FTransform(OutVT.POV.Rotation, OutVT.POV.Location);
	LastControlRotation = PivotToWorld.GetRotation().Rotator();

	bSkipNextInterpolation = false;
}

void UNeonCam_ThirdPerson::OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode)
{
	Super::OnBecomeActive(ViewTarget, PreviouslyActiveMode);

	SkipNextInterpolation();
	LastCameraToWorld = PlayerCamera
		                    ? FTransform(PlayerCamera->GetCameraRotation(), PlayerCamera->GetCameraLocation())
		                    : FTransform::Identity;
	bHasFootWorldLocation = false;
	bHasPivotLagState = false;
	if (!Hero.IsValid())
	{
		Hero = Cast<ALyraCharacter>(ViewTarget);
	}
}

void UNeonCam_ThirdPerson::SkipNextInterpolation()
{
	Super::SkipNextInterpolation();
}

void UNeonCam_ThirdPerson::ProcessPivotToWorld(FTransform& InPivotToWorld, float DeltaTime)
{
	if (!bHasPivotLagState || bSkipNextInterpolation || DeltaTime <= UE_KINDA_SMALL_NUMBER)
	{
		PreviousPivotLagLocation = InPivotToWorld.GetLocation();
		PreviousPivotLagRotation = InPivotToWorld.Rotator();
		bHasPivotLagState = true;
		return;
	}

	FRotator DesiredRot = InPivotToWorld.Rotator();

	if (CameraGlobalSettings.bEnableCameraRotationLag)
	{
		const float MaxTimeStep = CameraGlobalSettings.CameraLagMaxTimeStep;
		if (CameraGlobalSettings.bUseCameraLagSubstepping && DeltaTime > MaxTimeStep && CameraGlobalSettings.CameraRotationLagSpeed > 0.f)
		{
			const FRotator ArmRotStep = (DesiredRot - PreviousPivotLagRotation).GetNormalized() * (1.f / DeltaTime);
			FRotator LerpTarget = PreviousPivotLagRotation;
			float RemainingTime = DeltaTime;
			while (RemainingTime > UE_KINDA_SMALL_NUMBER)
			{
				const float LerpAmount = FMath::Min(MaxTimeStep, RemainingTime);
				LerpTarget += ArmRotStep * LerpAmount;
				RemainingTime -= LerpAmount;

				DesiredRot = FRotator(FMath::QInterpTo(FQuat(PreviousPivotLagRotation), FQuat(LerpTarget), LerpAmount, CameraGlobalSettings.CameraRotationLagSpeed));
				PreviousPivotLagRotation = DesiredRot;
			}
		}
		else
		{
			DesiredRot = FRotator(FMath::QInterpTo(FQuat(PreviousPivotLagRotation), FQuat(DesiredRot), DeltaTime, CameraGlobalSettings.CameraRotationLagSpeed));
		}
	}

	PreviousPivotLagRotation = DesiredRot;

	const FVector ArmOrigin = InPivotToWorld.GetLocation();
	FVector DesiredLoc = ArmOrigin;
	bool bClampedDist = false;

	if (CameraGlobalSettings.bEnableCameraLag)
	{
		if (CameraGlobalSettings.CameraLagSpeed > 0.f)
		{
			const float MaxTimeStep = CameraGlobalSettings.CameraLagMaxTimeStep;
			if (CameraGlobalSettings.bUseCameraLagSubstepping && DeltaTime > MaxTimeStep && MaxTimeStep > UE_KINDA_SMALL_NUMBER)
			{
				const FVector ArmMovementStep = (DesiredLoc - PreviousPivotLagLocation) * (1.f / DeltaTime);
				FVector LerpTarget = PreviousPivotLagLocation;

				float RemainingTime = DeltaTime;
				while (RemainingTime > UE_KINDA_SMALL_NUMBER)
				{
					const float StepTime = FMath::Min(MaxTimeStep, RemainingTime);
					LerpTarget += ArmMovementStep * StepTime;
					RemainingTime -= StepTime;

					DesiredLoc = FMath::VInterpTo(PreviousPivotLagLocation, LerpTarget, StepTime, CameraGlobalSettings.CameraLagSpeed);
					PreviousPivotLagLocation = DesiredLoc;
				}
			}
			else
			{
				DesiredLoc = FMath::VInterpTo(PreviousPivotLagLocation, DesiredLoc, DeltaTime, CameraGlobalSettings.CameraLagSpeed);
			}
		}
		else
		{
			DesiredLoc = ArmOrigin;
		}

		if (CameraGlobalSettings.CameraLagMaxDistance > 0.f)
		{
			const FVector FromOrigin = DesiredLoc - ArmOrigin;
			if (FromOrigin.SizeSquared() > FMath::Square(CameraGlobalSettings.CameraLagMaxDistance))
			{
				DesiredLoc = ArmOrigin + FromOrigin.GetClampedToMaxSize(CameraGlobalSettings.CameraLagMaxDistance);
				bClampedDist = true;
			}
		}
	}

	PreviousPivotLagLocation = DesiredLoc;

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (CameraGlobalSettings.bDrawDebugLagMarkers)
	{
		if (UWorld* World = GetWorld())
		{
			DrawDebugSphere(World, ArmOrigin, 5.f, 8, FColor::Green);
			DrawDebugSphere(World, DesiredLoc, 5.f, 8, FColor::Yellow);

			const FVector ToOrigin = ArmOrigin - DesiredLoc;
			DrawDebugDirectionalArrow(World, DesiredLoc, DesiredLoc + ToOrigin * 0.5f, 7.5f, bClampedDist ? FColor::Red : FColor::Green);
			DrawDebugDirectionalArrow(World, DesiredLoc + ToOrigin * 0.5f, ArmOrigin, 7.5f, bClampedDist ? FColor::Red : FColor::Green);
		}
	}
#endif

	InPivotToWorld.SetLocation(DesiredLoc);
	InPivotToWorld.SetRotation(DesiredRot.Quaternion());
}

FString UNeonCam_ThirdPerson::DisplayDebug()
{
	FString Result;
	FString InstanceName = GetNameSafe(this);
	Result += FString::Printf(TEXT("Camera Mode: %s\n"), *InstanceName);
	Result += FString::Printf(TEXT("    CurrentPitch: %.2f\n"), CurrentPitch);
	Result += FString::Printf(TEXT("    YawDelta: %.2f\n"), YawDelta);
	Result += FString::Printf(TEXT("    DynamicArmLength: %.2f\n"), DynamicArmLength);
	Result += FString::Printf(TEXT("    SocketOffset: %s\n"), *DynamicSocketOffset.ToString());
	Result += FString::Printf(TEXT("    TargetOffset: %s\n"), *DynamicTargetOffset.ToString());
	return Result;
}

void UNeonCam_ThirdPerson::BeginDestroy()
{
	Modifiers.Empty();
	Super::BeginDestroy();
}

void UNeonCam_ThirdPerson::OnCreated()
{
	Super::OnCreated();
	for (TSubclassOf<UCameraModifier> ModifierClass : ModifierClasses)
	{
		if (ModifierClass)
		{
			if (UCameraModifier* NewModifier = NewObject<UCameraModifier>(this, ModifierClass))
			{
				Modifiers.Add(NewModifier);
				NewModifier->AddedToCamera(PlayerCamera);
			}
		}
	}
}

void UNeonCam_ThirdPerson::CameraShakeNotify(FTimerHandle& TimerHandle, ECameraEffectType EffectType, UCurveBase* Curve,
                                             float TimeStamp)
{
	if (!Curve || EffectType == ECameraEffectType::ECET_None) return;

	UWorld* World = GetWorld();
	if (!World) return;

	TWeakObjectPtr<UNeonCam_ThirdPerson> WeakThis(this);

	float LocalTime = TimeStamp;

	if (UCurveFloat* CurveFloat = Cast<UCurveFloat>(Curve))
	{
		World->GetTimerManager().SetTimer(
			TimerHandle,
			FTimerDelegate::CreateLambda([WeakThis, CurveFloat, EffectType, LocalTime]() mutable
			{
				if (!WeakThis.IsValid()) return;
				UWorld* W = WeakThis->GetWorld();
				if (!W) return;

				LocalTime += W->GetDeltaSeconds();

				const float Value = CurveFloat->GetFloatValue(LocalTime);
				switch (EffectType)
				{
				case ECameraEffectType::ECET_FOV: WeakThis->FOV = Value;
					break;
				case ECameraEffectType::ECET_ArmLength: WeakThis->ArmLength = Value;
					break;
				default: break;
				}
			}),
			World->GetDeltaSeconds(),
			true
		);
	}
	else if (UCurveVector* CurveVector = Cast<UCurveVector>(Curve))
	{
		World->GetTimerManager().SetTimer(
			TimerHandle,
			FTimerDelegate::CreateLambda([WeakThis, CurveVector, EffectType, LocalTime]() mutable
			{
				if (!WeakThis.IsValid()) return;
				UWorld* W = WeakThis->GetWorld();
				if (!W) return;

				LocalTime += W->GetDeltaSeconds();

				const FVector Value = CurveVector->GetVectorValue(LocalTime);
				switch (EffectType)
				{
				case ECameraEffectType::ECET_SocketOffset: WeakThis->SocketOffset.SetLocation(Value);
					break;
				case ECameraEffectType::ECET_TargetOffset: WeakThis->TargetOffset.SetLocation(Value);
					break;
				case ECameraEffectType::ECET_RotationOffset: WeakThis->RotationOffset = FRotator::MakeFromEuler(Value);
					break;
				default: break;
				}
			}),
			World->GetDeltaSeconds(),
			true
		);
	}
}

FTransform UNeonCam_ThirdPerson::GetBaseCameraToPivot(const AActor* ViewTarget)
{
	FTransform BaseCamToPivot = SocketOffset;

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

FTransform UNeonCam_ThirdPerson::GetCameraToPivot(const AActor* ViewTarget)
{
	FTransform CamToPivot = GetBaseCameraToPivot(ViewTarget);
	DynamicSocketOffset = CamToPivot.GetLocation();
	DynamicArmLength = ArmLength;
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

void UNeonCam_ThirdPerson::SphereCameraPenetration(const AActor* ViewTarget,
                                                   const FVector& StartLoc,
                                                   const FVector& IdealLoc,
                                                   float DeltaTime,
                                                   FVector& OutCameraLoc, FRotator& CameraRotation)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		OutCameraLoc = IdealLoc;
		return;
	}

	const float SphereRadius = CameraCollisionSettings.SphereRadius;
	const float InterpInSpeed = ArmLengthInterpInSpeed;
	const float InterpOutSpeed = ArmLengthInterpOutSpeed;

	const bool bDrawDebugSpheres = CameraCollisionSettings.bDrawDebugSpheres;

	FVector Direction = IdealLoc - StartLoc;
	float DistanceToIdeal = Direction.Size();

	if (DistanceToIdeal < KINDA_SMALL_NUMBER)
	{
		OutCameraLoc = IdealLoc;
		return;
	}

	Direction.Normalize();

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CameraPenetration), false, ViewTarget);
	QueryParams.bTraceComplex = false;
	QueryParams.bReturnFaceIndex = false;
	FCollisionShape Sphere = FCollisionShape::MakeSphere(SphereRadius);

	TArray<float> GroupMinDistances;
	GroupMinDistances.Init(MAX_FLT, CameraCollisionSettings.OffsetGroups.Num() + 1);

	FVector QuantizedStart = StartLoc;
	FVector QuantizedEnd = QuantizedStart + Direction * DistanceToIdeal;

	FHitResult Hit;
	bool bBlocked = World->SweepSingleByChannel(Hit, QuantizedStart, QuantizedEnd,
	                                            FQuat::Identity, ECC_Camera, Sphere, QueryParams);

	if (bBlocked)
	{
		float HitDist = FVector::Distance(Hit.Location, QuantizedStart);
		GroupMinDistances[0] = HitDist + SphereRadius * 0.5f;

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		if (bDrawDebugSpheres)
		{
			DrawDebugSphere(World, Hit.Location, SphereRadius, 12,
			                FColor::Yellow, false, -1.0f, 0, 1.0f);
			DrawDebugSphere(World, QuantizedEnd, SphereRadius, 12,
			                FColor::Green, false, -1.0f, 0, 1.0f);
		}
#endif
	}
	else if (bDrawDebugSpheres)
	{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
		DrawDebugSphere(World, QuantizedEnd, SphereRadius, 12,
		                FColor::Green, false, -1.0f, 0, 1.0f);
#endif
	}

	FVector BaseRight = CameraRotation.RotateVector(FVector::RightVector);
	FVector BaseUp = CameraRotation.RotateVector(FVector::UpVector);

	for (int32 GroupIndex = 0; GroupIndex < CameraCollisionSettings.OffsetGroups.Num(); GroupIndex++)
	{
		const FCameraCollisionOffsetGroup& Group = CameraCollisionSettings.OffsetGroups[GroupIndex];
		const float AngleInRadians = FMath::DegreesToRadians(Group.AngleOffset);
		const float Offset = FMath::Sin(AngleInRadians) * DistanceToIdeal;

		TArray<FVector> OffsetStarts;
		OffsetStarts.Add(StartLoc + BaseRight * Offset);
		OffsetStarts.Add(StartLoc - BaseRight * Offset);
		OffsetStarts.Add(StartLoc + BaseUp * Offset);
		OffsetStarts.Add(StartLoc - BaseUp * Offset);

		for (const FVector& OffsetStart : OffsetStarts)
		{
			FVector OffsetQuantizedStart = OffsetStart;
			FVector OffsetQuantizedEnd = OffsetQuantizedStart + Direction * DistanceToIdeal;

			FHitResult OffsetHit;
			FVector OffsetDirection = OffsetQuantizedEnd - QuantizedStart;
			OffsetDirection.Normalize();
			OffsetQuantizedEnd = QuantizedStart + OffsetDirection * DistanceToIdeal;
			bool bOffsetBlocked = World->SweepSingleByChannel(OffsetHit, QuantizedStart, OffsetQuantizedEnd,
			                                                  FQuat::Identity, ECC_Camera, Sphere, QueryParams);

			if (bOffsetBlocked)
			{
				float HitDist = FVector::Distance(OffsetHit.Location, QuantizedStart);
				float AdjustedDist = HitDist + SphereRadius * 0.5f;
				GroupMinDistances[GroupIndex + 1] = FMath::Min(GroupMinDistances[GroupIndex + 1], AdjustedDist);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
				if (bDrawDebugSpheres)
				{
					DrawDebugSphere(World, OffsetHit.Location, SphereRadius, 12,
					                FColor::Yellow, false, -1.0f, 0, 1.0f);
					DrawDebugSphere(World, OffsetQuantizedEnd, SphereRadius, 12,
					                FColor::Green, false, -1.0f, 0, 1.0f);

					DrawDebugLine(World, QuantizedStart, OffsetHit.Location,
					              FColor::Red, false, -1.0f, 0, 1.0f);
				}
#endif
			}
			else
			{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
				if (bDrawDebugSpheres)
				{
					DrawDebugSphere(World, OffsetQuantizedEnd, SphereRadius, 12,
					                FColor::Green, false, -1.0f, 0, 1.0f);

					DrawDebugLine(World, QuantizedStart, OffsetQuantizedEnd,
					              FColor::Green, false, -1.0f, 0, 1.0f);
				}
#endif
			}
		}
	}


	float TargetDistance = DistanceToIdeal;
	float MinTargetDistance = DistanceToIdeal;

	for (int32 i = 0; i < GroupMinDistances.Num(); i++)
	{
		if (GroupMinDistances[i] < MAX_FLT)
		{
			if (i == 0)
			{
				TargetDistance = GroupMinDistances[0];
			}
			else
			{
				float DistanceReduction = DistanceToIdeal - GroupMinDistances[i];
				DistanceReduction *= CameraCollisionSettings.OffsetGroups[i - 1].Weight;
				TargetDistance = DistanceToIdeal - DistanceReduction;
			}

			MinTargetDistance = FMath::Min(MinTargetDistance, TargetDistance);
		}
	}

	TargetDistance = FMath::Min(MinTargetDistance, DistanceToIdeal);

	if (TargetDistance > CurrentDistance)
	{
		CurrentDistance = UKismetMathLibrary::FInterpTo(CurrentDistance, TargetDistance, DeltaTime, InterpOutSpeed);
	}
	else
	{
		CurrentDistance = UKismetMathLibrary::FInterpTo(CurrentDistance, TargetDistance, DeltaTime, InterpInSpeed);
		if (CurrentDistance > GroupMinDistances[0] && bBlocked)
		{
			CurrentDistance = GroupMinDistances[0];
		}
	}

	OutCameraLoc = StartLoc + Direction * CurrentDistance;

	const float DistanceRatio = DistanceToIdeal > KINDA_SMALL_NUMBER ? (CurrentDistance / DistanceToIdeal) : 1.f;

	float OffsetWeight = FMath::Clamp(1.f - DistanceRatio, 0.f, 1.f);

	if (OffsetWeight > KINDA_SMALL_NUMBER && CollisionOffset.SizeSquared() > 0.f)
	{
		FVector WeightedOffset = CameraRotation.RotateVector(CollisionOffset) * OffsetWeight;
		OutCameraLoc += WeightedOffset;
	}
}

FTransform UNeonCam_ThirdPerson::GetPivotToViewTarget(const AActor* ViewTarget)
{
	FTransform PivotToTarget = TargetOffset;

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
