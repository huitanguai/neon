// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_EquipItem.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "GameFramework/Controller.h"

UNeonGameplayAbility_EquipItem::UNeonGameplayAbility_EquipItem(const FObjectInitializer& ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

void UNeonGameplayAbility_EquipItem::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                     const FGameplayAbilityActorInfo* ActorInfo,
                                                     const FGameplayAbilityActivationInfo ActivationInfo,
                                                     const FGameplayEventData* TriggerEventData)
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

	const FNeonGameplayAbilityTargetData_EquipItem* EquipItemData = static_cast<const
		FNeonGameplayAbilityTargetData_EquipItem*>(TriggerEventData->TargetData.Get(0));
	if (nullptr == EquipItemData)
	{
		return;
	}

	if (EquipItemData->EquipmentBaseBarComponent)
	{
		EquipItemData->EquipmentBaseBarComponent -> SetActiveSlotIndexForEquip(EquipItemData->CurrentIndex);
	}
	else
	{
		auto Controller = GetControllerFromActorInfo();
		if (Controller)
		{
			auto QuickBar = Cast<ULyraQuickBarComponent>(
				Controller->GetComponentByClass(ULyraQuickBarComponent::StaticClass()));
			if (QuickBar)
			{
				QuickBar->SetActiveSlotIndexForEquip(EquipItemData->CurrentIndex);
			}
		}
	}

	
	K2_EndAbility();
}
