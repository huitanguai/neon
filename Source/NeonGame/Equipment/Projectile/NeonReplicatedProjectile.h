// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "NeonReplicatedProjectile.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API ANeonReplicatedProjectile : public ANeonProjectileBase, public INeonDamageHandlerInterface
{
	GENERATED_BODY()
	
public:
	ANeonReplicatedProjectile();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetInitialHealth(float InMaxHealth);
		
	//~ Begin IProjectileBehaviorInterface
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;
	//~ End  IProjectileBehaviorInterface

	UFUNCTION(NetMulticast, Reliable)
	void MulticastInitProjectile(const FProjectileLaunchParams& LaunchParams);

	virtual void RecycleProjectile() override;

protected:
	UFUNCTION()
	void OnRep_CurrentHealth();

private:
	UPROPERTY(EditDefaultsOnly, Replicated)
	float MaxHealth = 100.f;

	UPROPERTY(ReplicatedUsing=OnRep_CurrentHealth)
	float CurrentHealth = 100.f;

	
public:
	FORCEINLINE float GetCurrentHealth() const { return CurrentHealth; }
	FORCEINLINE void SetCurrentHealth(const float InCurrentHealth) { CurrentHealth = InCurrentHealth; }
	FORCEINLINE float GetMaxHealth() const { return MaxHealth; }

};
