// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Engine/DataAsset.h"
#include "NeonCharacterAnimDataAsset.generated.h"

class UCurveFloat;

USTRUCT(BlueprintType)
struct FNeonCharacterAnimMotionData
{
	GENERATED_BODY()

public:
	FNeonCharacterAnimMotionData()
		: CharacterType(0)
		, PivotSpeed(500.f)
		, HoldLongGunSpeed(500.f)
		, HoldShortGunSpeed(500.f)
		, HoldWeaponButNotMathchedSpeed(500.f)
		, UnarmedSpeed(520.f)
		, SprintPlayRateCurve(nullptr)
		, SprintSimplePlayRateRange(FFloatRange(0.5, 1.f))
	{
	}

	FNeonCharacterAnimMotionData& operator =(const FNeonCharacterAnimMotionData& Other)
	{
		CharacterType = Other.CharacterType;
		SprintSimplePlayRateRange = Other.SprintSimplePlayRateRange;
		PivotSpeed = Other.PivotSpeed;
		HoldLongGunSpeed = Other.HoldLongGunSpeed;
		HoldShortGunSpeed = Other.HoldShortGunSpeed;
		HoldWeaponButNotMathchedSpeed = Other.HoldWeaponButNotMathchedSpeed;
		UnarmedSpeed = Other.UnarmedSpeed;
		SprintPlayRateCurve = Other.SprintPlayRateCurve;
		return *this;
	}

	// ** 配置所属角色 **
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int CharacterType = 0;

	// ** 基准速度 **
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion - Sprint", meta = (ClampMin = 1))
	float PivotSpeed;

	// ** 持长枪下的标准速度 **
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion - Sprint", meta = (ClampMin = 1))
	float HoldLongGunSpeed;

	// ** 持短枪下的标准速度 **
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion - Sprint", meta = (ClampMin = 1))
	float HoldShortGunSpeed;

	// ** 非空手下,没有匹配合适武器(长,短枪)下的默认速度 ** 
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion - Sprint", meta = (ClampMin = 1))
	float HoldWeaponButNotMathchedSpeed;

	// ** 空手下的标准速度 **
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion - Sprint", meta = (ClampMin = 1))
	float UnarmedSpeed;

	// ** 疾跑速率曲线 **
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion - Sprint")
	TObjectPtr<UCurveFloat> SprintPlayRateCurve;

	// ** 疾跑速率采样范围 Default:[0.5f - 1.0f] **
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion - Sprint")
	FFloatRange SprintSimplePlayRateRange;

};

// 角色动画motion相关配置
UCLASS(Blueprintable)
class UNeonCharacterAnimMotionDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	FNeonCharacterAnimMotionData* GetNeonCharacterMotionData(int CharacterType);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FNeonCharacterAnimMotionData> NenoCharacterAnimMotionDatas;
};