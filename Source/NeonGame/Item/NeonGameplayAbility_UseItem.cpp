// Copyright Epic Games, Inc. All Rights Reserved.
#include "NeonGameplayAbility_UseItem.h"
#include "AbilitySystemComponent.h"
#include "Player/LyraPlayerState.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Item/ItemData.h"
#include "Item/NeonItemGlobalGameSetting.h"
#include "DataRegistrySubsystem.h"
#include "NativeGameplayTags.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_UseItem)


UNeonGameplayAbility_UseItem::UNeonGameplayAbility_UseItem(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	
}

ULyraInventoryItemInstance* UNeonGameplayAbility_UseItem::GetItemInstance() const
{
	if (FGameplayAbilitySpec* Spec = UGameplayAbility::GetCurrentAbilitySpec())
	{
		return Cast<ULyraInventoryItemInstance>(Spec->SourceObject.Get());
	}
	return nullptr;
}


bool UNeonGameplayAbility_UseItem::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	bool bResult = Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
	if (bResult)
	{
		if (ULyraInventoryItemInstance* ItemInstance = GetItemInstance() ) 
		{
			int32 ItemID = ItemInstance->GetItemID();
			const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(ItemID);
			if (nullptr == ItemData) return false;
			const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
			if (nullptr == ItemGlobalGameSetting) return true;
			const int32* IsCanFullHPUsePtr = ItemData->InitialItemStats.Find(ItemGlobalGameSetting->ItemTag_bCanFullHPUse);
			if (nullptr == IsCanFullHPUsePtr || 0 != *IsCanFullHPUsePtr) return bResult;
			const ULyraHealthSet* LHS = GetAbilitySystemComponentFromActorInfo()->GetSetChecked<ULyraHealthSet>();
			if (LHS)
			{
				bResult = LHS->GetMaxHealth() > LHS->GetHealth();
			}
		}
	}

	return bResult;
}
