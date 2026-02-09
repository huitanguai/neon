// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/Hero/Hero1002/NeonGameplayAbility_ConditionalRelease.h"
#include "NeonGameplayAbility_CCCore.generated.h"

/**
 * Command Center Core Ability
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_CCCore : public UNeonGameplayAbility_ConditionalRelease
{
	GENERATED_BODY()

protected:
	virtual bool WantsTargetDataReplication() const override { return true; }
	virtual void HandleServerTargetData(const FGameplayAbilityTargetDataHandle& InData, FGameplayTag ApplicationTag) override;

	// 在客户端调用，同时会初始化客户端的ScanComponent TODO YK Implement in sub class
	UFUNCTION(BlueprintCallable)
	void SendAimHitLocationToServer();

	// TODO yk Implement in sub class·
	UFUNCTION(BlueprintImplementableEvent)
	void ServerHandleAimHit(FVector AimLocation);
	
};
