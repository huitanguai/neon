// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonRocketDataAsset.generated.h"

UCLASS()
class NEONGAME_API UNeonRocketDataAsset : public UNeonShootWeaponDataAsset
{
    GENERATED_BODY()

public:
    // 主火箭的数据注册ID
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocket")
    FDataRegistryId GrenadeRegistryID;

    // 火箭炮尾部特效
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Rocket")
    TObjectPtr<UFXSystemAsset> ExhaustFX;

    // 尾焰Socket名称
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocket")
    FName ExhaustSocketName = TEXT("Muzzle");

    // 子弹骨骼名称数组
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocket")
    TArray<FName> AmmoBoneNames;

    // 子弹骨骼名称数组
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rocket")
    FName DisplayBoneName;
};

UCLASS()
class NEONGAME_API UNeonBackblastDataAsset : public UDataAsset
{
    GENERATED_BODY()

public:

    // Socket名称
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName BackblastSocketName = TEXT("None");
    
    // 特效
    // UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    // TObjectPtr<UFXSystemAsset> BackblastFX;

    // 击退半径
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    float BackblastRadius = 50.0f;

    // 公共的业务伤害字段
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
    FNeonCommonDamageConfig CommonDamageConfig;

    // 击退伤害
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    float BackblastDamage = 10.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    bool bDrawDebug = false;
};