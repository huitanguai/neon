// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ProjectileFragment.h"
#include "ProjectileFragment_Buff.generated.h"

struct FBuffConfig;
/**
 * 对击中的敌人施加Buff
 * TODO：对爆炸范围内的敌人施加buff，考虑复用DamageFragment的伤害检测。
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Buff : public UProjectileFragment
{
	GENERATED_BODY()

	virtual void OnProjectileBounce(ANeonProjectileBase* Projectile, const FHitResult& HitResult) const override;

protected:
	// 施加的buff列表
	UPROPERTY(EditDefaultsOnly, Category="Buff")
	TArray<FBuffConfig> BuffConfigs;

	// 只有命中这些ActorClass才会施加buff。 目前只有Character可以被施加buff。
	UPROPERTY(EditDefaultsOnly, Category="Buff")
	TArray<TSubclassOf<AActor>> AllowedActorClasses;
};
