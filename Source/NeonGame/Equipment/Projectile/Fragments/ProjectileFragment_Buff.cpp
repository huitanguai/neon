// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/Fragments/ProjectileFragment_Buff.h"

#include "Buff/NeonBuffManagerSubsystem.h"
#include "Engine/World.h"
#include "Equipment/Projectile/NeonProjectileBase.h"


void UProjectileFragment_Buff::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
	Super::OnProjectileBounce(Projectile, HitResult);

	// 上buff在服务器。
	if (Projectile->GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}

	if (BuffConfigs.Num() == 0)
	{
		return;
	}
	
	if (UNeonBuffManagerSubsystem* BuffManager = UNeonBuffManagerSubsystem::Get(Projectile))
	{
		auto Target = HitResult.GetActor();
		if (!Target) return;
		
		for (auto& BuffConfig : BuffConfigs)
		{
			FBuffContext BuffContext;
			// GetOwner() could be nullptr
			BuffManager->AddBuff(Target, BuffConfig, BuffContext, Projectile->GetOwner());
		}
	}
}
