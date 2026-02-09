// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/Fragments/Replicated/ReplicatedFragment_Health.h"

#include "Equipment/Projectile/NeonReplicatedProjectile.h"

void UReplicatedFragment_Health::OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const
{
	Super::OnProjectileLaunched(Projectile, LaunchParams);

	if (ANeonReplicatedProjectile* ReplicatedProjectile = Cast<ANeonReplicatedProjectile>(Projectile))
	{
		if (Projectile->HasAuthority())
		{
			ReplicatedProjectile->SetInitialHealth(MaxHealth);
		}
	}
}

void UReplicatedFragment_Health::OnProjectileReceiveDamage(ANeonProjectileBase* Projectile,
	const FNeonDamageContext& DamageContext) const
{
	ANeonReplicatedProjectile* ReplicatedProjectile = Cast<ANeonReplicatedProjectile>(Projectile);
	if (!ReplicatedProjectile || !Projectile->HasAuthority() || !bCanReceiveDamage)
	{
		return;
	}

	// 获取伤害抗性计算伤害比例
	const float DamageRate = 1.f - GetDamageResistance(DamageContext.DamageTypeTag);
	const float DamageAmount = DamageContext.Damage * DamageRate;

	ApplyDamageOnAuthority(Projectile, DamageAmount, DamageContext.DamageHitResult);
}

float UReplicatedFragment_Health::GetDamageResistance(FGameplayTag DamageType) const
{
	const FProjectile_ReplicatedDamageResistanceConfig* DamageResistanceConfig = DamageResistanceConfigs.FindByPredicate(
		[DamageType](const FProjectile_ReplicatedDamageResistanceConfig& Config)
		{
			return Config.DamageType == DamageType;
		});

	if (DamageResistanceConfig == nullptr)
	{
		return 0.f;
	}

	return DamageResistanceConfig->DamageResistance;
}

bool UReplicatedFragment_Health::ApplyDamageOnAuthority(ANeonProjectileBase* Projectile, float DamageAmount, const FHitResult& InHitResult)
{
	if (!Projectile->HasAuthority() || DamageAmount <= 0.f)
	{
		return false;
	}
	if (ANeonReplicatedProjectile* ReplicatedProjectile = Cast<ANeonReplicatedProjectile>(Projectile))
	{
		float CurrentHealth = ReplicatedProjectile->GetCurrentHealth();
		float NewHealth = CurrentHealth - DamageAmount;
		ReplicatedProjectile->SetCurrentHealth(FMath::Max(0.f,  NewHealth));
		MARK_PROPERTY_DIRTY_FROM_NAME(ANeonReplicatedProjectile, CurrentHealth, ReplicatedProjectile);

		if (NewHealth <= 0.f)
		{
			ReplicatedProjectile->InternalDetonate(EGrenadeDetonationType::Timer, InHitResult);
			return true;
		}
	}
	return false;
}
