// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGameplayAbility_ConditionalRelease.h"
#include "NeonGameplayAbility_Connect.generated.h"

class UXiaoYuAbilityConfig;
class UNeonScanComponent;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Connect : public UNeonGameplayAbility_ConditionalRelease
{
	GENERATED_BODY()
	
public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	virtual bool WantsTargetDataReplication() const override { return true; }
	// TODO 暂时用不到
	virtual void HandleServerTargetData(const FGameplayAbilityTargetDataHandle& InData, FGameplayTag ApplicationTag) override;
	virtual void OnTargetDataProcessed() override;
	virtual bool ValidateAbilityConfig();

	UNeonScanComponent* GetOrInitScanComponent();
protected:
	// 在服务器发射
	UFUNCTION(BlueprintCallable)
	void LaunchProjectiles(FGameplayTag ActivationTag, const TArray<AActor*>& Targets);
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UNeonScanComponent> ScanComponent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "AbilityConfig")
	TObjectPtr<UXiaoYuAbilityConfig> AbilityConfig;
};
