// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraAbilityCost_PlayerGrenade.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Item/NeonItemDefine.h"
#include "Item/NeonBackpackComponent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
#include "Character/LyraCharacter.h"
#include "Equipment/NeonProjectileBarComponent.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAbilityCost_PlayerGrenade)

ULyraAbilityCost_PlayerGrenade::ULyraAbilityCost_PlayerGrenade()
{
	Quantity.SetValue(1.0f);
}

bool ULyraAbilityCost_PlayerGrenade::CheckCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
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
	AController* PC = Ability->GetControllerFromActorInfo();
	if (!IsValid(PC)) return false;
	
	const int32 AbilityLevel = Ability->GetAbilityLevel(Handle, ActorInfo);

	const float NumItemsToConsumeReal = Quantity.GetValueAtLevel(AbilityLevel);
	const int32 NumItemsToConsume = FMath::TruncToInt(NumItemsToConsumeReal);
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(PC->GetPawn());
	if (!IsValid(LyraCharacter)) return false;
	UNeonBackpackComponent* BackpackComponent = LyraCharacter->GetBackpackComponent();
	if (!IsValid(BackpackComponent)) return false;
	ULyraInventoryManagerComponent* InventoryComponent = LyraCharacter->GetInventoryManagerComponent();
	if (!IsValid(InventoryComponent)) return false;
	int32 ItemID = GetCurEquipmentGrenadeItemID(ActorInfo);
	if (ItemID > 0)
	{
		return InventoryComponent->GetTotalItemCountByConfigID(ItemID) >= NumItemsToConsume;
	}
	return false;
}

void ULyraAbilityCost_PlayerGrenade::ApplyCost(const ULyraGameplayAbility* Ability, const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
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
	NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("ULyraAbilityCost_PlayerGrenade::ApplyCost CommitAbility IsNetAuthority %d NetMode %d "),ActorInfo->IsNetAuthority(),World->GetNetMode());
	if (ActorInfo->IsNetAuthority())
	{

		AController* PC = Ability->GetControllerFromActorInfo();
		if (!IsValid(PC)) return;

		const int32 AbilityLevel = Ability->GetAbilityLevel(Handle, ActorInfo);

		const float NumItemsToConsumeReal = Quantity.GetValueAtLevel(AbilityLevel);
		const int32 NumItemsToConsume = FMath::TruncToInt(NumItemsToConsumeReal);
		ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(PC->GetPawn());
		if (!IsValid(LyraCharacter)) return;
		UNeonBackpackComponent* BackpackComponent = LyraCharacter->GetBackpackComponent();
		if (!IsValid(BackpackComponent)) return;
		ULyraInventoryManagerComponent* InventoryComponent = LyraCharacter->GetInventoryManagerComponent();
		if (!IsValid(InventoryComponent)) return;

		int32 ItemID = GetCurEquipmentGrenadeItemID(ActorInfo);
		if (ItemID > 0)
		{
			InventoryComponent->ConsumeItemsByConfigID(ItemID, NumItemsToConsume);
		}
	}
}

int32 ULyraAbilityCost_PlayerGrenade::GetCurEquipmentGrenadeItemID(const FGameplayAbilityActorInfo* ActorInfo) const
{
	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid())
	{
		return 0;
	}
	ALyraCharacter* Character = Cast<ALyraCharacter>(ActorInfo->AvatarActor);
	if (!IsValid(Character))
	{
		return 0;
	}
	UNeonBackpackComponent* BackpackComp = Character->GetBackpackComponent();

	if (!IsValid(BackpackComp))
	{
		return 0;
	}
	return BackpackComp->GetWheelSelectGrenadeItemID();
}

