// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonSkillGABase_WithEquip.h"
#include "NeonSkillGABase_TargetMarking.generated.h"

class AGameplayAbilityWorldReticle;
class AGameplayAbilityTargetActor;
class UNeonAbilityTask_WaitTargetData_MultiMarkEmit;

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonSkillGABase_TargetMarking : public UNeonSkillGABase_WithEquip
{
	GENERATED_BODY()
	
public:
	UNeonSkillGABase_TargetMarking(const FObjectInitializer& Initializer = FObjectInitializer::Get());

	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	UFUNCTION()
	virtual void OnMarkTargetDataValid(const FGameplayAbilityTargetDataHandle& Data) { }
	
	UFUNCTION()
	virtual void OnMarkTargetDataCancelled(const FGameplayAbilityTargetDataHandle& Data);
	
	UFUNCTION()
	virtual void OnMarkTargetDataCompleted(const FGameplayAbilityTargetDataHandle& Data) { }
	
public:
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Mark")
	TSubclassOf<AGameplayAbilityTargetActor> TargetActorClass;
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Mark")
	TSubclassOf<AGameplayAbilityWorldReticle> ReticleActorClass;
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Mark")
	bool AutoMarkOnceWhenActive = true;
	
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Mark")
	bool AutoTriggerConfirmWhenInputPressed = true;
protected:
	/** 标记次数, 子类可通过配置或者从其他地方获取 */
	int32 MaxTargetCount = 1;
	
	UPROPERTY()
	TObjectPtr<UNeonAbilityTask_WaitTargetData_MultiMarkEmit> WaitTargetDataTask;
	
	UPROPERTY()
	TObjectPtr<AGameplayAbilityTargetActor> TargetActorInstance;
};
