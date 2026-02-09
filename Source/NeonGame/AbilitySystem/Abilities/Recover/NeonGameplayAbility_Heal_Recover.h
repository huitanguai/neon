// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Item/NeonGameplayAbility_UseItem.h"
#include "Character/NeonCharacterDefines.h"
#include "NeonGameplayAbility_Heal_Recover.generated.h"

class UObject;
class ULyraHealthComponent;
struct FFrame;
class FDelegateHandle;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;


UCLASS(Abstract)
class NEONGAME_API UNeonGameplayAbility_Heal_Recover : public UNeonGameplayAbility_UseItem
{
	GENERATED_BODY()


protected:
	virtual bool OnTick(float DeltaTime) override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

public:
	//血量恢复GameplayEffect
	UPROPERTY(EditAnywhere, Category = "AbilityConfig")
	TSubclassOf<UGameplayEffect> HealRecoverEffect{ nullptr };

	//精力恢复GameplayEffect
	UPROPERTY(EditAnywhere, Category = "AbilityConfig")
	TSubclassOf<UGameplayEffect> EnergyRecoverEffect{ nullptr };

	//血量恢复蒙太奇动作
	UPROPERTY(EditAnywhere, Category = "AbilityConfig")
	TObjectPtr<UAnimMontage> HealRecoverMontage{ nullptr };

private:

	void PlayAnim();

	void DelayEnd();

	void DoSimulationHpHud();

	float GetAttributeGEModifiersValue(const FGameplayAttribute& Attribute, ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect);

	float GetGEExecutionsValue(ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect);

	void DoSimulationEpHud();

	UPROPERTY()
	FActiveGameplayEffectHandle GE_Energy_Recovery_Handler{ INDEX_NONE };

	UPROPERTY()
	FActiveGameplayEffectHandle GE_Heal_Recovery_Handler{ INDEX_NONE };
};

