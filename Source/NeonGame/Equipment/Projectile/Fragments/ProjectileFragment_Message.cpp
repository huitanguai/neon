// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/Fragments/ProjectileFragment_Message.h"

#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/PlayerController.h"


void UProjectileFragment_Message::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,
                                                       const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
	Super::OnProjectileExploded(Projectile, Location, Rotation, DetonationType, HitResult);
	TryBroadcastMessage(Projectile, EProjectileStateFlags::Exploded, HitResult);
}

void UProjectileFragment_Message::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
	Super::OnProjectileBounce(Projectile, HitResult);
	TryBroadcastMessage(Projectile, EProjectileStateFlags::Bounced, HitResult);
}

void UProjectileFragment_Message::TryBroadcastMessage(ANeonProjectileBase* Projectile, const EProjectileStateFlags State,
	const FHitResult& HitResult) const
{
	EProjectileStateFlags Mask = static_cast<EProjectileStateFlags>(StateFlagsToBroadcast);
	if (EnumHasAnyFlags(Mask, State))
	{
		bool bServer = Projectile->GetNetMode() <= NM_DedicatedServer && bBroadcastServer;
		bool bClient = Projectile->GetNetMode() > NM_DedicatedServer && bBroadcastClients;
		bool bOwner = bBroadcastOwner && Projectile->GetInstigatorController() != nullptr && Projectile->GetInstigatorController()->IsLocalController();

		// 不要发送额外数据！！
		if (bServer || bClient || bOwner)
		{
			if (ProjectileMessageTag.IsValid())
			{
				if (APlayerController* PC = Cast<APlayerController>(Projectile->GetInstigatorController()))
				{
					FNeonProjectileMessage Payload(Projectile, State, HitResult, PC);
					UGameplayMessageSubsystem::Get(Projectile).BroadcastMessage(ProjectileMessageTag, Payload);
				}
			}
		}
	}
}
