// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "NeonGameplayAbility_P_TurretSparePart.generated.h"

class UGameplayEffect;


USTRUCT(BlueprintType)
struct FSparePartLevelItem
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 SparePartNum = 0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float BoostMultiplier = 1.f;

	bool operator<(const FSparePartLevelItem& Other) const
	{
		return SparePartNum < Other.SparePartNum;
	}
};


/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonGameplayAbility_P_TurretSparePart : public UNeonSkillGameplayAbilityBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly,EditAnywhere)
	TSubclassOf<UGameplayEffect> SparePartGEClass;

protected:
	
public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

public:
	// UFUNCTION(BlueprintCallable)
	// void Apply
};
