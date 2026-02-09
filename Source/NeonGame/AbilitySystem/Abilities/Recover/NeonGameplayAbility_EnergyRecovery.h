// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/NeonGameplayAbility.h"
#include "Character/NeonCharacterDefines.h"
#include "NeonGameplayAbility_EnergyRecovery.generated.h"

class UObject;
class ULyraHealthComponent;
struct FFrame;
class FDelegateHandle;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;


UCLASS(Abstract)
class NEONGAME_API UNeonGameplayAbility_EnergyRecovery : public UNeonGameplayAbility
{
	GENERATED_BODY()


protected:
	virtual bool OnTick(float DeltaTime) override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

public:
	//精力恢复GameplayEffect
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	TSubclassOf<UGameplayEffect> EnergyRecoveryGameplayEffectClass{ nullptr };

	//能量数据表
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AbilityConfig")
	TObjectPtr<UCurveTable>	EnergyCurveTable{ nullptr };

	//疲劳能力
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	TSubclassOf<UGameplayAbility> FatigueAbilityClass{ nullptr };

	//阻止恢复的Tag
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	TArray<FGameplayTag> StopRecoverTags;

	//角色状态对应的消耗GE
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	TMap<ENeonCharacterState, TSubclassOf<UGameplayEffect>> CharacterStateCostEffect;
private:

	void RegisterEnergyChangedEvent();

	void UnRegisterEnergyChangedEvent();

	UFUNCTION()
	void OnEnergyChangedEvent(ULyraHealthComponent* HealthComponent, float OldValue, float NewValue, AActor* Instigator);

	UFUNCTION()
	void OnAffectTagChange(const FGameplayTag Tag, int32 IsAdd);

	UFUNCTION()
	void OnCharacterStateChangeEvent(ENeonCharacterState State, bool bValue);

	void StartRecoveryEnergy();

	void StopRecoveryEnergy();

	void StartFatigue();

	void EndFatigue();

	void StartEnergyRecoveryTick();

	void EndEnergyRecoveryTick();

	void DoSimulationEpHud(const FActiveGameplayEffectHandle & EffectHandle);

	void StopSimulationEpHud(const FActiveGameplayEffectHandle& EffectHandle);

	float GetAttributeGEModifiersValue(const FGameplayAttribute& Attribute, ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect);

	float GetGEExecutionsValue(ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect);

	bool HasTick{ false };

	bool HasRegister{ false };

	float NoCostStartRecoveryTime{ 1.f };

	float NoCostCume{ 0 };

	UPROPERTY()
	FActiveGameplayEffectHandle GE_Energy_Recovery_Handler{ INDEX_NONE };

	TArray<FDelegateHandle> TagHandles;

	UPROPERTY()
	TMap<ENeonCharacterState, FActiveGameplayEffectHandle> CharacterStateCostEffectHandle;
};

