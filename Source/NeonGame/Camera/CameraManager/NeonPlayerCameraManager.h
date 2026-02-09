// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "NeonCameraMode.h"
#include "Camera/PlayerCameraManager.h"
#include "NeonPlayerCameraManager.generated.h"

class ANeonPlayerController;
class UCineCameraComponent;
class UStaticMeshComponent;

/**
 * Representations of active cameras that the manager is currently blending between
 */
USTRUCT()
struct FActiveNeonCamera
{
	GENERATED_BODY()

public:
	/** Pointer to camera instance */
	UPROPERTY()
	TObjectPtr<UNeonCameraMode> Camera = nullptr;

	/** Pointer to current view target */
	UPROPERTY()
	TObjectPtr<AActor> ViewTarget = nullptr;

	/** Interpolates towards one for incoming camera mode, towards zero for the other ones. */
	float TransitionAlpha = 0.f;

	/** Update rate for transition */
	float TransitionUpdateRate = 0.f;

	/** Current blend weight in blend stack */
	float BlendWeight = 0.f;

	float PrevNormalizedBlendWeight = 0.f;

	/** CitySampleCameraModeInstance associated with this active camera object */
	int32 InstanceIndex = INDEX_NONE;

	/** Cache of camera previous view info */
	FMinimalViewInfo LastPOV;

	/** If true, view info will be locked during camera transitions involving this camera */
	bool bLockOutgoingPOV = false;

	FCustomTransitionParams BlendParams;

	bool bUseNextCameraBlendIn = false;
};

/** Instances of camera modes that can be used/reused to support active cameras */
USTRUCT(BlueprintType)
struct FNeonCameraModeInstance
{
	GENERATED_BODY()

public:
	/** Camera mode class associated with the instance */
	UPROPERTY()
	TSubclassOf<class UNeonCameraMode> CameraModeClass;

	/** View target that the instance is focusing */
	UPROPERTY()
	TObjectPtr<AActor> ViewTarget = nullptr;

	/** Camera mode object associated with the instance */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly)
	TObjectPtr<UNeonCameraMode> CameraMode = nullptr;

	/** Cine cam component associated with the instance */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly)
	TObjectPtr<UCineCameraComponent> CineCameraComponent = nullptr;

	/** Triggers an update on the underlying camera mode associated with the instance */
	void UpdateCamera(float DeltaTime, FTViewTarget& OutVT) const;
};


/**
 * Representations of active cameras that the manager is currently blending between
 */
UCLASS()
class NEONGAME_API ANeonPlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	ANeonPlayerCameraManager(const FObjectInitializer& ObjectInitializer);

	//~ Begin APlayerCameraManager Interface
	virtual void UpdateViewTarget(struct FTViewTarget& OutVT, float DeltaTime) override;
	virtual void DisplayDebug(class UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;
	//~ End APlayerCameraManager Interface

	void UpdateCameraModeDataForClass(const TSubclassOf<UNeonCameraMode>& CameraModeClass, AActor* InViewTarget, const FNeonCameraData* InCameraData);

	/** Will create if it doesn't find one.  Returns index into CameraModeInstances. */
	int32 GetBestCameraMode(AActor* ViewTarget);

	void SetShouldApplyCameraModifiers(bool bNewValue);

	/** Sets view pitch limits to the values passed in */
	UFUNCTION(BlueprintCallable)
	void SetViewPitchLimits(float MinPitch, float MaxPitch);

	/** Sets view pitch limits to values that were originally set in class defaults */
	UFUNCTION(BlueprintCallable)
	void ResetViewPitchLimits();

	/** List of available camera mode instances */
	UPROPERTY(Transient, EditInstanceOnly, BlueprintReadOnly)
	TArray<FNeonCameraModeInstance> CameraModeInstances;

	/** Attempts to find existing camera mode instance to set the new view target, and creates a new camera mode instance if no existing candidates are found */
	int32 FindOrCreateCameraModeInstance(const TSubclassOf<UNeonCameraMode>& CameraModeClass, AActor* InViewTarget);

protected:
	/** Returns camera mode that is deemed appropriate for the current view target */
	UFUNCTION(BlueprintNativeEvent, Category = Camera)
	TSubclassOf<UNeonCameraMode> GetCameraClassForCharacter(const AActor* InViewTarget) const;
	TSubclassOf<UNeonCameraMode> GetCameraClassForCharacter_Implementation(const AActor* InViewTarget) const;

	/** Update individual camera modes that correspond with the index passed in */
	void UpdateCameraInStack(int32 StackIdx, float DeltaTime, FTViewTarget& OutVT);

	/** Returns transition time determined by the camera modes we are transitioning between */
	float GetModeTransitionTime(const UNeonCameraMode* ToMode) const;

	/** Stack of active camera the manager will attempt to blend between */
	UPROPERTY(Transient)
	TArray<struct FActiveNeonCamera> CameraBlendStack;

	/** Attempts to cast and return the camera manager's owning CitySample Player Controller */
	ANeonPlayerController* GetOwningNeonPC() const;

private:
	struct FDisplayDebugFrameDelta
	{
		uint64 FrameCounter = 0;
		float DtSeconds = 0.f;

		FVector CameraDelta = FVector::ZeroVector;
		float CameraDistanceCm = 0.f;
		float CameraSpeedCmPerSec = 0.f;

		FVector TargetDelta = FVector::ZeroVector;
		float TargetDistanceCm = 0.f;
		float TargetSpeedCmPerSec = 0.f;
	};

	/** Determines the best camera mode for a potential view target */
	TSubclassOf<UNeonCameraMode> DetermineBestCameraClass(AActor const* ViewTarget) const;

	/** The destination POV of an active transition */
	FMinimalViewInfo TransitionGoalPOV;

	bool bShouldApplyCameraModifiers = true;

	/** Cache of starting min pitch limit value */
	float DefaultMinPitchLimit = 0.0f;

	/** Cache of starting max pitch limit value */
	float DefaultMaxPitchLimit = 0.0f;

	static void InitializeViewInfo(FTViewTarget& OutVT, const FMinimalViewInfo& OriginalPOV);

	void UpdateCameraMode(float DeltaTime, const FTViewTarget& OutVT);

	void UpdateCameraBlendStack(float DeltaTime, FTViewTarget& OutVT);

	void BlendCameraView(float DeltaTime, FTViewTarget& OutVT);

	TWeakObjectPtr<ANeonPlayerController> OwningNeonPC;

	FPostProcessSettings CachedPostProcessSettings;

	bool bHasPrevDisplayDebugSample = false;
	double PrevDisplayDebugWorldTimeSec = 0.0;
	FVector PrevDisplayDebugCameraLocation = FVector::ZeroVector;
	FVector PrevDisplayDebugTargetLocation = FVector::ZeroVector;
	TWeakObjectPtr<AActor> PrevDisplayDebugTargetActor;
	FDisplayDebugFrameDelta DisplayDebugFrameDeltas[3];
	int32 DisplayDebugFrameDeltaCount = 0;

#if WITH_EDITORONLY_DATA
	void UpdateEditorCameraMeshVisibility();

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> EditorCameraMeshComponent = nullptr;

	bool bObserverCameraNeedsInit = false;
	FRotator ObserverAnchorRotation = FRotator::ZeroRotator;
	float ObserverYawDeg = 0.f;
	float ObserverPitchDeg = 0.f;
	float ObserverDistanceCm = 300.f;

	FMinimalViewInfo LastPlayerCameraPOV;

	bool bHasPrevEditorCameraTrajectoryPoint = false;
	FVector PrevEditorCameraTrajectoryPoint = FVector::ZeroVector;
#endif
};
