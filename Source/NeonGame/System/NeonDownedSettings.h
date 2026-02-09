// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/DataAsset.h"
#include "GameFeatures/GameFeatureAction_AddInputContextMapping.h"
#include "NeonDownedSettings.generated.h"

/**
 * UNeonDownedSettings
 *
 *  Global settings for the Downed (incapacitated) system.
 */
UCLASS(BlueprintType, Const, Meta=(DisplayName="Downed Settings"))
class NEONGAME_API UNeonDownedSettings : public UDataAsset
{
    GENERATED_BODY()

public:
    // 默认倒地次数（复活时重置）
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Core", meta=(ClampMin="0"))
    int32 DefaultDownCount = 2;

    // 倒地生命值上限
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Health", meta=(ClampMin="0"))
    float MaxDownedHealth = 100.0f;

    // 倒地生命值每秒衰减
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Health", meta=(ClampMin="0"))
    float DownedHealthDecayRate = 20.0f;

    // 倒地期间伤害系数（例如 0.5）
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Damage", meta=(ClampMin="0"))
    float DownedDamageMultiplier = 0.5f;

    // 放弃倒地：每秒消耗的能量（按下时）
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Energy", meta=(ClampMin="0"))
    float GiveUpDownedConsumeRate = 30.0f;

    // 放弃倒地：每秒恢复的能量（松开时，HealthComponent Tick 恢复）
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Energy", meta=(ClampMin="0"))
    float GiveUpDownedRecoveryRate = 40.0f;

    // 放弃倒地能量上限（本地能量条最大值）
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Energy", meta=(ClampMin="0"))
    float GiveUpDownedEnergyMax = 100.0f;

    // 救援所需长按时间（秒）
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Rescue", meta=(ClampMin="0"))
    float RescueHoldSeconds = 3.0f;

    // 救援成功后回复的生命值
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Rescue", meta=(ClampMin="0"))
    float RescueHealAmount = 50.0f;

    // 请求救援的冷却时间（秒），在倒地期间用于抑制频繁广播
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Rescue", meta=(ClampMin="0"))
    float RescueRequestCooldownSeconds = 5.0f;

    // 救援最大距离（单位：cm）
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Rescue", meta=(ClampMin="0"))
    float RescueMaxDistance = 100.0f;

    // 救援时与目标的最大朝向差（单位：度）
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Rescue", meta=(ClampMin="0"))
    float RescueMaxYawDiffDegrees = 30.0f;

    // 救援时角色的旋转速度系数，1.0代表和平地运动一样
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Downed|Rescue", meta=(ClampMin="0"))
    float RescueDownedRotationSpeedScale = .2f;
};
