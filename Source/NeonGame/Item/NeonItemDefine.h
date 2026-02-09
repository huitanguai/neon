// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "NeonItemDefine.generated.h"

/**
 * 道具Define
 */

extern TAutoConsoleVariable<int32> CvarnUnlimitSkillItemCost;



UENUM(BlueprintType)
enum class EInteractType : uint8
{
	None,
	InteractItem,		// 交互道具
	BoxContain,			//宝箱容器
};

/// 抛射到目标位置表现数据
USTRUCT(BlueprintType)
struct FProjectileToPosData
{
	GENERATED_BODY()

public:
	// 掉落重力
	UPROPERTY()
	float GravityScale{ -1.f };

	// Z轴初始速度
	UPROPERTY()
	float InitVelocityZ{ 0.f };

	// 掉落的目标位置
	UPROPERTY()
	FVector FallPosition{ 0.f, 0.f, 0.f };

	// 掉落的后的朝向
	UPROPERTY(/*NotReplicated*/)
	FRotator FallDir{ 0.f, 0.f, 0.f };
};