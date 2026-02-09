// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1004/NeonBarrier.h"

#include "Components/SkeletalMeshComponent.h"


ANeonBarrier::ANeonBarrier()
{
	PrimaryActorTick.bCanEverTick = true;

	CurHP = MaxHP;
	/*RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultsRootSceneComponent"));
	SKMComponent = CreateDefaultSubobject<USkeletalMeshComponent>("SkeletalMeshComponent");
	if (SKMComponent)
	{
		SKMComponent->SetupAttachment(RootComponent);
		SKMComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}*/
}

FNeonDamageResult ANeonBarrier::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult Result;
	if (!HasAuthority())
		return Result;

	float Damage = DamageContext.Damage;
	if (CurHP - Damage < 0)
	{
		OnServerDestroyed();
		// TODO Effects

		Result.ActualDamage = CurHP - Damage;
		CurHP = 0;
	}
	else
	{
		CurHP -= Damage;
		Result.ActualDamage = Damage;
	}
	return Result;
}

bool ANeonBarrier::IsAlive() const
{
	return CurHP <= 0.f;
}
