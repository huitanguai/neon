// Fill out your copyright notice in the Description page of Project Settings.
// 定义一些游戏玩法相关公共数据
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "NeonGameTypes.generated.h"

// 游戏难度等级枚举
UENUM(BlueprintType)
enum class EGameDifficultyLevel : uint8
{
	None = 0     UMETA(DisplayName = "未定义"),
	Difficulty1  UMETA(DisplayName = "难度1"),
	Difficulty2  UMETA(DisplayName = "难度2"),
	Difficulty3  UMETA(DisplayName = "难度3"),
	Difficulty4  UMETA(DisplayName = "难度4"),
	Difficulty5  UMETA(DisplayName = "难度5"),
	Difficulty6  UMETA(DisplayName = "难度6"),
	Difficulty7  UMETA(DisplayName = "难度7"),
	Difficulty8  UMETA(DisplayName = "难度8"),
	Difficulty9  UMETA(DisplayName = "难度9"),
	Difficulty10 UMETA(DisplayName = "难度10"),
	Difficulty11 UMETA(DisplayName = "难度11"),
	Difficulty12 UMETA(DisplayName = "难度12"),
	Difficulty13 UMETA(DisplayName = "难度13"),
	Difficulty14 UMETA(DisplayName = "难度14"),
	Difficulty15 UMETA(DisplayName = "难度15"),

	Max          UMETA(Hidden) // 标记最大值（可选）
};
