// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NiagaraSystem.h"
#include "Character/NeonCharacterDefines.h"
#include "Templates/SubclassOf.h"
#include "BaitExplosionData.generated.h"

class UAkAudioEvent;
class UCurveFloat;
class UGameplayEffect;
/**
 * 
 */
USTRUCT(BlueprintType)
struct FBaitExplosionData
{
public:
	GENERATED_BODY()

	// 爆炸内圈半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion", meta = (ClampMin = "0.0", DisplayName="爆炸内圈半径"))
	float InnerRadius = 150.0f;

	// 爆炸外圈半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion", meta = (ClampMin = "0.0", DisplayName="爆炸外圈半径"))
	float ExplosionRadius = 300.0f;
	
	// 伤害系数计算曲线
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion", meta=(DisplayName="伤害系数计算曲线"))
	TObjectPtr<UCurveFloat> AttenuationCurve;

	// 忽略射线检测
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion", meta=(DisplayName="忽略射线检测"))
	bool bIgnoreLineTrace = false;

	// 爆炸特效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion", meta=(DisplayName="爆炸特效"))
	TSoftObjectPtr<UNiagaraSystem> ExplosionEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion", meta=(DisplayName="爆炸音效"))
	TSoftObjectPtr<UAkAudioEvent> ExplosionAudioEvent;
};