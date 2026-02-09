// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraQuickBarComponent.h"

#include "Equipment/LyraEquipmentDefinition.h"
#include "Equipment/LyraEquipmentInstance.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Inventory/InventoryFragment_EquippableItem.h"
#include "NativeGameplayTags.h"
#include "TimerManager.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Weapons/NeonEquipmentShowActor.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Weapons/NeonWeaponStateComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraQuickBarComponent)

class FLifetimeProperty;
class ULyraEquipmentDefinition;

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Lyra_QuickBar_Message_SlotsChanged, "Lyra.QuickBar.Message.SlotsChanged");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Lyra_QuickBar_Message_ActiveIndexChanged, "Lyra.QuickBar.Message.ActiveIndexChanged");

ULyraQuickBarComponent::ULyraQuickBarComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
}

void ULyraQuickBarComponent::OnRepSlotsInner()
{
	Super::OnRepSlotsInner();
	// FLyraQuickBarSlotsChangedMessage Message;
	// Message.Owner = GetOwner();
	// Message.Slots = Slots;
	//
	// UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(this);
	// MessageSystem.BroadcastMessage(TAG_Lyra_QuickBar_Message_SlotsChanged, Message);
}

// void ULyraQuickBarComponent::OnRepActiveSlotInner()
// {
// 	Super::OnRepActiveSlotInner();
// 	FLyraQuickBarActiveIndexChangedMessage Message;
// 	Message.Owner = GetOwner();
// 	Message.ActiveIndex = ActiveSlotIndex;
//
// 	UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(this);
// 	MessageSystem.BroadcastMessage(TAG_Lyra_QuickBar_Message_ActiveIndexChanged, Message);
// }

void ULyraQuickBarComponent::SetActiveSlotIndexForEquipInner(int32 Index,bool bForceChangeOldToBack)
{
	if (Slots.IsValidIndex(2) && (ActiveSlotIndex == Index) && ActiveSlotIndex != 2)
	{
		SetActiveSlotIndexForEquipInner(2);
	}
	else if (Slots.IsValidIndex(Index) && (ActiveSlotIndex != Index))
	{
		if (ULyraEquipmentManagerComponent* EquipmentManager = FindEquipmentManager())
		{
			ULyraEquipmentInstance* EquipInstance = EquipmentManager->GetBarEquipmentIntance(
				this,Index);
			if (EquipInstance)
			{
				EquipmentManager->Client_PushEquipment(
					ENeonEquipmentStackID::MainHand,
					ENeonEquipmentStackSource::QuickBar,
					this, Index, Slots[Index],
					EquipInstance,bForceChangeOldToBack);
			}
		}
	}
	Super::SetActiveSlotIndexForEquipInner(Index,bForceChangeOldToBack);
}

void ULyraQuickBarComponent::WhenAddItemToSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item)
{
	Super::WhenAddItemToSlot(SlotIndex, Item);
}

void ULyraQuickBarComponent::CycleActiveSlotBackward()
{
	int32 OldIndex = ActiveSlotIndex;
	int32 NewIndex = OldIndex == 0 ? 1 : 0;
	TryActivateEquipAbility(NewIndex);
}

void ULyraQuickBarComponent::CycleActiveSlotForward()
{
	int32 OldIndex = ActiveSlotIndex;
	int32 NewIndex = OldIndex == 0 ? 1 : 0;
	TryActivateEquipAbility(NewIndex);
}

void ULyraQuickBarComponent::BeginPlay()
{
	NumSlots = 3;
	Super::BeginPlay();
}

void ULyraQuickBarComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}
