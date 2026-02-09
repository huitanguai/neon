// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Character/NeonCharacterDefines.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NeonExplosionSystemStatics.generated.h"

class ANeonProjectileBase;

USTRUCT(BlueprintType)
struct FNeonExplosionParams
{
	GENERATED_BODY()

	FNeonExplosionParams()
	{
		DamageObjectTypeQueries.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
		DamageObjectTypeQueries.Add(UEngineTypes::ConvertToObjectType(ECC_Destructible));
	}

	// 伤害随距离的衰减曲线
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	TSoftObjectPtr<UCurveFloat> DamageAttenuationCurve;

	// 基础伤害
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	float BaseDamage = 100.0f;

	//男枪击退怪物demo配置 闲人勿配
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	float ImpulseVelocity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	FVector ImpulseAddition = FVector::ZeroVector;
	// 内圈伤害类型Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	FGameplayTag InnerDamageTypeTag;

	// 外圈伤害类型Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	FGameplayTag OuterDamageTypeTag;

	// 冲击波类型Tag
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impulse")
	FGameplayTag ImpulseTypeTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impulse")
	TSoftObjectPtr<UCurveFloat> ImpulseHitAttenuationCurve;

	// 公共的业务伤害字段
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	FNeonCommonDamageConfig CommonDamageConfig;

	// 冲击波半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impulse", meta = (ClampMin = "0.0"))
	float ImpulseRadius = 450.0f;

	// 爆炸外圈半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion", meta = (ClampMin = "0.0"))
	float ExplosionOuterRadius = 300.0f;

	// 爆炸内圈半径
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion", meta = (ClampMin = "0.0"))
	float ExplosionInnerRadius = 150.0f;

	// 多起点(前后左右上下)的射线检测
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Explosion")
	bool bUseMultiOriginLineTrace = false;
	
	// 爆炸检测的对象类型查询
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Explosion")
	TArray<TEnumAsByte<EObjectTypeQuery>> DamageObjectTypeQueries;
};

/**
 * 处理所有爆炸
 */
UCLASS()
class NEONGAME_API UNeonExplosionSystemStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	/** 获取爆炸范围目标 */
	UFUNCTION(BlueprintCallable, Category="Explosion")
	static void GetTargetsInExplosionRange(UObject* WorldContext, FVector Origin, const FNeonExplosionParams& Params, TArray<AActor*>& OutActors, const TArray<AActor*>& ActorsToIgnore);

	/** 计算伤害比例 */
	UFUNCTION(BlueprintCallable, Category="Explosion")
	static float CalculateDamageRatio(float Distance, const FNeonExplosionParams& Params);

	UFUNCTION(BlueprintCallable, Category="Explosion")
	static float CalculateImpulseRatio(float Distance, const FNeonExplosionParams& Params);

	UFUNCTION(BlueprintCallable, Category="Explosion")
	static float CalculateRatio(float Distance, const FNeonExplosionParams& Params);

	/** 检查视线 */
	UFUNCTION(BlueprintCallable, Category="Explosion")
	static bool CheckLineOfSight(UObject* WorldContext, FVector Origin, AActor* Target, const FNeonExplosionParams& Params, FHitResult& OutHitResult, const TArray<AActor*>& InActorsToIgnore,  bool bShouldReturnPhysicalMaterial = false);

	/** 应用伤害 */
	UFUNCTION(BlueprintCallable, Category="Explosion")
	static void ApplyExplosionDamage(AActor* Instigator, AActor* DamageCauser, AActor* Target, const FHitResult& HitResult, const FNeonExplosionParams& Params, const float& DamageRatio);

	UFUNCTION(BlueprintCallable, Category="Explosion")
	static void ApplyImpactToTarget(AActor* DamageCauser, AActor* Target, const float& ImpulseVelocity);

	UFUNCTION(BlueprintCallable, Category="Explosion")
	static void ApplyExplosionDamageAndImpact(AActor* Instigator, AActor* DamageCauser, AActor* Target, const FHitResult& HitResult, const FNeonExplosionParams& Params, const float& DamageRatio, const float& ImpulseVelocity);
	
	UFUNCTION(BlueprintCallable, Category="Explosion")
	static bool CheckAdditionalHitPoints(UObject* WorldContext, const FVector& Origin, const TArray<FVector>& AdditionalHitPoints,
		const TArray<AActor*>& InActorsToIgnore, AActor* Target, FHitResult& OutHitResult, bool bShouldReturnPhysicalMaterial = false);

	// 获取目标的额外命中点
	static TArray<FVector> GetTargetAdditionalHitPoints(UObject* WorldContext, const AActor* Target);
};
