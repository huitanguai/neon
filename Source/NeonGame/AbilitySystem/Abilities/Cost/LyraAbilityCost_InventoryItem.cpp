// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraAbilityCost_InventoryItem.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Item/NeonItemDefine.h"
#include "Item/NeonBackpackComponent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
#include "Character/LyraCharacter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAbilityCost_InventoryItem)

ULyraAbilityCost_InventoryItem::ULyraAbilityCost_InventoryItem()
{
	Quantity.SetValue(1.0f);
}

bool ULyraAbilityCost_InventoryItem::CheckCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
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
		if (UNeonBackpackComponent* BackpackComponent = LC->GetBackpackComponent())
		{
			const int32 AbilityLevel = Ability->GetAbilityLevel(Handle, ActorInfo);

			const float NumItemsToConsumeReal = Quantity.GetValueAtLevel(AbilityLevel);
			const int32 NumItemsToConsume = FMath::TruncToInt(NumItemsToConsumeReal);

			if (ItemID > 0)
			{
				return BackpackComponent->GetTotalQuantityByItemID(ItemID, EItemSourceType::None) >= NumItemsToConsume;
			}
		}
	}
	return false;
}

void ULyraAbilityCost_InventoryItem::ApplyCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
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
			if (UNeonBackpackComponent* BackpackComponent = LC->GetBackpackComponent())
			{
				const int32 AbilityLevel = Ability->GetAbilityLevel(Handle, ActorInfo);

				const float NumItemsToConsumeReal = Quantity.GetValueAtLevel(AbilityLevel);
				const int32 NumItemsToConsume = FMath::TruncToInt(NumItemsToConsumeReal);

				BackpackComponent->ConsumeItemsByConfigID(ItemID, NumItemsToConsume);
			}
		}
	}
}

