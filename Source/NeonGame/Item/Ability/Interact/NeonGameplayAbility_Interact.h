// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Item/NeonItemDefine.h"
#include "NeonGameplayAbility_Interact.generated.h"

class UObject;
class UInteractAbilityActionDefinition;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;


UCLASS(Abstract)
class NEONGAME_API UNeonGameplayAbility_Interact : public ULyraGameplayAbility
{
	GENERATED_BODY()

protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	bool CanActionEndAbility(bool bReplicateEndAbility = true);



public:

	UFUNCTION()
	void ActionEndAbility();

	UFUNCTION()
	void ActionCancelAbility();

	UFUNCTION()
	void ActionCancelAbilityLocally();

	UFUNCTION(BlueprintCallable)
	EInteractType GetCurInteractType();

	UFUNCTION(BlueprintCallable)
	int32 GetCurConfigID();

	UFUNCTION(BlueprintCallable)
	int32 GetCurInteractItemUID();

	UFUNCTION(BlueprintCallable)
	int32 GetCurInteractID();

	UFUNCTION(BlueprintCallable)
	FGameplayAbilitySpecHandle GetCurrentAbilitySpecHandleAs();

protected:
	UFUNCTION()
	void OnMaxHoldTimeReached();

	/// 技能的最大时间(-1表示没有时间限制)
	UPROPERTY(EditDefaultsOnly, Category = "Config")
	float MaxHoldTime = 10.f;

	/// 交互行为
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TSubclassOf<UInteractAbilityActionDefinition> InteractAbilityActionDefinition{ nullptr };

	FTimerHandle MaxHoldTimerHandle;

	TWeakObjectPtr<AActor> InstigatorActor{ nullptr };

	EInteractType CurInteractType{ EInteractType::InteractItem };

	int32 CurConfigID{ -1 };

	int64 CurInteractItemUID{ -1 };

	int32 CurInteractID{ -1 };
};
