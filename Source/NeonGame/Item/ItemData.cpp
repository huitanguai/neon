// Copyright Epic Games, Inc. All Rights Reserved.

#include "ItemData.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_UseItem.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Item/NeonBackpackComponent.h"
#include "Player/LyraPlayerState.h"
#include "Player/LyraPlayerController.h"
#include "Character/LyraCharacter.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/InventoryFragment_SetStats.h"
#include "Inventory/InventoryFragment_EquippableItem.h"
#include "Inventory/InventoryFragment_AbilitySet.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

int32 FItemData::GetItemStatByTag(FGameplayTag Tag) const
{
	TSubclassOf<ULyraInventoryItemDefinition> InventoryItemDefinitionClass = GetInventoryItemDefinitionClass();
	if (nullptr != InventoryItemDefinitionClass)
	{
		return GetDefItemStatByTag(Tag);
	}

	if (const int32* StatPtr = InitialItemStats.Find(Tag))
	{
		return *StatPtr;
	}
	return 0;
}

int32 FItemData::GetDefItemStatByTag(FGameplayTag Tag) const
{
	TSubclassOf<ULyraInventoryItemDefinition> InventoryItemDefinitionClass = GetInventoryItemDefinitionClass();
	if (nullptr == InventoryItemDefinitionClass)
	{
		return 0;
	}
	if (ULyraInventoryItemDefinition* ItemCDO = InventoryItemDefinitionClass->GetDefaultObject<ULyraInventoryItemDefinition>())
	{
		if (const UInventoryFragment_SetStats* ItemStatsFragment = Cast<UInventoryFragment_SetStats>(ItemCDO->FindFragmentByClass(UInventoryFragment_SetStats::StaticClass())))
		{
			return ItemStatsFragment->GetItemStatByTag(Tag);
		}
	}
	return 0;
}

void FItemData::OnItemInstanceCreated(ULyraInventoryItemInstance* Instance) const
{
	if (TSubclassOf<ULyraInventoryItemDefinition> InventoryItemDefinitionClass = GetInventoryItemDefinitionClass())
	{
		Instance -> SetItemDef(InventoryItemDefinitionClass);
		OnDefItemInstanceCreated(Instance);
	}

	for (const auto& KVP : InitialItemStats)
	{
		Instance->AddStatTagStack(KVP.Key, KVP.Value);
	}
}

void FItemData::OnDefItemInstanceCreated(ULyraInventoryItemInstance* Instance) const
{
	TSubclassOf<ULyraInventoryItemDefinition> InventoryItemDefinitionClass = GetInventoryItemDefinitionClass();
	if (nullptr == InventoryItemDefinitionClass)
	{
		return;
	}
	for (ULyraInventoryItemFragment* Fragment : GetDefault<ULyraInventoryItemDefinition>(InventoryItemDefinitionClass)->Fragments)
	{
		if (Fragment != nullptr)
		{
			Fragment->OnInstanceCreated(Instance);
		}
	}
}

TSubclassOf<ULyraEquipmentInstance> FItemData::GetInstanceType() const
{
	TSubclassOf<ULyraInventoryItemDefinition> InventoryItemDefinitionClass = GetInventoryItemDefinitionClass();
	if (nullptr == InventoryItemDefinitionClass)
	{
		return nullptr;
	}

	const UInventoryFragment_EquippableItem* EquipmentFragment = Cast<UInventoryFragment_EquippableItem>(GetDefault<ULyraInventoryItemDefinition>(InventoryItemDefinitionClass)->FindFragmentByClass(UInventoryFragment_EquippableItem::StaticClass()));
	if (EquipmentFragment && EquipmentFragment->EquipmentDefinition)
	{
		const ULyraEquipmentDefinition* EquipmentCDO = GetDefault<ULyraEquipmentDefinition>(EquipmentFragment->EquipmentDefinition);
		if (EquipmentCDO)
		{
			return EquipmentCDO->InstanceType;
		}
	}

	return nullptr;
}

bool FItemData::HasStatTag(FGameplayTag Tag) const
{
	if (Tag.IsValid())
	{
		TSubclassOf<ULyraInventoryItemDefinition> InventoryItemDefinitionClass = GetInventoryItemDefinitionClass();
		if (nullptr == InventoryItemDefinitionClass)
		{
			return GetDefItemStatByTag(Tag) > 0;
		}
		else
		{
			return InitialItemStats.Contains(Tag);
		}
	}
	
	return false;
}

TSubclassOf<ULyraInventoryItemDefinition> FItemData::GetInventoryItemDefinitionClass() const
{
	if (InventoryItemDefinition.IsNull())
	{
		return nullptr;
	}
	TSubclassOf<ULyraInventoryItemDefinition> SyncClass = InventoryItemDefinition.LoadSynchronous();
	if (nullptr == SyncClass)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("FItemData::GetInventoryItemDefinitionClass SyncClass is null SoftPath is %s"), *InventoryItemDefinition.ToString());
		return nullptr;
	}
	return SyncClass;
}

void FItemData::GiveToAbilitySystem(ULyraAbilitySystemComponent* LyraASC, FLyraAbilitySet_GrantedHandles* OutGrantedHandles, UObject* SourceObject) const
{
	TSubclassOf<ULyraInventoryItemDefinition> InventoryItemDefinitionClass = GetInventoryItemDefinitionClass();
	if (nullptr == InventoryItemDefinitionClass)
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("FItemData::GiveToAbilitySystem InventoryItemDefinition Is NULL:ItemID is %d"), ItemID);
		return;
	}

	const UInventoryFragment_AbilitySet* AbilitySetInfo = Cast<UInventoryFragment_AbilitySet>(GetDefault<ULyraInventoryItemDefinition>(InventoryItemDefinitionClass)->FindFragmentByClass(UInventoryFragment_AbilitySet::StaticClass()));
	if(!IsValid(AbilitySetInfo))
	{
		NEON_UE_LOG(nullptr, LogNeonItem, Warning, TEXT("FItemData::GiveToAbilitySystem UInventoryFragment_AbilitySet Is NULL:ItemID is %d"), ItemID);
		return;
	}
	for (const TObjectPtr<const ULyraAbilitySet>& AbilitySet : AbilitySetInfo->AbilitySetsToGrant)
	{
		AbilitySet->GiveToAbilitySystem(LyraASC, OutGrantedHandles, SourceObject);
	}
}
