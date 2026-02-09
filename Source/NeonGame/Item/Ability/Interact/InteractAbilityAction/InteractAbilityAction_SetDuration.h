// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "Item/Ability/Interact/InteractAbilityAction/InteractAbilityActionBase.h"
#include "TimerManager.h"
#include "InteractAbilityAction_SetDuration.generated.h"



class ULyraGameplayAbility;

struct FTimerHandle;
struct FGameplayEventData;
struct FGameplayAbilityActorInfo;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;

UCLASS(meta = (DisplayName = "设置行为层能力持续时间"))
class NEONGAME_API UInteractAbilityAction_SetDuration : public UInteractAbilityActionBase
{
	GENERATED_BODY()
	
public:	

	virtual void StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual bool CanEndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Config, meta = (DisplayName = "持续时间"))
	float Duration = 1.f;
protected:
	UFUNCTION()
	void OnTimeReached();

	bool IsCanEnd{ true };

	FTimerHandle TimerHandle;
};
