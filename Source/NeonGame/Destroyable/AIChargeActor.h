// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "GameFramework/Actor.h"
#include "AIChargeActor.generated.h"

class ACharacter;

UCLASS()
class NEONGAME_API AAIChargeActor : public AActor , public INeonDamageHandlerInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AAIChargeActor();

	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;


	UFUNCTION(BlueprintImplementableEvent)
	void OnActorDestroyed();

	UFUNCTION(BlueprintCallable)
	void SetActorHealth(float Health) { ActorHealth = Health; }

	UFUNCTION(BlueprintCallable)
	float GetActorHealth() const { return ActorHealth; }
	
protected:


	UPROPERTY()
	float ActorHealth = 0.f;



	
	
	
};
