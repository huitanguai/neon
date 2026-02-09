// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Item/NeonGameplayAbility_UseItem.h"
#include "Character/NeonCharacterDefines.h"
#include "NeonGameplayAbility_ItemQuickRecover.generated.h"

class UObject;
class ULyraHealthComponent;
struct FFrame;
class FDelegateHandle;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;


UCLASS()
class NEONGAME_API UNeonGameplayAbility_ItemQuickRecover : public UNeonGameplayAbility_UseItem
{
	GENERATED_BODY()


protected:
	virtual bool OnTick(float DeltaTime) override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION()
	void OnMaxHoldTimeReached();

	UFUNCTION()
	void OnMontageEnded(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData);
public:
	//血量恢复GameplayEffect
	UPROPERTY(EditAnywhere, Category = "AbilityConfig")
	TMap<int32, TSubclassOf<UGameplayEffect>> HealRecoverEffectMap;

	//精力恢复GameplayEffect
	UPROPERTY(EditAnywhere, Category = "AbilityConfig")
	TMap <int32, TSubclassOf<UGameplayEffect>> EnergyRecoverEffectMap;

	//特效药GameplayEffect
	UPROPERTY(EditAnywhere, Category = "AbilityConfig")
	TMap <int32, TSubclassOf<UGameplayEffect>> SpecificDrugEffectMap;

	//血量恢复蒙太奇动作
	UPROPERTY(EditAnywhere, Category = "AbilityConfig")
	TObjectPtr<UAnimMontage> HealRecoverMontage{ nullptr };

	//血量恢复蒙太奇动作动作通知
	UPROPERTY(EditAnywhere, Category = "AbilityConfig")
	FGameplayTag HealRecoverMontageEventTag;

	UPROPERTY(EditDefaultsOnly, Category = "AbilityConfig")
	float MaxHoldTime = 1.f;

	FTimerHandle MaxHoldTimerHandle;

private:

	void DoAddGameplayEffect();

	void PlayAnim();

	void DelayEnd();

	void DoSimulationHpHud();

	float GetAttributeGEModifiersValue(const FGameplayAttribute& Attribute, ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect);

	float GetGEExecutionsValue(ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect);

	void DoSimulationEpHud();

	bool bIsPlayeAnim{ false };

	UPROPERTY()
	FActiveGameplayEffectHandle GE_Energy_Recovery_Handler{ INDEX_NONE };

	UPROPERTY()
	FActiveGameplayEffectHandle GE_Heal_Recovery_Handler{ INDEX_NONE };
};

