// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment.h"
#include "ProjectileFragment_Sound.generated.h"

class UAkAudioEvent;

/**
 * 
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Sound : public UProjectileFragment
{
	GENERATED_BODY()
	
public:
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const override;
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;
	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;
	
protected:
	// 要监听并广播的状态 Flags
	UPROPERTY(EditDefaultsOnly, meta = (Bitmask, BitmaskEnum="/Script/NeonGame.EProjectileStateFlags"))
	int32 StateFlagsToTriggerSound = 0;

	UPROPERTY(EditDefaultsOnly)
	TArray<TSoftObjectPtr<UAkAudioEvent>> AkEvents;

	void TriggerSound(ANeonProjectileBase* Projectile, const EProjectileStateFlags State) const;
};
