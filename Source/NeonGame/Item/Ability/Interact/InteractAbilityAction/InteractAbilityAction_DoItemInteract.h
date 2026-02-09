// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "Item/Ability/Interact/InteractAbilityAction/InteractAbilityActionBase.h"
#include "InteractAbilityAction_DoItemInteract.generated.h"



class ULyraGameplayAbility;

struct FGameplayEventData;
struct FGameplayAbilityActorInfo;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;

UCLASS(meta = (DisplayName = "道具物件结算"))
class NEONGAME_API UInteractAbilityAction_DoItemInteract : public UInteractAbilityActionBase
{
	GENERATED_BODY()
	
public:	

	virtual void StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};
