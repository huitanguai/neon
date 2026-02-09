// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/Fragments/ProjectileFragment_Sound.h"
#include "AkAudioEvent.h"
#include "AkGameplayStatics.h"
#include "Equipment/Projectile/NeonProjectileBase.h"


void UProjectileFragment_Sound::OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const
{
	Super::OnProjectileLaunched(Projectile, LaunchParams);
	TriggerSound(Projectile, EProjectileStateFlags::Launched);
}

void UProjectileFragment_Sound::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,
                                                     const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
	Super::OnProjectileExploded(Projectile, Location, Rotation, DetonationType, HitResult);
	TriggerSound(Projectile, EProjectileStateFlags::Exploded);
}

void UProjectileFragment_Sound::OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const
{
	Super::OnProjectileBounce(Projectile, HitResult);
	TriggerSound(Projectile, EProjectileStateFlags::Bounced);
}

void UProjectileFragment_Sound::TriggerSound(ANeonProjectileBase* Projectile, const EProjectileStateFlags State) const
{
	EProjectileStateFlags Mask = static_cast<EProjectileStateFlags>(StateFlagsToTriggerSound);
	if (EnumHasAnyFlags(Mask, State))
	{
		for (auto Event : AkEvents)
		{
			UAkGameplayStatics::PostEvent(Event.LoadSynchronous(), Projectile, 0, FOnAkPostEventCallback());
		}
	}
}
