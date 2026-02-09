// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "ProjectileFragment_NiagaraEffect.generated.h"

USTRUCT()
struct FNiagaraStates
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly)
	TArray<TObjectPtr<UNiagaraSystem>> NiagaraSystems;

	UPROPERTY(EditDefaultsOnly, meta = (Bitmask, BitmaskEnum = "/Script/NeonGame.EProjectileStateFlags"))
	int32 TriggerStates = 0;
	
};

// 生成特效配置 
USTRUCT(BlueprintType)
struct FProjectileFragment_NiagaraParamConfig
{
	GENERATED_BODY()

	FProjectileFragment_NiagaraParamConfig()
	{
		OffsetLocation = FVector::ZeroVector;
		Rotation = FRotator::ZeroRotator;
		Scale = FVector(1.f);
	}
	
	// 特效生成位置偏移
	UPROPERTY(EditDefaultsOnly)
	FVector OffsetLocation;
	// 特效生成旋转
	UPROPERTY(EditDefaultsOnly)
	FRotator Rotation;
	// 特效生成缩放
	UPROPERTY(EditDefaultsOnly)
	FVector Scale;
};

/**
 * 用在没有Mesh的Projectile上，代替mesh，绑定到 RotationPivot
 */
UCLASS()
class NEONGAME_API UProjectileFragment_NiagaraEffect : public UProjectileFragment
{
	GENERATED_BODY()

public:
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, float LaunchVelocity, float CustomExplodeDelay) const override;
	
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;

	
protected:
	// 子弹生成特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UNiagaraSystem> SpawnNiagaraSystem;
	// 生成特效配置 
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FProjectileFragment_NiagaraParamConfig SpawnNiagaraParamConfig;
	
	// 附加子弹特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UNiagaraSystem> NiagaraSystem;
	// 附加子弹特效配置 
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FProjectileFragment_NiagaraParamConfig NiagaraParamConfig;
	
	// 叠加到Mesh上的材质
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UMaterialInterface> OverlayMaterial;

	//材质参数
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<FName, float> MaterialParameters;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bRenderCustomDepth = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly,Meta = (EditCondition = "bRenderCustomDepth", EditConditionHides))
	int32 CustomDepthStencilValue = 0;
	
};
