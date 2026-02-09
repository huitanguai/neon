// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "Item/Ability/Interact/InteractAbilityAction/InteractAbilityActionBase.h"
#include "TimerManager.h"
#include "InteractAbilityAction_BoxReadBar.generated.h"



class ULyraGameplayAbility;

struct FTimerHandle;
struct FGameplayEventData;
struct FGameplayAbilityActorInfo;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;

UCLASS(meta = (DisplayName = "宝箱读条"))
class NEONGAME_API UInteractAbilityAction_BoxReadBar : public UInteractAbilityActionBase
{
	GENERATED_BODY()
	
public:	

	virtual void StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual bool CanEndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;


protected:
	UFUNCTION()
	void OnReadBarTimeReached();

	bool IsReadBaring{ false };

	FTimerHandle ReadBarTimerHandle;
};
