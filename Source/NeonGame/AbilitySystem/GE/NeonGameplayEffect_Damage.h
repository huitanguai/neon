// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "AI/NeonAICommon.h"
#include "NeonGameplayEffect_Damage.generated.h"

/**
 * 为了便于扩展受击值，伤害值，伤害类型等各种业务字段，添加了此GE基类，后续GAS的伤害GE建议主要继承此类
 */
UCLASS()
class NEONGAME_API UNeonGameplayEffect_Damage : public UGameplayEffect
{
	GENERATED_BODY()
	
#pragma region NeonAIDamage
public:
	// 相关AI的攻击、受击业务字段
	UPROPERTY(EditAnywhere, Category = "Neon|AI Damage")
	FNeonAIDamageData AIDamageData;

#pragma endregion
};
