// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "NeonGameplayAbility_WeakReveal.generated.h"

struct FNeonAbilityNetEvent;
class ULyraEquipmentInstance;
class UXiaoYuAbilityConfig;
/**
 * 当被动CD时，拦截判断
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_WeakReveal : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	TObjectPtr<UXiaoYuAbilityConfig> AbilityConfig;

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
protected:
	void LaunchProjectiles(FGameplayTag ActivationTag, const FHitResult& Hit);

	UFUNCTION()
	void OnDamageAppliedCallback(AActor* Target, const FNeonDamageContext& DamageContext, const FNeonDamageResult& DamageResult);

	UFUNCTION()
	void OnBulletJumpCallback(ALyraCharacter* FireCharacter, ULyraEquipmentInstance* WeaponEquipmentInstanceInstance, FHitResult& HitResult);

	UFUNCTION()
	void OnAbilityNetEventCallback(const FNeonAbilityNetEvent& EventData);

	void SendEventToClient();

private:
	
};


