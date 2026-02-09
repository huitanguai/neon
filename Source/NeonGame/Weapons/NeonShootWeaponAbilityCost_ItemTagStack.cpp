// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonShootWeaponAbilityCost_ItemTagStack.h"

#include "Equipment/LyraGameplayAbility_FromEquipment.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "NativeGameplayTags.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonShootWeaponInstance.h"
#include "Player/LyraPlayerState.h"

UE_DEFINE_GAMEPLAY_TAG(TAG_Neon_ShootWeapon_ABILITY_FAIL_COST, "Neon.ShootWeapon.ActivateFail.Cost");

UNeonShootWeaponAbilityCost_ItemTagStack::UNeonShootWeaponAbilityCost_ItemTagStack()
{
	Quantity.SetValue(1.0f);
	FailureTag = TAG_Neon_ShootWeapon_ABILITY_FAIL_COST;
}

bool UNeonShootWeaponAbilityCost_ItemTagStack::CheckCost(const ULyraGameplayAbility* Ability,
	const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayTagContainer* OptionalRelevantTags) const
{


	if (!ActorInfo)
	{
		return false;
	}
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	if (APawn* Pawn = Cast<APawn>(ActorInfo->AvatarActor.Get()))
	{
		if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(Pawn->GetPlayerState()))
		{
			if (LyraPlayerState->IsShootWeaponUnlimitedBullet())
			{
				return true;
			}
		}
	}
#endif
	if (const ULyraGameplayAbility_FromEquipment* EquipmentAbility = Cast<const ULyraGameplayAbility_FromEquipment>(Ability))
	{
		//DS逻辑
		if (ActorInfo -> IsNetAuthority())
		{
			if (ULyraInventoryItemInstance* ItemInstance = EquipmentAbility->GetAssociatedItem())
			{
				if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(EquipmentAbility->GetAssociatedEquipment()))
				{
					if (UNeonShootWeaponDataAsset* WeaponDataAsset =Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
					{
						const int32 NumStacks = WeaponDataAsset -> OnceShootCost;
						const bool bCanApplyCost = ItemInstance->GetStatTagStackCount(Tag) >= NumStacks;
					
						// Inform other abilities why this cost cannot be applied
						if (!bCanApplyCost && OptionalRelevantTags && FailureTag.IsValid())
						{
							OptionalRelevantTags->AddTag(FailureTag);				
						}
						return bCanApplyCost;
					}
				}
			}
		}
		else
		{
			//客户端预测
			if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(EquipmentAbility->GetAssociatedEquipment()))
			{
				if (UNeonShootWeaponDataAsset* WeaponDataAsset =Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
				{
					const int32 NumStacks = WeaponDataAsset -> OnceShootCost;
					const bool bCanApplyCost = ShootWeaponInstance -> GetLeftBulletNum() >= NumStacks;
					
					// Inform other abilities why this cost cannot be applied
					if (!bCanApplyCost && OptionalRelevantTags && FailureTag.IsValid())
					{
						OptionalRelevantTags->AddTag(FailureTag);				
					}
					return bCanApplyCost;
				}
			}
		}
	}
	return false;
}

void UNeonShootWeaponAbilityCost_ItemTagStack::ApplyCost(const ULyraGameplayAbility* Ability,
	const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo)
{
	if (!ActorInfo)
	{
		return;
	}
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING

	if (APawn* Pawn = Cast<APawn>(ActorInfo->AvatarActor.Get()))
	{
		if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(Pawn->GetPlayerState()))
		{
			if (LyraPlayerState->IsShootWeaponUnlimitedBullet())
			{
				return;
			}
		}
	}
#endif
	
	//DS逻辑
	if (ActorInfo -> IsNetAuthority())
	{
		if (const ULyraGameplayAbility_FromEquipment* EquipmentAbility = Cast<const ULyraGameplayAbility_FromEquipment>(Ability))
		{
			if (ULyraInventoryItemInstance* ItemInstance = EquipmentAbility->GetAssociatedItem())
			{
				if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(EquipmentAbility->GetAssociatedEquipment()))
				{
					if (UNeonShootWeaponDataAsset* WeaponDataAsset =Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
					{
						const int32 NumStacks = WeaponDataAsset -> OnceShootCost;
						ItemInstance->RemoveStatTagStack(Tag, NumStacks);
						//for standalone
						ShootWeaponInstance->SetLeftBulletNum(ShootWeaponInstance->GetLeftBulletNum() - NumStacks);
					}
				}
			}
		}
	}

	//客户端预测数量扣除
	else
	{
		if (const ULyraGameplayAbility_FromEquipment* EquipmentAbility = Cast<const ULyraGameplayAbility_FromEquipment>(Ability))
		{
			if (UNeonShootWeaponInstance* ShootWeaponInstance =Cast<UNeonShootWeaponInstance>(EquipmentAbility->GetAssociatedEquipment()))
			{
				if (UNeonShootWeaponDataAsset* WeaponDataAsset =Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
				{
					const int32 NumStacks = WeaponDataAsset -> OnceShootCost;
					ShootWeaponInstance->SetLeftBulletNum(ShootWeaponInstance->GetLeftBulletNum() - NumStacks);
				}
			}
		}
	}
		
}
