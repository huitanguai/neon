// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonAbilityCost_ItemQuick.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Item/NeonItemDefine.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
#include "Character/LyraCharacter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonAbilityCost_ItemQuick)

UNeonAbilityCost_ItemQuick::UNeonAbilityCost_ItemQuick()
{
	Quantity.SetValue(1.0f);
}

bool UNeonAbilityCost_ItemQuick::CheckCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	if (CvarnUnlimitSkillItemCost.GetValueOnGameThread() > 0)
	{
		return true;
	}
#endif
	UWorld* World = GetWorld();
	if (!IsValid(World)) return false;
	double Curtime = World->GetTimeSeconds();
	if (Curtime - LastCostTime < ItemCostCoolDown) return false;
	if (ALyraCharacter* LC = Ability->GetLyraCharacterFromActorInfo())
	{
		if (ULyraInventoryManagerComponent* InventoryComponent = LC->GetInventoryManagerComponent())
		{
			const int32 AbilityLevel = Ability->GetAbilityLevel(Handle, ActorInfo);

			const float NumItemsToConsumeReal = Quantity.GetValueAtLevel(AbilityLevel);
			const int32 NumItemsToConsume = FMath::TruncToInt(NumItemsToConsumeReal);
			int32 ItemID = -1;
			UNeonBackpackComponent* BackpackComponent = LC->GetBackpackComponent();
			if (IsValid(BackpackComponent))
			{
				ItemID = BackpackComponent->GetWheelSelectCureItemID();
			}
			if (ItemID > 0)
			{
				return InventoryComponent->GetTotalItemCountByConfigID(ItemID) >= NumItemsToConsume;
			}
		}
	}
	return false;
}

void UNeonAbilityCost_ItemQuick::ApplyCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	if (CvarnUnlimitSkillItemCost.GetValueOnGameThread() > 0)
	{
		return;
	}
#endif
	UWorld* World = GetWorld();
	if (IsValid(World))
	{
		LastCostTime = World->GetTimeSeconds();
	}	
	if (ActorInfo->IsNetAuthority())
	{
		if (ALyraCharacter* LC = Ability->GetLyraCharacterFromActorInfo())
		{
			if (ULyraInventoryManagerComponent* InventoryComponent = LC->GetInventoryManagerComponent())
			{
				const int32 AbilityLevel = Ability->GetAbilityLevel(Handle, ActorInfo);

				const float NumItemsToConsumeReal = Quantity.GetValueAtLevel(AbilityLevel);
				const int32 NumItemsToConsume = FMath::TruncToInt(NumItemsToConsumeReal);
				int32 ItemID = -1;
				UNeonBackpackComponent* BackpackComponent = LC->GetBackpackComponent();
				if (IsValid(BackpackComponent))
				{
					ItemID = BackpackComponent->GetWheelSelectCureItemID();
				}
				InventoryComponent->ConsumeItemsByConfigID(ItemID, NumItemsToConsume);
			}
		}
	}
}

