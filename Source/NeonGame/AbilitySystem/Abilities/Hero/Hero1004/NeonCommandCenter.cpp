// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1004/NeonCommandCenter.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"


ANeonCommandCenter::ANeonCommandCenter()
{
	PrimaryActorTick.bCanEverTick = true;
	
	MaxHP = 400.f;
	CurHP = MaxHP;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultsRootSceneComponent"));
	SKMComponent = CreateDefaultSubobject<USkeletalMeshComponent>("SkeletalMeshComponent");
	if (SKMComponent)
	{
		SKMComponent->SetupAttachment(RootComponent);
		SKMComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}

void ANeonCommandCenter::BeginPlay()
{
	Super::BeginPlay();
	SetActorTickEnabled(false);
}

void ANeonCommandCenter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

FNeonDamageResult ANeonCommandCenter::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult Result;
	if (!HasAuthority())
		return Result;

	float Damage = DamageContext.Damage;
	if (CurHP - Damage < 0)
	{
		OnServerDestroyed();
		// TODO Effects
		/*FVector Center, Extents;
		GetActorBounds(false, Center, Extents);
		const FHitResult& Hit = DamageContext.DamageHitResult;*/
		
		// SetLifeSpan(TimeToDestroy);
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

bool ANeonCommandCenter::IsAlive() const
{
	return IsAliveAS();
}

