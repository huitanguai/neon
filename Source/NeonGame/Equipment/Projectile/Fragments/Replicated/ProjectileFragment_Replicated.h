// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment.h"
#include "ProjectileFragment_Replicated.generated.h"

/**
 * 拥有这个Fragment的手雷，就会走同步流程
 */
UCLASS()
class NEONGAME_API UProjectileFragment_Replicated : public UProjectileFragment
{
	GENERATED_BODY()
	
public:
	// 当投掷物收到伤害
	virtual void OnProjectileReceiveDamage(ANeonProjectileBase* Projectile, const FNeonDamageContext& DamageContext) const {};

	
};
