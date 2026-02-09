// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "NeonProjectileMovementComponent.generated.h"


UENUM(BlueprintType)
enum class EHomingMode : uint8
{
	/** Default: Use parent UProjectileMovementComponent's homing logic */
	Default,
	/** TargetLocation: Always home toward the target's location.
	   - If HomingSocketName is set and target is a Mesh, use that socket location.
	   - Otherwise, use the target component's origin.
	   - No homing if the target becomes invalid. */
	HomeToTarget,
	/** TargetLastKnownLocation: Home toward the target's current location while valid.
		If the target becomes invalid, continue homing toward the last known location.
		This mimics legacy bAllowHomingInvalidTarget = true behavior. */
	HomeToLastKnown,
	/** FixedLocation: Home toward a fixed world position (HomingLocation), regardless of whether a target exists.
	 * Only should be used when initialize the projectile */
	HomeToFixed,
};

USTRUCT()
struct FProjectileHomingRuntime
{
	GENERATED_BODY()

	/** Current homing mode */
	EHomingMode HomingMode = EHomingMode::Default;

	/** Target component (may be mesh or root) */
	TWeakObjectPtr<USceneComponent> TargetComponent;

	/** Socket name (only used when tracking mesh socket) */
	FName HomingSocketName = NAME_None;

	/** Fixed location used in FixedLocation mode */
	FVector HomingLocation = FVector::ZeroVector;

	/** Extra offset applied to computed target location */
	FVector WorldOffset = FVector::ZeroVector;

	/** Local offset relative to target component or socket */
	FVector LocalAimOffset = FVector::ZeroVector;

	/** Per-frame cached aim result */
	FVector CurrentAimLocation = FVector::ZeroVector;

	/** Stored last target location when target becomes invalid */
	FVector TargetLastFrameLocation = FVector::ZeroVector;

	/** Strength for homing; mirrors HomingAccelerationMagnitude for clarity */
	float HomingAccelerationMag = 0.f;

	/** Whether homing is active */
	bool bIsHomingProjectile = false;
};


/**
 * Homing projectile movement component with additional modes:
 * - Can lock to a component's socket if it's a SkeletalMesh
 * - Can continue tracking last known location after target is lost
 * - Can track an arbitrary fixed location
 * - Can track with additional offset
 * - bIsHomingProjectile need set true for Homing
 */
UCLASS()
class NEONGAME_API UNeonProjectileMovementComponent : public UProjectileMovementComponent
{
	GENERATED_BODY()

public:
	UNeonProjectileMovementComponent(const FObjectInitializer& ObjectInitializer);

	/** Runtime homing state, aggregated 只改TargetLastFrameLocation */
	mutable FProjectileHomingRuntime HomingRuntime;

	/**
	 * 计算并返回本帧投射物的“追踪加速度向量”(Homing Acceleration)。
	 * 可通过 WorldOffset 对计算结果进行偏移
	 * 可在目标失效时使用 TargetLastFrameLocation 缓存位置继续追踪
	 */
	virtual FVector ComputeHomingAcceleration(const FVector& InVelocity, float DeltaTime) const override;

	/**
	 * 计算并返回本帧总加速度向量。
	 * 根据 HomingMode 调用自定义 ComputeHomingAcceleration 并仅在计算出有效的自定义加速度时叠加到基础加速度
	 */
	virtual FVector ComputeAcceleration(const FVector& InVelocity, float DeltaTime) const override;

	// 更新CurrentAimLocation
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Preferred entry: apply all runtime data at once
	void ApplyHomingRuntime(const FProjectileHomingRuntime& Runtime);

	void ClearAllHomingData();

	
protected:
	/** Helper to compute acceleration towards given world-space location */
	FVector ComputeAccelerationTowards(const FVector& TargetLocation) const;

	FVector ComputeCurrentAimLocation() const;

	void AddLocalAimOffset(FVector& OutResult) const;

public:
	FORCEINLINE FVector GetAimLocation() const { return HomingRuntime.CurrentAimLocation; }
};
