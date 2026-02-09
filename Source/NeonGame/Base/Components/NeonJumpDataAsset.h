// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Engine/Classes/Engine/DataAsset.h"
#include "NeonJumpDataAsset.generated.h"

class UCurveFloat;

UCLASS()
class NEONGAME_API UNeonJumpDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float JumpCooldownTime = .2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxFallingSpeed = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float GravityScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bEnableWarpJumping = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (EditCondition = "bEnableWarpJumping", EditConditionHides))
	TObjectPtr<UCurveFloat> SlopeMappingCurve;

	// 中等落地的高度阈值（单位：厘米）
	// 当下落高度大于等于此值但小于重落地高度时，判定为中等落地
	// 小于此高度为轻落地
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landing", meta = (ClampMin = "0", UIMin = "0"))
	float MediumLandingHeight = 500.0f;

	// 重落地的高度阈值（单位：厘米）
	// 当下落高度大于等于此值时，判定为重落地
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landing", meta = (ClampMin = "0", UIMin = "0"))
	float HeavyLandingHeight = 1000.0f;

	// 这个逻辑是在角色蓝图里写的（历史遗留原因）,base::UpdateRotation_PreCMC
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AirControl")
	FRotator RotationRateInAir = FRotator(0.0f, 8.5f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AirControl")
	float RotationThresholdInAir = 150.f;

	UPROPERTY(EditAnywhere, Category = "AirControl")
	float AirControlAcceleration = 0.05f;
	
	UPROPERTY(EditAnywhere, Category = "AirControl")
	float MaxAirControlSpeed = 0.05f;

	UPROPERTY(EditAnywhere, Category = "AirControl")
	float AirControlDeceleration = 0.05f;

	/** 根据旋转角度差映射旋转插值时间的曲线，X轴角度（0~180），Y轴插值时间（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JumpRotation")
	TObjectPtr<UCurveFloat> RotationInterpTimeCurve;
};