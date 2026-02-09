// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "ProjectileFragment_UltBeacon.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UProjectileFragment_UltBeacon : public UProjectileFragment
{
	GENERATED_BODY()
	
public:
	virtual void OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const override;
	virtual void OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location, const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const override;
	
private:
	/** 生成预警标识实例 */
	void SpawnWarningSign(ANeonProjectileBase* Projectile) const;
	
	/** 发送大招发射事件 */
	void SendEmitEvent(ANeonProjectileBase* Projectile, FVector Location) const;
	
public:
	/** 预警标识实例 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TSubclassOf<AActor> WarningSignClass;
	
	/** 信标注册表ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	FDataRegistryId BeaconRegistryId;
	
	/** 投掷信标LaunchTag */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config", meta=(Categories="Event"))
	FGameplayTag BeaconLaunchEventTag;
};
