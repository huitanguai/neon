// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "ProjectileFragment_ReceiveDamage.generated.h"


// 接受伤害的子弹抗性配置
USTRUCT(BlueprintType)
struct FProjectile_ReceiveDamage_DamageResistanceConfig
{
	GENERATED_BODY()

	FProjectile_ReceiveDamage_DamageResistanceConfig()
	{
		DamageResistance = 0.f;
	}
	
	// 伤害类型
	UPROPERTY(EditAnywhere, meta = (GameplayTagFilter = "Damage"))
	FGameplayTag DamageType;
	
	// 伤害抗性
	UPROPERTY(EditAnywhere, meta = (ClampMin = 0, ClampMax = 1))
	float DamageResistance;
};

// 接受伤害的子弹数据
struct FProjectile_ReceiveDamageData
{
	FProjectile_ReceiveDamageData()
	{
		CurrentHealth = 0.f;
	}
	
	// 当前子弹生命值
	float CurrentHealth;
};

/**
 * 
 */
UCLASS()
class NEONGAME_API UProjectileFragment_ReceiveDamage : public UProjectileFragment
{
	GENERATED_BODY()

public:
	UProjectileFragment_ReceiveDamage()
	{
		bCanReceiveDamage = true;
		MaxHealth = 100;
	}

	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const override;
	virtual void OnProjectileReceiveDamage(ANeonProjectileBase* Projectile, const FNeonDamageContext& DamageContext) const;
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile,
		const FVector& Location,
		const FRotator& Rotation,
		EGrenadeDetonationType DetonationType,
		const FHitResult& HitResult) const override;

	// 获取伤害系数
	float GetDamageResistance(FGameplayTag DamageType) const;

public:
	// 是否可以接受傷害
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bCanReceiveDamage;
	
	// 子弹最大生命值
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float MaxHealth;

	// 伤害抗性配置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FProjectile_ReceiveDamage_DamageResistanceConfig> DamageResistanceConfigs;

protected:
	static TMap<TWeakObjectPtr<ANeonProjectileBase>, FProjectile_ReceiveDamageData> ProjectileDataMap;
};
