// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonPlayerCameraManager.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CineCameraComponent.h"
#include "Character/CharacterComponent/Camera/NeonCameraData.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/PostProcessUtils.h"
#include "GameFramework/Character.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicsEngine/PhysicsSettings.h"
#include "Player/NeonPlayerController.h"
#include "Tools/NeonLogSetting.h"

#if WITH_EDITOR
#include "InputTrace.h"
#endif

#if WITH_EDITORONLY_DATA
#include "DrawDebugHelpers.h"
#endif

#if WITH_EDITORONLY_DATA
#include "Engine/StaticMesh.h"
#endif

#if WITH_EDITORONLY_DATA
#include "UObject/ConstructorHelpers.h"
#endif

ANeonPlayerCameraManager::ANeonPlayerCameraManager(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	DefaultMinPitchLimit = ViewPitchMin;
	DefaultMaxPitchLimit = ViewPitchMax;

#if WITH_EDITORONLY_DATA
	EditorCameraMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EditorCameraMesh"));
	EditorCameraMeshComponent->SetupAttachment(GetTransformComponent());
	EditorCameraMeshComponent->SetRelativeTransform(FTransform::Identity);
	EditorCameraMeshComponent->SetUsingAbsoluteLocation(true);
	EditorCameraMeshComponent->SetUsingAbsoluteRotation(true);
	EditorCameraMeshComponent->SetMobility(EComponentMobility::Movable);
	EditorCameraMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EditorCameraMeshComponent->SetCanEverAffectNavigation(false);
	EditorCameraMeshComponent->CastShadow = false;

	FString PathName(TEXT("/Engine/EditorMeshes/MatineeCam_SM"));
	if (UStaticMesh* EditorCameraMesh = ConstructorHelpersInternal::FindOrLoadObject<UStaticMesh>(PathName, LOAD_None))
	{
		EditorCameraMeshComponent->SetStaticMesh(EditorCameraMesh);
	}

#endif
}

/** for displayDebug only */
static FString BlendVolumeDebugModeName;
static float BlendVolumeDebugBlendWeight;

void ANeonPlayerCameraManager::DisplayDebug(class UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL,
                                            float& YPos)
{
	FDisplayDebugManager& DisplayDebugManager = Canvas->DisplayDebugManager;
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Frame: %llu"), GFrameCounter));
	DisplayDebugManager.DrawString(TEXT("Camera Stack"));

	if (ACameraActor* const CamActor = Cast<ACameraActor>(GetViewTarget()))
	{
		const FString DisplayStr = FString::Printf(TEXT("  Viewing through CameraActor %s"), *GetNameSafe(CamActor));
		DisplayDebugManager.DrawString(DisplayStr);
	}
	else
	{
		for (int32 CamModeIndex = 0; CamModeIndex < CameraBlendStack.Num(); CamModeIndex++)
		{
			FActiveNeonCamera& StackEntry = CameraBlendStack[CamModeIndex];
			DisplayDebugManager.DrawString(StackEntry.Camera->DisplayDebug());
			if ((CamModeIndex == 0) && (BlendVolumeDebugBlendWeight > 0.f))
			{
				const FString DisplayStr1 = FString::Printf(
					TEXT("  [%d] BLEND VOLUME : %f"), CamModeIndex, StackEntry.TransitionAlpha);
				const FString DisplayStr2 = FString::Printf(
					TEXT("      %s (base) : %f"), *GetNameSafe(StackEntry.Camera), 1.f - BlendVolumeDebugBlendWeight);
				const FString DisplayStr3 = FString::Printf(
					TEXT("      %s (override) : %f"), *BlendVolumeDebugModeName, BlendVolumeDebugBlendWeight);
				DisplayDebugManager.DrawString(DisplayStr1);
				DisplayDebugManager.DrawString(DisplayStr2);
				DisplayDebugManager.DrawString(DisplayStr3);
			}
			else
			{
				const FString DisplayStr1 = FString::Printf(
					TEXT("  [%d] %s : Alpha=%f\n      BlendWeight=%f"),
					CamModeIndex,
					*GetNameSafe(StackEntry.Camera),
					StackEntry.TransitionAlpha,
					StackEntry.BlendWeight
				);
				DisplayDebugManager.DrawString(DisplayStr1);

				if (!StackEntry.Camera->BlockingActors.IsEmpty())
				{
					FString DisplayStr2 = FString::Printf((TEXT("      Blocked by:")));

					AActor* Actor = StackEntry.Camera->BlockingActors[0];
					DisplayStr2.Append(FString::Printf(TEXT(" %s"), *GetNameSafe(Actor)));

					for (int32 ActorIndex = 1; ActorIndex < StackEntry.Camera->BlockingActors.Num(); ++ActorIndex)
					{
						Actor = StackEntry.Camera->BlockingActors[ActorIndex];
						DisplayStr2.Append(FString::Printf(TEXT(", %s"), *GetNameSafe(Actor)));
					}

					DisplayDebugManager.DrawString(DisplayStr2);
				}
			}
		}
	}

	{
		AActor* TargetActor = GetViewTarget();
		if (Cast<ACameraActor>(TargetActor))
		{
			TargetActor = PCOwner ? PCOwner->GetPawn() : nullptr;
		}

		const FVector CameraLocation = GetCameraLocation();
		const FVector TargetLocation = TargetActor ? TargetActor->GetActorLocation() : FVector::ZeroVector;

		const UWorld* World = GetWorld();
		const double WorldTimeSec = World ? World->GetTimeSeconds() : 0.0;

		if (!bHasPrevDisplayDebugSample || !PrevDisplayDebugTargetActor.IsValid() || PrevDisplayDebugTargetActor.Get() != TargetActor || WorldTimeSec <= PrevDisplayDebugWorldTimeSec)
		{
			bHasPrevDisplayDebugSample = true;
			PrevDisplayDebugWorldTimeSec = WorldTimeSec;
			PrevDisplayDebugCameraLocation = CameraLocation;
			PrevDisplayDebugTargetLocation = TargetLocation;
			PrevDisplayDebugTargetActor = TargetActor;
			DisplayDebugFrameDeltaCount = 0;
		}
		else
		{
			const double Dt = WorldTimeSec - PrevDisplayDebugWorldTimeSec;

			const FVector CameraDelta = CameraLocation - PrevDisplayDebugCameraLocation;
			const FVector TargetDelta = TargetLocation - PrevDisplayDebugTargetLocation;

			const float CameraDist = CameraDelta.Size();
			const float TargetDist = TargetDelta.Size();

			const float CameraSpeed = (Dt > 0.0) ? (CameraDist / static_cast<float>(Dt)) : 0.f;
			const float TargetSpeed = (Dt > 0.0) ? (TargetDist / static_cast<float>(Dt)) : 0.f;

			FDisplayDebugFrameDelta NewSample;
			NewSample.FrameCounter = GFrameCounter;
			NewSample.DtSeconds = static_cast<float>(Dt);
			NewSample.CameraDelta = CameraDelta;
			NewSample.CameraDistanceCm = CameraDist;
			NewSample.CameraSpeedCmPerSec = CameraSpeed;
			NewSample.TargetDelta = TargetDelta;
			NewSample.TargetDistanceCm = TargetDist;
			NewSample.TargetSpeedCmPerSec = TargetSpeed;

			for (int32 i = 2; i >= 1; --i)
			{
				DisplayDebugFrameDeltas[i] = DisplayDebugFrameDeltas[i - 1];
			}
			DisplayDebugFrameDeltas[0] = NewSample;
			DisplayDebugFrameDeltaCount = FMath::Min(DisplayDebugFrameDeltaCount + 1, 3);

			DisplayDebugManager.DrawString(FString::Printf(TEXT("Frame Delta (Target=%s)"), *GetNameSafe(TargetActor)));
			for (int32 Age = DisplayDebugFrameDeltaCount - 1; Age >= 0; --Age)
			{
				const FDisplayDebugFrameDelta& S = DisplayDebugFrameDeltas[Age];
				const TCHAR* Label = (Age == 2) ? TEXT("Prev2") : (Age == 1) ? TEXT("Prev1") : TEXT("Curr");

				DisplayDebugManager.DrawString(FString::Printf(TEXT("  %s Frame=%llu dt=%.3f"), Label, S.FrameCounter, S.DtSeconds));
				DisplayDebugManager.DrawString(
					FString::Printf(TEXT("    Camera d=(%.2f, %.2f, %.2f) |%.2f|  v=%.2f cm/s"), S.CameraDelta.X, S.CameraDelta.Y, S.CameraDelta.Z, S.CameraDistanceCm, S.CameraSpeedCmPerSec));
				DisplayDebugManager.DrawString(
					FString::Printf(TEXT("    Target d=(%.2f, %.2f, %.2f) |%.2f|  v=%.2f cm/s"), S.TargetDelta.X, S.TargetDelta.Y, S.TargetDelta.Z, S.TargetDistanceCm, S.TargetSpeedCmPerSec));
			}

			PrevDisplayDebugWorldTimeSec = WorldTimeSec;
			PrevDisplayDebugCameraLocation = CameraLocation;
			PrevDisplayDebugTargetLocation = TargetLocation;
			PrevDisplayDebugTargetActor = TargetActor;
		}
	}

	Super::DisplayDebug(Canvas, DebugDisplay, YL, YPos);
}

void ANeonPlayerCameraManager::UpdateCameraModeDataForClass(const TSubclassOf<UNeonCameraMode>& CameraModeClass,
                                                            AActor* InViewTarget, const FNeonCameraData* InCameraData)
{
	int32 InstanceIndex = FindOrCreateCameraModeInstance(CameraModeClass, InViewTarget);
	if (CameraModeInstances.IsValidIndex(InstanceIndex))
	{
		if (CameraModeInstances[InstanceIndex].CameraMode)
		{
			CameraModeInstances[InstanceIndex].CameraMode->UpdateCameraModeData(InCameraData);
		}
	}
}

void ANeonPlayerCameraManager::UpdateCameraInStack(int32 StackIdx, float DeltaTime, FTViewTarget& OutVT)
{
	if (CameraBlendStack.IsValidIndex(StackIdx))
	{
		FActiveNeonCamera& CamEntry = CameraBlendStack[StackIdx];

		// if this is an outgoing camera who wants to lock outgoing, just
		// return the last POV and be done
		if ((StackIdx >= 1) && CamEntry.bLockOutgoingPOV)
		{
			OutVT.POV = CamEntry.LastPOV;
			return;
		}
		else
		{
			const int32 InstanceIdx = CamEntry.InstanceIndex;
			if (CameraModeInstances.IsValidIndex(InstanceIdx))
			{
				FNeonCameraModeInstance& ModeInstance = CameraModeInstances[InstanceIdx];
				ModeInstance.UpdateCamera(DeltaTime, OutVT);
			}

			CamEntry.LastPOV = OutVT.POV;
		}
	}
}

ANeonPlayerController* ANeonPlayerCameraManager::GetOwningNeonPC() const
{
	return Cast<ANeonPlayerController>(PCOwner);
}

void ANeonPlayerCameraManager::UpdateViewTarget(struct FTViewTarget& OutVT, float DeltaTime)
{
	if (OutVT.Target == nullptr)
	{
		return;
	}

	{
		const UNeonCameraSettings* Settings = UNeonCameraSettings::Get();
		const USceneComponent* const TargetRoot = OutVT.Target->GetRootComponent();
		if (Settings && Settings->CameraGlobalSettings.bClampToMaxPhysicsDeltaTime && TargetRoot && TargetRoot->IsSimulatingPhysics())
		{
			DeltaTime = FMath::Min(DeltaTime, UPhysicsSettings::Get()->MaxPhysicsDeltaTime);
		}
	}

	const FMinimalViewInfo OriginalPOV = OutVT.POV;

	if (ACameraActor* const CamActor = Cast<ACameraActor>(OutVT.Target))
	{
		CamActor->GetCameraComponent()->GetCameraView(DeltaTime, OutVT.POV);
	}
	else
	{
		InitializeViewInfo(OutVT, OriginalPOV);
		UpdateCameraMode(DeltaTime, OutVT);
		UpdateCameraBlendStack(DeltaTime, OutVT);
		BlendCameraView(DeltaTime, OutVT);
		TransitionGoalPOV = OutVT.POV;
	}

	if (bShouldApplyCameraModifiers)
	{
		ApplyCameraModifiers(DeltaTime, OutVT.POV);
	}

#if WITH_EDITORONLY_DATA
	{
		const UNeonCameraSettings* Settings = UNeonCameraSettings::Get();

		LastPlayerCameraPOV = OutVT.POV;

		if (Settings->bEnableObserverCamera && OutVT.Target)
		{
			const ANeonPlayerController* NeonPC = Cast<ANeonPlayerController>(PCOwner);

			const FVector Anchor = OutVT.Target->GetActorLocation();
			const FVector BaseOffsetLocal = Settings->ObserverTargetOffset;

			if (bObserverCameraNeedsInit)
			{
				ObserverAnchorRotation = OutVT.Target->GetActorRotation();
				ObserverYawDeg = 0.f;
				ObserverPitchDeg = 0.f;

				const float BaseDistance = BaseOffsetLocal.Size();
				ObserverDistanceCm = FMath::Clamp((BaseDistance > KINDA_SMALL_NUMBER) ? BaseDistance : 300.f, Settings->ObserverMinDistanceCm, Settings->ObserverMaxDistanceCm);

				bObserverCameraNeedsInit = false;
			}

			const bool bYawLeft = NeonPC && NeonPC->IsInputKeyDown(EKeys::NumPadFour);
			const bool bYawRight = NeonPC && NeonPC->IsInputKeyDown(EKeys::NumPadSix);
			const bool bPitchUp = NeonPC && NeonPC->IsInputKeyDown(EKeys::NumPadEight);
			const bool bPitchDown = NeonPC && NeonPC->IsInputKeyDown(EKeys::NumPadTwo);
			const bool bZoomIn = NeonPC && NeonPC->IsInputKeyDown(EKeys::NumPadSeven);
			const bool bZoomOut = NeonPC && NeonPC->IsInputKeyDown(EKeys::NumPadNine);

			const float YawDir = (bYawRight ? 1.f : 0.f) + (bYawLeft ? -1.f : 0.f);
			const float PitchDir = (bPitchUp ? 1.f : 0.f) + (bPitchDown ? -1.f : 0.f);
			const float ZoomDir = (bZoomOut ? 1.f : 0.f) + (bZoomIn ? -1.f : 0.f);

			ObserverYawDeg = FMath::UnwindDegrees(ObserverYawDeg + YawDir * Settings->ObserverYawSpeedDegPerSec * DeltaTime);
			ObserverPitchDeg = ObserverPitchDeg + PitchDir * Settings->ObserverPitchSpeedDegPerSec * DeltaTime;
			ObserverDistanceCm = FMath::Clamp(ObserverDistanceCm + ZoomDir * Settings->ObserverZoomSpeedCmPerSec * DeltaTime, Settings->ObserverMinDistanceCm, Settings->ObserverMaxDistanceCm);

			const FQuat DeltaQuat(FRotator(ObserverPitchDeg, ObserverYawDeg, 0.f));
			const FVector RotatedBaseLocal = DeltaQuat.RotateVector(BaseOffsetLocal);
			FVector LocalDirection = RotatedBaseLocal.GetSafeNormal();
			if (LocalDirection.IsNearlyZero())
			{
				LocalDirection = FVector(-1.f, 0.f, 0.f);
			}

			const FVector FinalOffsetLocal = LocalDirection * ObserverDistanceCm;
			const FVector FinalOffsetWorld = ObserverAnchorRotation.RotateVector(FinalOffsetLocal);

			const FVector CameraLocation = Anchor + FinalOffsetWorld;
			const FRotator CameraRotation = (Anchor - CameraLocation).Rotation();

			FMinimalViewInfo ObserverPOV = OutVT.POV;
			ObserverPOV.Location = CameraLocation;
			ObserverPOV.Rotation = CameraRotation;
			ObserverPOV.FOV = Settings->ObserverFOV;

			if (!Settings->bObserverUsePlayerPostProcess)
			{
				ObserverPOV.PostProcessSettings = FPostProcessSettings();
				ObserverPOV.PostProcessBlendWeight = 0.f;
			}

			OutVT.POV = ObserverPOV;
		}

		if (ACharacter* Character = Cast<ACharacter>(OutVT.Target))
		{
			TRACE_CAMERA(Character, LastPlayerCameraPOV);
		}
		
		if (Settings && OutVT.Target)
		{
			if (UWorld* World = GetWorld())
			{
				const FCameraEditorDebugDrawSettings& DebugDrawSettings = Settings->EditorDebugDrawSettings;
				const float LifeTime = DebugDrawSettings.DebugDrawDurationSeconds;

				if (LifeTime > 0.f)
				{
					const int32 CameraEveryNFrames = DebugDrawSettings.CameraDrawEveryNFrames;
					const int32 CharacterEveryNFrames = DebugDrawSettings.CharacterDrawEveryNFrames;

					const bool bDrawCameraThisFrame = (CameraEveryNFrames <= 1) || ((static_cast<uint64>(CameraEveryNFrames) > 0) && ((GFrameCounter % static_cast<uint64>(CameraEveryNFrames)) == 0));
					const bool bDrawCharacterThisFrame = (CharacterEveryNFrames <= 1) || ((static_cast<uint64>(CharacterEveryNFrames) > 0) && ((GFrameCounter % static_cast<uint64>(
						CharacterEveryNFrames)) == 0));

					if (DebugDrawSettings.bDrawCameraTrajectory)
					{
						if (bDrawCameraThisFrame)
						{
							const FVector CameraLocation = LastPlayerCameraPOV.Location;
							if (bHasPrevEditorCameraTrajectoryPoint)
							{
								DrawDebugLine(World, PrevEditorCameraTrajectoryPoint, CameraLocation, DebugDrawSettings.CameraTrajectoryColor, false, LifeTime, 0, 1.5f);
							}
							PrevEditorCameraTrajectoryPoint = CameraLocation;
							bHasPrevEditorCameraTrajectoryPoint = true;

							DrawDebugSphere(World, CameraLocation, DebugDrawSettings.DebugDrawRadius, 12, DebugDrawSettings.CameraTrajectoryColor, false, LifeTime, 0, 1.25f);
						}
					}
					else
					{
						bHasPrevEditorCameraTrajectoryPoint = false;
					}

					if (DebugDrawSettings.bDrawCharacterAnchor && bDrawCharacterThisFrame)
					{
						if (ACharacter* Character = Cast<ACharacter>(OutVT.Target))
						{
							if (USkeletalMeshComponent* Mesh = Character->GetMesh())
							{
								const bool bMeshSimulatingPhysics = Mesh->IsSimulatingPhysics(FName(TEXT("pelvis")));
								const FName BoneToUse = bMeshSimulatingPhysics ? FName(TEXT("pelvis")) : FName("camera_root");
								const FVector AnchorLocation = Mesh->GetSocketTransform(BoneToUse, RTS_World).GetLocation();
								DrawDebugSphere(World, AnchorLocation, DebugDrawSettings.DebugDrawRadius, 12, DebugDrawSettings.CharacterAnchorColor, false, LifeTime, 0, 1.25f);
							}
							
						}
						
					}
				}
			}
		}
	}
#endif

	AddCachedPPBlend(CachedPostProcessSettings, 1.0f, VTBlendOrder_Override);

	SetActorLocationAndRotation(OutVT.POV.Location, OutVT.POV.Rotation, false);

#if WITH_EDITORONLY_DATA
	UpdateEditorCameraMeshVisibility();
#endif

	if (!OwningNeonPC.IsValid())
	{
		OwningNeonPC = GetOwningNeonPC();
	}

	UpdateCameraLensEffects(OutVT);

	// if engine-level camera wants control (e.g. for debug cameras), let it override what we've done here
	if (CameraStyle != NAME_Default)
	{
		OutVT.POV = OriginalPOV;
		Super::UpdateViewTarget(OutVT, DeltaTime);
	}
}

void ANeonPlayerCameraManager::InitializeViewInfo(FTViewTarget& OutVT, const FMinimalViewInfo& OriginalPOV)
{
	OutVT.POV = FMinimalViewInfo();
	OutVT.POV.Location = OriginalPOV.Location;
	OutVT.POV.Rotation = OriginalPOV.Rotation;
	OutVT.POV.AspectRatio = OriginalPOV.AspectRatio;
}

void ANeonPlayerCameraManager::UpdateCameraMode(float DeltaTime, const FTViewTarget& OutVT)
{
	const int32 InstanceIdx = GetBestCameraMode(OutVT.Target);
	UNeonCameraMode* const BestCamera = CameraModeInstances[InstanceIdx].CameraMode;
	check(BestCamera);

	if ((CameraBlendStack.Num() == 0) || (CameraBlendStack[0].Camera != BestCamera))
	{
		UNeonCameraMode* DeactivatedCamera = nullptr;
		AActor* DeactivatedCameraViewTarget = nullptr;

		if (CameraBlendStack.Num() > 0)
		{
			DeactivatedCamera = CameraBlendStack[0].Camera;
			DeactivatedCameraViewTarget = CameraBlendStack[0].ViewTarget;
			CameraBlendStack[0].bLockOutgoingPOV = DeactivatedCamera->ShouldLockOutgoingPOV();
		}

		bool bAlreadyInStack = false;
		for (int32 CamModeIndex = 0; CamModeIndex < CameraBlendStack.Num(); CamModeIndex++)
		{
			FActiveNeonCamera& CamEntry = CameraBlendStack[CamModeIndex];
			if (CamEntry.Camera == BestCamera)
			{
				bAlreadyInStack = true;
				CameraBlendStack.Swap(0, CamModeIndex);
				break;
			}
		}

		if (!bAlreadyInStack)
		{
			float TransitionTime = GetModeTransitionTime(BestCamera);
			FActiveNeonCamera NewCamEntry;
			NewCamEntry.TransitionAlpha = 0.f;
			NewCamEntry.TransitionUpdateRate = (TransitionTime > 0.f) ? (1.f / TransitionTime) : 9999.f;
			NewCamEntry.Camera = BestCamera;
			NewCamEntry.ViewTarget = OutVT.Target;
			NewCamEntry.InstanceIndex = InstanceIdx;
			NewCamEntry.BlendWeight = 0.f;

			if (BestCamera->TransitionParams.HasBlendOut())
			{
				NewCamEntry.BlendParams = BestCamera->TransitionParams;
				NewCamEntry.bUseNextCameraBlendIn = false;
			}
			else if (CameraBlendStack.Num() > 0 && CameraBlendStack[0].Camera)
			{
				NewCamEntry.BlendParams = CameraBlendStack[0].Camera->TransitionParams;
				NewCamEntry.bUseNextCameraBlendIn = true;
			}
			else
			{
				NewCamEntry.BlendParams = BestCamera->TransitionParams;
				NewCamEntry.bUseNextCameraBlendIn = true;
			}

			CameraBlendStack.Insert(NewCamEntry, 0);
		}

		if (DeactivatedCamera)
		{
			DeactivatedCamera->OnBecomeInactive(DeactivatedCameraViewTarget, BestCamera);
		}
		BestCamera->OnBecomeActive(OutVT.Target, DeactivatedCamera);
	}
}

void ANeonPlayerCameraManager::UpdateCameraBlendStack(float DeltaTime, FTViewTarget& OutVT)
{
	if (CameraBlendStack.Num() == 0 || CameraBlendStack[0].Camera == nullptr)
	{
		NEON_UE_LOG(this, LogNeonCamera, Warning, TEXT("[NeonCameraBlend][Frame %llu] CameraBlendStack is empty or invalid!"), GFrameCounter);
		return;
	}

	float TransitionUpdateRate = CameraBlendStack[0].TransitionUpdateRate;

	const float DeltaTransitionPosition = TransitionUpdateRate * DeltaTime;

	int32 RemainingCount = FMath::Max(CameraBlendStack.Num() - 1, 1);

	for (int32 StackIdx = CameraBlendStack.Num() - 1; StackIdx >= 0; --StackIdx)
	{
		FActiveNeonCamera& CamEntry = CameraBlendStack[StackIdx];

		if (!CamEntry.Camera)
		{
			continue;
		}

		if (StackIdx == 0)
		{
			CamEntry.TransitionAlpha = FMath::Clamp(CamEntry.TransitionAlpha + DeltaTransitionPosition, 0.f, 1.f);
		}
		else
		{
			CamEntry.TransitionAlpha = FMath::Clamp(CamEntry.TransitionAlpha - DeltaTransitionPosition / RemainingCount, 0.f, 1.f);
		}

		if (CamEntry.bUseNextCameraBlendIn)
		{
			CamEntry.BlendWeight = CamEntry.BlendParams.GetBlendInAlpha(CamEntry.TransitionAlpha);
		}
		else
		{
			CamEntry.BlendWeight = CamEntry.BlendParams.GetBlendOutAlpha(CamEntry.TransitionAlpha);
		}

		if (!CamEntry.ViewTarget || FMath::IsNearlyZero(CamEntry.TransitionAlpha))
		{
			CamEntry.Camera->OnRemovedFromStack();
			CameraBlendStack.RemoveAt(StackIdx);
		}
	}
}

void ANeonPlayerCameraManager::BlendCameraView(float DeltaTime, FTViewTarget& OutVT)
{
	float TotalWeight = 0.f;
	for (const auto& Entry : CameraBlendStack)
	{
		TotalWeight += Entry.BlendWeight;
	}

	if (TotalWeight == 0.f && CameraBlendStack.Num() > 0)
	{
		TotalWeight = 1.f;
	}

	TArray<float> NormalizedWeights;
	NormalizedWeights.SetNum(CameraBlendStack.Num());

	for (int32 i = 0; i < CameraBlendStack.Num(); ++i)
	{
		FActiveNeonCamera& Entry = CameraBlendStack[i];

		float NormalizedWeight = (TotalWeight > 0.f) ? (Entry.BlendWeight / TotalWeight) : 0.f;
		NormalizedWeights[i] = NormalizedWeight;

		Entry.PrevNormalizedBlendWeight = NormalizedWeight;
	}

	if (CameraBlendStack.Num() > 0)
	{
		FTViewTarget TempVT = OutVT;
		UpdateCameraInStack(0, DeltaTime, TempVT);

		FMinimalViewInfo BlendedPOV = TempVT.POV;
		BlendedPOV.ApplyBlendWeight(NormalizedWeights[0]);

		FPostProcessSettings BlendedPostProcess = TempVT.POV.PostProcessSettings;

		for (int i = 1; i < CameraBlendStack.Num(); ++i)
		{
			UpdateCameraInStack(i, DeltaTime, TempVT);

			BlendedPOV.AddWeightedViewInfo(TempVT.POV, NormalizedWeights[i]);

			FPostProcessUtils::BlendPostProcessSettings(BlendedPostProcess, TempVT.POV.PostProcessSettings, NormalizedWeights[i]);
		}
		CachedPostProcessSettings = BlendedPostProcess;
		OutVT.POV = BlendedPOV;
		OutVT.POV.PostProcessSettings = FPostProcessSettings();
		OutVT.POV.PostProcessBlendWeight = 0.f;
	}
}

int32 ANeonPlayerCameraManager::FindOrCreateCameraModeInstance(const TSubclassOf<UNeonCameraMode>& CameraModeClass,
                                                               AActor* InViewTarget)
{
	for (int Idx = 0; Idx < CameraModeInstances.Num(); ++Idx)
	{
		FNeonCameraModeInstance& Inst = CameraModeInstances[Idx];
		// if ((Inst.CameraModeClass == CameraModeClass) && (Inst.ViewTarget == InViewTarget) && (Inst.CameraMode))
		if ((Inst.CameraModeClass == CameraModeClass) && (Inst.CameraMode))
		{
			Inst.ViewTarget = InViewTarget;
			return Idx;
		}
	}
	if (!CameraModeClass)
	{
		return -1;
	}

	// no camera mode found, so we create one
	UNeonCameraMode* const NewCameraMode = NewObject<UNeonCameraMode>(this, CameraModeClass);

	NewCameraMode->PlayerCamera = this;

	FNeonCameraModeInstance NewInstance;
	NewInstance.CameraModeClass = CameraModeClass;
	NewInstance.ViewTarget = InViewTarget;
	NewInstance.CameraMode = NewCameraMode;
	NewInstance.CameraMode->OnCreated();
	UCineCameraComponent* NewCineComp = NewObject<UCineCameraComponent>(this);
	NewCineComp->AttachToComponent(GetTransformComponent(), FAttachmentTransformRules::SnapToTargetIncludingScale);
	NewCineComp->SetRelativeTransform(FTransform::Identity);
	NewCineComp->SetConstraintAspectRatio(false);

	NewInstance.CineCameraComponent = NewCineComp;

	int32 NewIdx = CameraModeInstances.Emplace(NewInstance);

	return NewIdx;
}

#if WITH_EDITORONLY_DATA
void ANeonPlayerCameraManager::UpdateEditorCameraMeshVisibility()
{
	if (!EditorCameraMeshComponent)
	{
		return;
	}

	const bool bShouldShow = UNeonCameraSettings::Get()->bEnableObserverCamera;
	SetHidden(!bShouldShow);
	EditorCameraMeshComponent->SetVisibility(bShouldShow, true);
	EditorCameraMeshComponent->SetHiddenInGame(!bShouldShow);

	if (bShouldShow)
	{
		EditorCameraMeshComponent->SetWorldLocationAndRotation(LastPlayerCameraPOV.Location, LastPlayerCameraPOV.Rotation);
	}
}
#endif

int32 ANeonPlayerCameraManager::GetBestCameraMode(AActor* Target)
{
	// Find which CitySampleCameraMode Class we should be using for this ViewTarget.
	TSubclassOf<UNeonCameraMode> CameraModeClass = DetermineBestCameraClass(Target);
	if (!CameraModeClass)
	{
		// Making sure we always have a valid class
		CameraModeClass = UNeonCameraMode::StaticClass();
	}

	return FindOrCreateCameraModeInstance(CameraModeClass, Target);
}

void ANeonPlayerCameraManager::SetViewPitchLimits(float MinPitch, float MaxPitch)
{
	ViewPitchMin = MinPitch;
	ViewPitchMax = MaxPitch;
}

void ANeonPlayerCameraManager::ResetViewPitchLimits()
{
	SetViewPitchLimits(DefaultMinPitchLimit, DefaultMaxPitchLimit);
}

TSubclassOf<UNeonCameraMode> ANeonPlayerCameraManager::GetCameraClassForCharacter_Implementation(
	const AActor* InViewTarget) const
{
	return nullptr;
}

float ANeonPlayerCameraManager::GetModeTransitionTime(const UNeonCameraMode* NewCamera) const
{
	if (CameraBlendStack.Num() == 0)
	{
		return NewCamera->TransitionParams.BlendInTime;
	}
	UNeonCameraMode* CurrentCamera = CameraBlendStack[0].Camera;
	if (!CurrentCamera)
	{
		return NewCamera->TransitionParams.BlendInTime;
	}

	if (CurrentCamera->TransitionParams.HasBlendOut())
	{
		return CurrentCamera->TransitionParams.BlendOutTime;
	}
	return NewCamera->TransitionParams.BlendInTime;
}

TSubclassOf<UNeonCameraMode> ANeonPlayerCameraManager::DetermineBestCameraClass(AActor const* InViewTarget) const
{
	TSubclassOf<UNeonCameraMode> BestCameraType = UNeonCameraMode::StaticClass();

	if (TSubclassOf<class UNeonCameraMode> CameraClass = GetCameraClassForCharacter(InViewTarget))
	{
		BestCameraType = CameraClass;
	}

	// Make sure we return a valid camera type
	return BestCameraType;
}

void FNeonCameraModeInstance::UpdateCamera(float DeltaTime, FTViewTarget& OutVT) const
{
	CameraMode->UpdateCamera(ViewTarget, nullptr, DeltaTime, OutVT);
}

void ANeonPlayerCameraManager::SetShouldApplyCameraModifiers(bool bNewValue)
{
	bShouldApplyCameraModifiers = bNewValue;
}
