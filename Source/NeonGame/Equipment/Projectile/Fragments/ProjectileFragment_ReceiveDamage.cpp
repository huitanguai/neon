// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/Fragments/ProjectileFragment_ReceiveDamage.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Kismet/KismetSystemLibrary.h"

TMap<TWeakObjectPtr<ANeonProjectileBase>, FProjectile_ReceiveDamageData> UProjectileFragment_ReceiveDamage::ProjectileDataMap;

void UProjectileFragment_ReceiveDamage::OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const
{
	Super::OnProjectileLaunched(Projectile, LaunchParams);

	// 初始化子弹生命值
	ProjectileDataMap.FindOrAdd(Projectile).CurrentHealth = MaxHealth;
}

void UProjectileFragment_ReceiveDamage::OnProjectileReceiveDamage(ANeonProjectileBase* Projectile, const FNeonDamageContext& DamageContext) const
{
	FProjectile_ReceiveDamageData* CarriesHealthData = ProjectileDataMap.Find(Projectile);

	if (CarriesHealthData == nullptr)
	{
		return;
	}
	
	// 获取伤害抗性计算伤害比例
	float DamageRate = 1.f - GetDamageResistance(DamageContext.DamageTypeTag);
	CarriesHealthData->CurrentHealth = CarriesHealthData->CurrentHealth - (DamageContext.Damage * DamageRate);
	
	// UKismetSystemLibrary::PrintString(Projectile,
	// 	FString::Printf(TEXT("ReceiveDamage CurrentHealth %f CurrentDamage %f DamageRate %f DamageType %s"),
	// 		CarriesHealthData->CurrentHealth,
	// 		DamageContext.Damage,
	// 		DamageRate,
	// 		*DamageContext.DamageTypeTag.ToString()));

	// 子弹生命值为0引爆子弹
	if (CarriesHealthData->CurrentHealth <= 0.f)
	{
		if (bCanReceiveDamage)
		{
			Projectile->InternalDetonate(EGrenadeDetonationType::Timer, DamageContext.DamageHitResult);
		}
	}
}

void UProjectileFragment_ReceiveDamage::OnProjectileExploded(
	ANeonProjectileBase* Projectile,
	const FVector& Location,
	const FRotator& Rotation,
	EGrenadeDetonationType DetonationType,
	const FHitResult& HitResult) const
{
	Super::OnProjectileExploded(Projectile, Location, Rotation, DetonationType, HitResult);
	ProjectileDataMap.Remove(Projectile);
}

float UProjectileFragment_ReceiveDamage::GetDamageResistance(FGameplayTag DamageType) const
{
	const FProjectile_ReceiveDamage_DamageResistanceConfig* DamageResistanceConfig = DamageResistanceConfigs.FindByPredicate(
		[DamageType](const FProjectile_ReceiveDamage_DamageResistanceConfig& Config)
		{
			return Config.DamageType == DamageType;
		});

	if (DamageResistanceConfig == nullptr)
	{
		return 0.f;
	}

	return DamageResistanceConfig->DamageResistance;
}

