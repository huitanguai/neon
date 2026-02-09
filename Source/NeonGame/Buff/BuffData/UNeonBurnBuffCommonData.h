// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Materials/Material.h"
#include "Particles/ParticleSystem.h"
#include "UNeonBurnBuffCommonData.generated.h"

USTRUCT(Blueprintable, BlueprintType)
struct FFireStartPosData
{
	GENERATED_BODY()
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UFXSystemAsset> BurnEffect;
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName BoneName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FRotator Rotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BurnEffectScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BurnEffectSpawnCount = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool BurnEffectUseSkeletaMesh = true;

};


USTRUCT(Blueprintable, BlueprintType)
struct FFireStartPosDatas
{
	GENERATED_BODY()
    
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FFireStartPosData> FireStartPosDatas;

	// UPROPERTY(EditAnywhere, BlueprintReadWrite)
	// TObjectPtr<UMaterial> FireParentMaterial;
};

/**
 * 火焰BUFF通用难配置模块的统一DA
 */
UCLASS()
class  UUNeonBurnBuffCommonData : public UDataAsset
{
	GENERATED_BODY()
	
public:
	//起火点配置，蓝图名称请使用全大写
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FX|HitPos")
	TMap<FString,FFireStartPosDatas> BurnBuffFireStartPosDatas;
};
