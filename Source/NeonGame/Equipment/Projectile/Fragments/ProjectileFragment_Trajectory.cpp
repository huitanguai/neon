// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/Fragments/ProjectileFragment_Trajectory.h"

#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Equipment/Projectile/NeonProjectileBase.h"



void UProjectileFragment_Trajectory::OnProjectileLaunched(ANeonProjectileBase* Projectile,
	const FProjectileLaunchParams& LaunchParams) const
{
#if WITH_EDITOR
	Super::OnProjectileLaunched(Projectile, LaunchParams);
	
	RecordTrajectoryPoint(Projectile);
	FTimerHandle& RecordTimerHandle = ProjectileTimerMap.FindOrAdd(Projectile);
	FTimerDelegate TimerDel;
	TimerDel.BindUObject(this, &ThisClass::RecordTrajectoryPoint, Projectile);
	if (bDrawOnServer && Projectile->GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		// 服务器定时记录位置
		Projectile->GetWorldTimerManager().SetTimer(RecordTimerHandle, TimerDel, RecordInterval, true);
	}
	else if (bDrawOnClient && Projectile->GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		// 客户端定时记录位置
		Projectile->GetWorldTimerManager().SetTimer(RecordTimerHandle, TimerDel, RecordInterval, true);
	}
#endif
}

void UProjectileFragment_Trajectory::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,
	const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
#if WITH_EDITOR
	Super::OnProjectileExploded(Projectile, Location, Rotation, DetonationType, HitResult);
	if (FTimerHandle* RecordTimerHandle = ProjectileTimerMap.Find(Projectile))
	{
		Projectile->GetWorldTimerManager().ClearTimer(*RecordTimerHandle);
		RecordTrajectoryPoint(Projectile);
		ProjectileTimerMap.Remove(Projectile);
	}
#endif
}

void UProjectileFragment_Trajectory::BeginDestroy()
{
	for (auto& Pair : ProjectileTimerMap)
	{
		if (Pair.Key.IsValid())
		{
			Pair.Key->GetWorldTimerManager().ClearTimer(Pair.Value);
		}
	}
	ProjectileTimerMap.Empty();
	Super::BeginDestroy();
}

void UProjectileFragment_Trajectory::RecordTrajectoryPoint(ANeonProjectileBase* Projectile) const
{
#if WITH_EDITOR
	FVector CurrentPos = Projectile->GetActorLocation();
	if (bDrawOnServer && Projectile->GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		DrawDebugSphere(Projectile->GetWorld(), CurrentPos, SphereRadius, 12, ServerColor, false, RecordDuration);
	}
	else if (bDrawOnClient && Projectile->GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		DrawDebugSphere(Projectile->GetWorld(), CurrentPos, SphereRadius, 12, ClientColor, false, RecordDuration);
	}
#endif
}
