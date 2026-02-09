// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGuidedMissile.h"

ANeonGuidedMissile::ANeonGuidedMissile(const FObjectInitializer& ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;

	ProjectileMovement = CreateDefaultSubobject<UNeonProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->PrimaryComponentTick.bStartWithTickEnabled = true;
}

void ANeonGuidedMissile::PostNetReceiveVelocity(const FVector& NewVelocity)
{
	if (ProjectileMovement)
	{
		ProjectileMovement->Velocity = NewVelocity;
	}
}
