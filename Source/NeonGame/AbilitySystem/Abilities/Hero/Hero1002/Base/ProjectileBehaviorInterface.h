// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "ProjectileBehaviorInterface.generated.h"

struct FHitResult;

UINTERFACE(MinimalAPI)
class UProjectileBehaviorInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class NEONGAME_API IProjectileBehaviorInterface
{
	GENERATED_BODY()

public:
	// Auto called in behavior projectile base
	virtual void OnProjectileSpawned() {}
	virtual void OnProjectileDestroyed() {}

	// Not yet called
	virtual void OnProjectileTick(float DeltaTime) {}
	
	virtual void TriggerBehavior() {}

	// Empty Contract
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void HandleProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	                         UPrimitiveComponent* OtherComp, const FHitResult& Hit,
	                         int32 HitCount, const FTransform& AdditionalTransform);
	
};
