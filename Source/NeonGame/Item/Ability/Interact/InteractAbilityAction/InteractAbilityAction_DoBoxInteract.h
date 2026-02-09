// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "Item/Ability/Interact/InteractAbilityAction/InteractAbilityActionBase.h"
#include "InteractAbilityAction_DoBoxInteract.generated.h"



class ULyraGameplayAbility;

struct FGameplayEventData;
struct FGameplayAbilityActorInfo;
struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpecHandle;

UCLASS(meta = (DisplayName = "宝箱交互结算"))
class NEONGAME_API UInteractAbilityAction_DoBoxInteract : public UInteractAbilityActionBase
{
	GENERATED_BODY()
	
public:	

	virtual void StartAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAction(ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle &Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo &ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	// ture表示只执行开始行为, false表示可能执行开始行为也可能执行结束行为
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Config)
	bool IsOnlyStartAction{ true };

	bool HasDoInteract{ false };
};
