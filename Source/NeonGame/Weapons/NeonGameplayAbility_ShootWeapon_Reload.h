// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility_ShootWeapon.h"
#include "NeonGameplayAbility_ShootWeapon_Reload.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_ShootWeapon_Reload : public UNeonGameplayAbility_ShootWeapon
{
	GENERATED_BODY()
protected:
	FTimerHandle LockMovementTimerHandle;
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual bool DoesAbilitySatisfyTagRequirements(const UAbilitySystemComponent& AbilitySystemComponent, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
public:
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void ServerCallClientReloadOver() const;

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable,BlueprintPure)
	float GetReloadTime();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable,BlueprintPure)
	UAnimMontage* GetReloadMontage();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable,BlueprintPure)
	float GetReloadMagInTime();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable,BlueprintPure)
	float GetReloadMontageRate();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void StopGunAllMontage();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void StopReloadSound();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void StopReloadMontage();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void ServerReloadBulletIntoMagazine();
	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void AIReloadBulletIntoMagazine();
	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void StartCharacterMovment();
	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void StopCharacterMovment();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	bool CheckCanActivateAbility(bool& bNoSpareAmmo,bool& bMagazineFull) const;
};
