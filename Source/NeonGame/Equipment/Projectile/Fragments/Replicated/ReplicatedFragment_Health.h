// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Equipment/Projectile/Fragments/Replicated/ProjectileFragment_Replicated.h"
#include "ReplicatedFragment_Health.generated.h"

// 接受伤害的子弹抗性配置
USTRUCT(BlueprintType)
struct FProjectile_ReplicatedDamageResistanceConfig
{
	GENERATED_BODY()

	FProjectile_ReplicatedDamageResistanceConfig()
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

/**
 * 
 */
UCLASS()
class NEONGAME_API UReplicatedFragment_Health : public UProjectileFragment_Replicated
{
	GENERATED_BODY()

public:
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const override;
	virtual void OnProjectileReceiveDamage(ANeonProjectileBase* Projectile, const FNeonDamageContext& DamageContext) const override;
	float GetDamageResistance(FGameplayTag DamageType) const;

protected:
	/** Server-side damage entry point; returns true if health reaches zero */
	static bool ApplyDamageOnAuthority(ANeonProjectileBase* Projectile, float DamageAmount, const FHitResult& InHitResult);

	
protected:
	// 是否可以接受傷害
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bCanReceiveDamage = true;

	// 子弹最大生命值
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float MaxHealth = 100.f;

	// 伤害抗性配置
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FProjectile_ReplicatedDamageResistanceConfig> DamageResistanceConfigs;
		
		
};
