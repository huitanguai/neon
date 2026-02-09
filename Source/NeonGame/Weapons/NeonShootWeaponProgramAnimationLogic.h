// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonShootWeaponLogicObject.h"
#include "Kismet/KismetMathLibrary.h"
#include "NeonShootWeaponProgramAnimationLogic.generated.h"

class UNeonAnimInstance;
/**
 * 真枪持续程序化动画相关logic
 */
UCLASS(Blueprintable, BlueprintType)
class UNeonShootWeaponProgramAnimationLogic : public UNeonShootWeaponLogicObject
{
	GENERATED_BODY()

protected:
	virtual void Init(ULyraWeaponInstance* WeaponInstance) override;

	TWeakObjectPtr<UNeonAnimInstance> CharacterAnimInstance;

	// 时间轴
	float BreathTimePosition = 0.f;

	// 当前武器偏移
	FRotator CurrentWeaponBreathOffset = FRotator::ZeroRotator;

	// 目标偏移，用于平滑过度
	FRotator TargetWeaponBreathOffset = FRotator::ZeroRotator;

	//移动叠加呼吸相关配置
	float MoveBreathTimePosition = 0.f;
	FRotator CurrentMoveBreathOffset = FRotator::ZeroRotator;
	FRotator TargetMoveBreathOffset = FRotator::ZeroRotator;

	// 当前累计的总武器呼吸偏移（所有曲线之和）
	FRotator TotalWeaponBreathOffset = FRotator::ZeroRotator;
	FVector TotalCameraBreathOffset = FVector::ZeroVector;

	// Idle 呼吸曲线的弹簧状态（枪）
	UPROPERTY()
	FVectorSpringState IdleGunBreathSpringState;

	// Idle 呼吸曲线的弹簧状态（相机）
	UPROPERTY()
	FVectorSpringState IdleCameraBreathSpringState;

	// 移动呼吸曲线的弹簧状态（枪）
	UPROPERTY()
	FVectorSpringState MoveGunBreathSpringState;

	// 移动呼吸曲线的弹簧状态（相机）
	UPROPERTY()
	FVectorSpringState MoveCameraBreathSpringState;

	// Idle 呼吸 - 相机
	UPROPERTY()
	FVector IdleCameraCurrentAbs = FVector::ZeroVector; // 当前插值后的绝对偏移
	UPROPERTY()
	FVector IdleCameraLastAppliedAbs = FVector::ZeroVector; // 上一帧已经应用的绝对偏移

	// Move 呼吸 - 相机
	UPROPERTY()
	FVector MoveCameraCurrentAbs = FVector::ZeroVector;
	UPROPERTY()
	FVector MoveCameraLastAppliedAbs = FVector::ZeroVector;

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintNativeEvent)
	void ProcessBreathCurve(
		const FBreathCurveConfig& Config,
		float& TimePosition,
		FRotator& CurrentOffset,
		FRotator& TargetOffset,
		float DeltaTime,
		bool bShouldPlay,
		FVectorSpringState& GunSpringState,
		FVectorSpringState& CameraSpringState,
		FVector& CameraCurrentAbs,
		FVector& CameraLastAppliedAbs
	);

	UFUNCTION(BlueprintNativeEvent)
	bool GetCharacterIsAimingIdle();

	UFUNCTION(BlueprintNativeEvent)
	bool GetCharacterIsIdle();

	UFUNCTION(BlueprintNativeEvent)
	bool GetCharacterIsDiving();

	UFUNCTION(BlueprintNativeEvent)
	bool GetCharacterIsAiming();

	UFUNCTION(BlueprintNativeEvent)
	bool GetCharacterIsFiring();

	void CalculateWeaponRoll(float DeltaTime);

	UFUNCTION(BlueprintNativeEvent)
	void ApplyWeaponBreathOffset(const FRotator& WeaponRotationOffset);

	UFUNCTION(BlueprintNativeEvent)
	void ApplyCameraBreathOffset(const FVector& CameraOffset);

	UFUNCTION(BlueprintNativeEvent)
	void ApplyWeaponRoll();

protected:
	float AbsLastCameraRotationYaw = 0.f;

	FFloatSpringState RotateSpringState = FFloatSpringState();
	FFloatSpringState StrafeRollSpringState = FFloatSpringState();
	FFloatSpringState StrafeYawSpringState = FFloatSpringState();

	float CurYawSpeed = 0.f;

	float CurStrafeRollSpeed = 0.f;
	float CurStrafeYawSpeed = 0.f;

	FRotator GunSwayRotator = FRotator::ZeroRotator;
};
