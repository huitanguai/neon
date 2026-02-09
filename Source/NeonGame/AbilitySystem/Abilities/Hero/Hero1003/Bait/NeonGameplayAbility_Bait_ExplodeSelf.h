// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "BaitExplosionData.h"
#include "NeonGameplayAbility_Bait_ExplodeSelf.generated.h"

class UCurveFloat;

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_Bait_ExplodeSelf : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()

public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
	// 技能结束时销毁诱饵
	void OnGameplayAbilityEnd(UGameplayAbility* Ability);

	UFUNCTION(BlueprintCallable)
	bool IsDebugTrace() const { return bDebugTrace; }

#if WITH_EDITORONLY_DATA
	static FAutoConsoleCommand DebugTraceCommand;
	
	static void ToggleDebugTrace(const TArray<FString>& Args);
#endif

public:
	static bool bDebugTrace;
};
