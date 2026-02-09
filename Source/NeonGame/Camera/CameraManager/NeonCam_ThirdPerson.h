// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "NeonCameraMode.h"
#include "Character/CharacterComponent/Camera/NeonCameraData.h"
#include "NeonCam_ThirdPerson.generated.h"

class ALyraCharacter;
struct FCameraCollisionSettings;
class UCurveVector;
class UCurveFloat;


USTRUCT(BlueprintType)
struct FCameraShakeDataBase
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UNeonCameraMode> CameraModeInstance;

	UPROPERTY(BlueprintReadWrite)
	FTimerHandle TimerHandle;

	UPROPERTY(BlueprintReadWrite)
	float Stamp;

	UPROPERTY(BlueprintReadWrite)
	ECameraEffectType EffectType;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UCurveBase> Curve;

	// 标记该条数据来自 SlashData.CurveArray 的哪个 map（外层索引）
	UPROPERTY(BlueprintReadWrite)
	int32 SourceMapId;
};

/**
 * Third person camera implementation of the CitySampleCameraMode. 
 * Features camera smoothing, auto follow behaviors, and penetration avoidance.
 */
UCLASS(Blueprintable)
class NEONGAME_API UNeonCam_ThirdPerson : public UNeonCameraMode
{
	GENERATED_BODY()

public:
	UNeonCam_ThirdPerson();

	virtual void UpdateCameraModeData(const FNeonCameraData* InCameraData) override;
	virtual FVector GetFootWorldLocation();
	//~ Begin UCitySampleCameraMode Interface
	virtual void UpdateCamera(class AActor* ViewTarget, UCineCameraComponent* CineCamComp, float DeltaTime,
	                          struct FTViewTarget& OutVT) override;
	virtual void OnBecomeActive(AActor* ViewTarget, UNeonCameraMode* PreviouslyActiveMode) override;

	virtual void SkipNextInterpolation() override;

	virtual void ProcessPivotToWorld(FTransform& InPivotToWorld, float DeltaTime);

	//~ End UCitySampleCameraModeInterface

	virtual FString DisplayDebug() override;

	virtual void BeginDestroy() override;

	virtual void OnCreated() override;

	virtual void CameraShakeNotify(FTimerHandle& TimerHandle, ECameraEffectType EffectType, UCurveBase* Curve, float TimeStamp) override;

	// Z轴上的插值速度，用于减缓崎岖地面以及上下楼梯时的抖动感
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CameraSettings")
	float InterpSpeedZ = 10.f;
	
	// 摄像机摇臂遇到障碍时的缩进速度，如果是技能相机不希望有缩进，可以设成0
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CameraSettings")
	float ArmLengthInterpInSpeed = 1.5f;

	// 摄像机摇臂没有障碍时的变长速度，如果是技能相机不希望有变长，可以设成0
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CameraSettings")
	float ArmLengthInterpOutSpeed = 2.5f;

protected:
	/** Transform for the Pivot, in the ViewTarget's space. This is the point the camera rotates around. */
	FTransform TargetOffset;

	float ArmLength = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifiers")
	TArray<TSubclassOf<UCameraModifier>> ModifierClasses;

	UPROPERTY()
	TArray<TObjectPtr<UCameraModifier>> Modifiers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CameraSettings")
	FName RootBoneName = FName("camera_root");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CameraSettings")
	float NormalInterpSpeed = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CameraSettings")
	float RagdollInterpSpeed = 4.f;

	/** Min and Max pitch thresholds for the camera pivot, in degrees  */
	FVector2D PivotPitchLimits;
	
	/** Default transform for the camera in pivot space */
	FTransform SocketOffset;

	void SphereCameraPenetration(const AActor* ViewTarget,
	                             const FVector& StartLoc,
	                             const FVector& IdealLoc,
	                             float DeltaTime,
	                             FVector& OutCameraLoc, FRotator& CameraRotation);
	/** Returns the camera pivot's transform in world space */
	FTransform GetLastPivotToWorld() const
	{
		return LastPivotToWorld;
	};

	/**  Returns the pivot's transform in view target space */
	virtual FTransform GetPivotToViewTarget(const AActor* ViewTarget);

	/** Returns camera-to-pivot, before any smoothing. */
	virtual FTransform GetBaseCameraToPivot(const AActor* ViewTarget);

	/** Returns smoothed camera-to-pivot. */
	virtual FTransform GetCameraToPivot(const AActor* ViewTarget);

	/** Attempts to return view target's transform in world space */
	FTransform GetViewTargetToWorld(const AActor* ViewTarget);

	/** Computes the camera pivot's goal transform in world space */
	virtual FTransform ComputePivotToWorld(const AActor* ViewTarget);

	/** Computes the camera's goal transform in world space */
	virtual FTransform ComputeCameraToWorld(const AActor* ViewTarget, FTransform const& PivotToWorld);

	/** Computes the final FOV value during camera updates. Override as needed.*/
	virtual float ComputeFinalFOV(const AActor* ViewTarget) const
	{
		return FOV;
	}

	/** Cache of previous pivot to world transform post-smoothing */
	FTransform LastPivotToWorld;

	/** Cache of previous owner PlayerController's control rotation */
	FRotator LastControlRotation;

	virtual void OnRemovedFromStack() override;

private:
	FRotator RotationOffset;

	float CurrentDistance;

	bool bShouldPreventExtend;

	bool bRotatedInHistory = false;
	float HistoryTimer = 0.0f;
	float HistoryDuration = 0.1f;

	FVector CurrentViewLocation = FVector::ZeroVector;

	FCameraCollisionSettings CameraCollisionSettings;

	FCameraGlobalSettings CameraGlobalSettings;

	FVector LastFootWorldLocation = FVector::ZeroVector;

	bool bHasFootWorldLocation = false;
	bool bHasPivotLagState = false;
	FVector PreviousPivotLagLocation = FVector::ZeroVector;
	FRotator PreviousPivotLagRotation = FRotator::ZeroRotator;

protected:
	UPROPERTY()
	TObjectPtr<UCurveVector> TargetOffsetPitchCurve;

	UPROPERTY()
	TObjectPtr<UCurveVector> TargetOffsetYawCurve;

	float CurrentPitch;

	float YawDelta;

	FVector DynamicTargetOffset;

	FVector DynamicSocketOffset;

	float DynamicArmLength;

	FVector CollisionOffset;

	UPROPERTY()
	TObjectPtr<UCurveFloat> ArmLengthPitchCurve;

	UPROPERTY()
	TObjectPtr<UCurveFloat> ArmLengthYawCurve;

	UPROPERTY()
	TObjectPtr<UCurveVector> SocketOffsetPitchCurve;

	UPROPERTY()
	TObjectPtr<UCurveVector> SocketOffsetYawCurve;

	TWeakObjectPtr<ALyraCharacter> Hero;
};
