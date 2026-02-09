// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment.h"
#include "ProjectileFragment_Trajectory.generated.h"

/**
 * 用来Debug 手雷服务器和客户端的轨迹差异
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Trajectory : public UProjectileFragment
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, Category="Trajectory")
	float RecordInterval = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category="Trajectory")
	float RecordDuration = 3.f;

	UPROPERTY(EditDefaultsOnly, Category="Trajectory")
	bool bDrawOnServer = false;

	UPROPERTY(EditDefaultsOnly, Category="Trajectory")
	bool bDrawOnClient = true;
	
	UPROPERTY(EditDefaultsOnly, Category="Trajectory")
	FColor ClientColor = FColor::Yellow;
	
	UPROPERTY(EditDefaultsOnly, Category="Trajectory")
	FColor ServerColor = FColor::Red;

	UPROPERTY(EditDefaultsOnly, Category="Trajectory")
	float SphereRadius = 20.f;


public:
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const;
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;

	virtual void BeginDestroy() override;
protected:
	void RecordTrajectoryPoint(ANeonProjectileBase* Projectile) const;

private:
	mutable TMap<TWeakObjectPtr<ANeonProjectileBase>, FTimerHandle> ProjectileTimerMap;
};
