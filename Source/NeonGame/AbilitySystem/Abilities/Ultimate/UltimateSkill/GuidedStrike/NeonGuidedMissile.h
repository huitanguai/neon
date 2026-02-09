// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/UltimateLaunchInstanceBase.h"
#include "Equipment/Projectile/NeonProjectileMovementComponent.h"
#include "GameFramework/Actor.h"
#include "NeonGuidedMissile.generated.h"

UCLASS()
class NEONGAME_API ANeonGuidedMissile : public AUltimateLaunchInstanceBase
{
	GENERATED_BODY()

public:
	ANeonGuidedMissile(const FObjectInitializer& ObjectInitializer);

public:
	virtual void PostNetReceiveVelocity(const FVector& NewVelocity) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UNeonProjectileMovementComponent> ProjectileMovement;
};
