// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_Interact.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Item/Ability/Interact/InteractAbilityAction/InteractAbilityActionDefinition.h"
#include "Item/Ability/Interact/InteractAbilityAction/InteractAbilityActions.h"
#include "Item/Ability/Interact/GameplayAbilityTargetData_Interact.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_Interact)



void UNeonGameplayAbility_Interact::ActionEndAbility()
{
	if (!CanActionEndAbility())
	{
		return;
	}
	K2_EndAbility();
}

void UNeonGameplayAbility_Interact::ActionCancelAbility()
{
	if (!CanActionEndAbility())
	{
		return;
	}
	K2_CancelAbility();
}

void UNeonGameplayAbility_Interact::ActionCancelAbilityLocally()
{
	if (!CanActionEndAbility(false))
	{
		return;
	}
	K2_EndAbilityLocally();
}

bool UNeonGameplayAbility_Interact::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonGameplayAbility_Interact::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);



	if (nullptr == TriggerEventData)
	{
		return;
	}
	if (!TriggerEventData->TargetData.IsValid(0))
	{
		return;
	}
	const FGameplayAbilityTargetData_Interact* InteractData = static_cast<const FGameplayAbilityTargetData_Interact*>(TriggerEventData->TargetData.Get(0));
	if (nullptr == InteractData)
	{
		return;
	}
	CurInteractType = InteractData->InteractType;
	CurConfigID = InteractData->ConfigID;
	CurInteractItemUID = InteractData->InteractItemUID;
	CurInteractID = InteractData->InteractID;

	if(MaxHoldTime > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(MaxHoldTimerHandle, this, &UNeonGameplayAbility_Interact::OnMaxHoldTimeReached, MaxHoldTime, false);
	}

	UInteractAbilityActionDefinition* InteractAbilityActionCDO = InteractAbilityActionDefinition->GetDefaultObject<UInteractAbilityActionDefinition>();
	TObjectPtr<UInteractAbilityActions> * ActionsPtr= InteractAbilityActionCDO->Actions.Find(CurInteractID);
	if (nullptr == ActionsPtr)
	{
		return;
	}

	if(!(*ActionsPtr)->CanStartActions(this, Handle, ActorInfo, ActivationInfo, TriggerEventData))
	{
		K2_CancelAbility();
		return;
	}

	(*ActionsPtr)->StartActions(this, Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_Interact::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	GetWorld()->GetTimerManager().ClearTimer(MaxHoldTimerHandle);
	if (nullptr == InteractAbilityActionDefinition)
	{
		return;
	}

	UInteractAbilityActionDefinition* InteractAbilityActionCDO = InteractAbilityActionDefinition->GetDefaultObject<UInteractAbilityActionDefinition>();
	TObjectPtr<UInteractAbilityActions>* ActionsPtr = InteractAbilityActionCDO->Actions.Find(CurInteractID);
	if (nullptr == ActionsPtr)
	{
		return;
	}

	(*ActionsPtr)->EndActions(this, Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	
	CurConfigID = -1;
	CurInteractItemUID = -1;
	CurInteractID = -1;
}

bool UNeonGameplayAbility_Interact::CanActionEndAbility(bool bReplicateEndAbility)
{
	if (nullptr == InteractAbilityActionDefinition)
	{
		return true;
	}

	UInteractAbilityActionDefinition* InteractAbilityActionCDO = InteractAbilityActionDefinition->GetDefaultObject<UInteractAbilityActionDefinition>();
	
	TObjectPtr<UInteractAbilityActions>* ActionsPtr = InteractAbilityActionCDO->Actions.Find(CurInteractID);
	if (nullptr == ActionsPtr)
	{
		return true;
	}
	return (*ActionsPtr)->CanEndActions(this, CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, bReplicateEndAbility, false);
}

void UNeonGameplayAbility_Interact::OnMaxHoldTimeReached()
{
	K2_EndAbility();
}

EInteractType UNeonGameplayAbility_Interact::GetCurInteractType()
{
	return CurInteractType;
}

int32 UNeonGameplayAbility_Interact::GetCurConfigID()
{
	return CurConfigID;
}

int32 UNeonGameplayAbility_Interact::GetCurInteractItemUID()
{
	return CurInteractItemUID;
}

int32 UNeonGameplayAbility_Interact::GetCurInteractID()
{
	return CurInteractID;
}

FGameplayAbilitySpecHandle UNeonGameplayAbility_Interact::GetCurrentAbilitySpecHandleAs()
{
	return GetCurrentAbilitySpecHandle();
}

