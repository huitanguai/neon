// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonSkillGABase_UltMarkEmit.h"
#include "Weapons/NeonWeaponDefine.h"
#include "NeonSkillGABase_UltThrowBeacon.generated.h"

class UAbilityTask_WaitGameplayEvent;
class UNeonThrowBeaconDataAsset;
class UNeonProjectileComponent;
class UNeonAbilityTask_PlayMontageWaitForEvent;
class UChooserTable;

/**
 * 投掷信标类大招 Throw基类
 */
UCLASS()
class NEONGAME_API UNeonSkillGABase_UltThrowBeacon : public UNeonSkillGABase_WithEquip
{
	GENERATED_BODY()
	
public:
	UNeonSkillGABase_UltThrowBeacon(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void WaitInputReleaseCallBack(float TimeHeld) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
public:
	/** 再次按Z收起核弹信标时需要结束GA */
	UFUNCTION()
	void OnThrowBeaconCancelled(FGameplayEventData Payload);
	
	UFUNCTION()
	void OnPreThrowCompleted(FGameplayTag EventTag, FGameplayEventData EventData);
	
	UFUNCTION()
	void OnPreThrowInterrupted(FGameplayTag EventTag, FGameplayEventData EventData);
	
	UFUNCTION()
	void OnThrowMontageEnded(FGameplayTag EventTag, FGameplayEventData EventData);
	
	UFUNCTION()
	void OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData);
	
private:
	FNeonWeaponMontageInFilter ConstructFilter(ENeonWeaponMontageState MontageState);
	UAnimMontage* GetMontageByMontageStateFromCHT(ENeonWeaponMontageState MontageState);
	UNeonProjectileComponent* GetNeonProjectileComponent(const FGameplayAbilityActorInfo* ActorInfo) const;
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Config")
	TObjectPtr<UNeonThrowBeaconDataAsset> ThrowBeaconDataAsset;
	
	UPROPERTY(EditDefaultsOnly, Category = "Config")
	FDataRegistryId GrenadeDataID;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UChooserTable> Cht_StateMontage;
	
private:
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> WaitCancelEventTask;
	
	UPROPERTY()
	TObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> PreThrowTask;
	
	UPROPERTY()
	TObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> ThrowHoldTask;
	
	UPROPERTY()
	TObjectPtr<UNeonAbilityTask_PlayMontageWaitForEvent> ThrowTask;
};
