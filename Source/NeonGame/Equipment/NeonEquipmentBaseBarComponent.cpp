// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonEquipmentBaseBarComponent.h"

#include "AbilitySystemComponent.h"
#include "LyraEquipmentDefinition.h"
#include "LyraEquipmentManagerComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"
#include "Inventory/InventoryFragment_EquippableItem.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Net/UnrealNetwork.h"
#include "Weapons/NeonGlobalWeaponDataAsset.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"
#include "Weapons/NeonWeaponStateComponent.h"

FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_EquipItem::MakeTargetDataHandle(
	int32 InCurrentIndex, UNeonEquipmentBaseBarComponent* BaseBarComponent)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	FNeonGameplayAbilityTargetData_EquipItem* Data = new FNeonGameplayAbilityTargetData_EquipItem();
	Data->CurrentIndex = InCurrentIndex;
	Data->EquipmentBaseBarComponent = BaseBarComponent;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_EquipItem::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << CurrentIndex;
	Ar << EquipmentBaseBarComponent;

	bOutSuccess = true;
	return true;
}

UNeonEquipmentBaseBarComponent::UNeonEquipmentBaseBarComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
}

void UNeonEquipmentBaseBarComponent::BeginPlay()
{
	if (Slots.Num() < NumSlots)
	{
		Slots.AddDefaulted(NumSlots - Slots.Num());
	}

	Super::BeginPlay();
}

int32 UNeonEquipmentBaseBarComponent::GetNextFreeItemSlot() const
{
	int32 SlotIndex = 0;
	for (const TObjectPtr<ULyraInventoryItemInstance>& ItemPtr : Slots)
	{
		if (ItemPtr == nullptr)
		{
			return SlotIndex;
		}
		++SlotIndex;
	}

	return INDEX_NONE;
}

void UNeonEquipmentBaseBarComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, Slots);
}


void UNeonEquipmentBaseBarComponent::RefreshEquipItemState(int32 ActiveIndex, ULyraEquipmentInstance* ItemInstance)
{
	int32 oriIndex = ActiveSlotIndex;
	ActiveSlotIndex = ActiveIndex;
	EquippedItem = ItemInstance;
	if (oriIndex != ActiveSlotIndex)
	{
		//OnRep_ActiveSlotIndex();
	}
}

void UNeonEquipmentBaseBarComponent::RefreshUnequipItemState()
{
	int32 oriIndex = ActiveSlotIndex;
	ActiveSlotIndex = -1;
	EquippedItem = nullptr;
	if (oriIndex != ActiveSlotIndex)
	{
		//OnRep_ActiveSlotIndex();
	}
}

void UNeonEquipmentBaseBarComponent::AddItemToSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item)
{
	if (Slots.IsValidIndex(SlotIndex) && (Item != nullptr))
	{
		if (Slots[SlotIndex] == nullptr)
		{
			Slots[SlotIndex] = Item;
			OnRep_Slots();
			WhenAddItemToSlot(SlotIndex, Item);
		}
	}
}

void UNeonEquipmentBaseBarComponent::WhenAddItemToSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item)
{
	if (const UInventoryFragment_EquippableItem* EquipInfo = Item->FindFragmentByClass<
		UInventoryFragment_EquippableItem>())
	{
		TSubclassOf<ULyraEquipmentDefinition> EquipDef = EquipInfo->EquipmentDefinition;
		if (EquipDef != nullptr)
		{
			if (ULyraEquipmentManagerComponent* EquipmentManager = FindEquipmentManager())
			{
					EquipmentManager->WhenBarAddItemToSlot(
					ENeonEquipmentStackID::MainHand,
					this, SlotIndex, EquipDef,
					Item);
			}
		}
	}
}

void UNeonEquipmentBaseBarComponent::WhenRemoveItemFromSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item)
{
	if (ULyraEquipmentManagerComponent* EquipmentManager = FindEquipmentManager())
	{
		EquipmentManager->WhenBarRemoveItemFromSlot(
		ENeonEquipmentStackID::MainHand,
		this, SlotIndex, Item);
	}
}

ULyraInventoryItemInstance* UNeonEquipmentBaseBarComponent::RemoveItemFromSlot(int32 SlotIndex)
{
	ULyraInventoryItemInstance* Result = nullptr;

	// if (ActiveSlotIndex == SlotIndex)
	// {
	// 	UnequipItemInSlot();
	// 	ActiveSlotIndex = -1;
	// }

	if (Slots.IsValidIndex(SlotIndex))
	{
		Result = Slots[SlotIndex];

		if (Result != nullptr)
		{
			WhenRemoveItemFromSlot(SlotIndex, Result);
			Slots[SlotIndex] = nullptr;
			OnRep_Slots();
		}
	}
	return Result;
}

ULyraInventoryItemInstance* UNeonEquipmentBaseBarComponent::GetActiveSlotItem() const
{
	return Slots.IsValidIndex(ActiveSlotIndex) ? Slots[ActiveSlotIndex] : nullptr;
}

ULyraEquipmentManagerComponent* UNeonEquipmentBaseBarComponent::FindEquipmentManager() const
{
	if (AController* OwnerController = Cast<AController>(GetOwner()))
	{
		if (APawn* Pawn = OwnerController->GetPawn())
		{
			return Pawn->FindComponentByClass<ULyraEquipmentManagerComponent>();
		}
	}
	return nullptr;
}

void UNeonEquipmentBaseBarComponent::CycleActiveSlotForward()
{
	if (Slots.Num() < 2)
	{
		return;
	}

	const int32 OldIndex = (ActiveSlotIndex < 0 ? Slots.Num() - 1 : ActiveSlotIndex);
	int32 NewIndex = ActiveSlotIndex;
	do
	{
		NewIndex = (NewIndex + 1) % Slots.Num();
		if (Slots[NewIndex] != nullptr)
		{
			TryActivateEquipAbility(NewIndex);
			return;
		}
	}
	while (NewIndex != OldIndex);
}

void UNeonEquipmentBaseBarComponent::CycleActiveSlotBackward()
{
	if (Slots.Num() < 2)
	{
		return;
	}


	const int32 OldIndex = (ActiveSlotIndex < 0 ? Slots.Num() - 1 : ActiveSlotIndex);
	int32 NewIndex = ActiveSlotIndex;
	do
	{
		NewIndex = (NewIndex - 1 + Slots.Num()) % Slots.Num();
		if (Slots[NewIndex] != nullptr)
		{
			TryActivateEquipAbility(NewIndex);
			return;
		}
	}
	while (NewIndex != OldIndex);
}

void UNeonEquipmentBaseBarComponent::SetActiveSlotIndexForEquip_Implementation(int32 Index,bool bForceChangeOldToBack)
{
	SetActiveSlotIndexForEquipInner(Index,bForceChangeOldToBack);
}

void UNeonEquipmentBaseBarComponent::SetActiveSlotIndexForEquipInner(int32 Index,bool bForceChangeOldToBack)
{
	
}

void UNeonEquipmentBaseBarComponent::TryActivateEquipAbilityInner(int32 Index)
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;

	if (AController* OwnerController = Cast<AController>(GetOwner()))
	{
		if (auto NeonCharacter = Cast<ANeonCharacterBase>(OwnerController->GetCharacter()))
		{
			auto AbilitySystem = NeonCharacter->GetAbilitySystemComponent();
			if (AbilitySystem)
			{
				FGameplayEventData NewEventData;
				// 使用Index与实际BarComp指针构造TargetData
				FGameplayAbilityTargetDataHandle TargetData =
					FNeonGameplayAbilityTargetData_EquipItem::MakeTargetDataHandle(Index, this);
				NewEventData.TargetData = TargetData;
				AbilitySystem->HandleGameplayEvent(GlobalSettings->EquipItemTag, &NewEventData);
			}
		}
	}
}

void UNeonEquipmentBaseBarComponent::TryActivateSwitchMainHandEquipAbilityInner(int32 Index)
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;

	if (AController* OwnerController = Cast<AController>(GetOwner()))
	{
		if (auto NeonCharacter = Cast<ANeonCharacterBase>(OwnerController->GetCharacter()))
		{
			auto AbilitySystem = NeonCharacter->GetAbilitySystemComponent();
			if (AbilitySystem)
			{
				FGameplayEventData NewEventData;
				// 使用Index与实际BarComp指针构造TargetData
				FGameplayAbilityTargetDataHandle TargetData =
					FNeonGameplayAbilityTargetData_EquipItem::MakeTargetDataHandle(Index, this);
				NewEventData.TargetData = TargetData;
				AbilitySystem->HandleGameplayEvent(GlobalSettings->EquipItemTag, &NewEventData);
			}
		}
	}
}

void UNeonEquipmentBaseBarComponent::TryActivateSwitchMainHandEquipAbility_Implementation(int32 Index)
{
	TryActivateSwitchMainHandEquipAbilityInner(Index);
}

void UNeonEquipmentBaseBarComponent::OnRepSlotsInner()
{
	if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
	{
		FNeonEquipmentBarSlotsChangedMessage Message;
		Message.Owner = GetOwner();
		Message.EquipmentBar = this;
		Message.Slots =Slots;
		WeaponSubsystem->OnEquipmentBarSlotsChange.Broadcast(Message);
	}
}

void UNeonEquipmentBaseBarComponent::OnRep_Slots()
{
	OnRepSlotsInner();
}

void UNeonEquipmentBaseBarComponent::TryActivateEquipAbility(int32 InIndex)
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;
	
	UWorld* World = GetWorld();
	if (!World) return;
	
	ALyraCharacter* Character = nullptr;
	if (AController* OwnerController = Cast<AController>(GetOwner()))
	{
		Character = Cast<ALyraCharacter>(OwnerController->GetCharacter());
	}
	if (!Character) return;
	
	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!GlobalWeaponDataAsset) return;
	
	ULyraEquipmentManagerComponent* EquipmentManagerComponent = Character-> GetEquipmentManagerComponent();
	if (!EquipmentManagerComponent) return;
	
	UNeonWeaponStateComponent* WeaponStateComponent = Character->GetWeaponStateComponent();
	if (!WeaponStateComponent) return; 

	TryActivateEquipAbilityInner(InIndex);
	
	//add tag
	// if (UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent())
	// {
	// 	int32 ExistTagCount = AbilitySystemComponent->GetTagCount(GlobalSettings->SwitchEquipItemTag);
	// 	if (ExistTagCount > 0)
	// 	{
	// 		AbilitySystemComponent->RemoveLooseGameplayTag(GlobalSettings->SwitchEquipItemTag, ExistTagCount);
	// 	}
	//
	// 	AbilitySystemComponent->AddLooseGameplayTag(GlobalSettings->SwitchEquipItemTag);
	//
	// 	TWeakObjectPtr<UAbilitySystemComponent> WeakASC = AbilitySystemComponent;
	// 	FGameplayTag TagToRemove = GlobalSettings->SwitchEquipItemTag;
	//
	// 	FTimerDelegate TimerDelegate;
	// 	TimerDelegate.BindLambda([WeakASC, TagToRemove]()
	// 	{
	// 		if (WeakASC.IsValid())
	// 		{
	// 			WeakASC->RemoveLooseGameplayTag(TagToRemove);
	// 		}
	// 	});
	//
	// 	GetWorld()->GetTimerManager().SetTimer(
	// 		EquipmentManagerComponent->GetSwitchTagTimerHandle(),
	// 		TimerDelegate,
	// 		GlobalWeaponDataAsset->ForbiddenFireWhenSwitchEquippitem,
	// 		false
	// 	);
	// }
	
	// float Length = 0.f;
	// float Percentage = 1.f;
	//
	// if (ULyraEquipmentInstance* EquipmentInstance = WeaponStateComponent->GetActiveEquipItemInstance())
	// {
	// 	if (UAnimMontage* UnEquipMontage = EquipmentInstance->UnEquipMontage)
	// 	{
	// 		Length = UnEquipMontage->GetPlayLength();
	// 		Percentage = EquipmentInstance->NextPercentage;
	// 	}
	// }
	//
	//
	// if (Character && CvarPlayHolsterAnim.GetValueOnGameThread() > 0)
	// {
	// 	EquipmentManagerComponent->PlayUnEquipMontage(WeaponStateComponent->GetActiveEquipItemInstance());
	// }
	//
	// // 收枪 , Percentage用于提前播放下一个动画
	// if (Length > 0.f && CvarPlayHolsterAnim.GetValueOnGameThread() > 0)
	// {
	// 	GetWorld()->GetTimerManager().SetTimer(
	// 		EquipmentManagerComponent->GetUnEquipBarTimerHandle(),
	// 		FTimerDelegate::CreateUObject(this, &UNeonEquipmentBaseBarComponent::TryActivateEquipAbility, InIndex),
	// 		Length * Percentage,
	// 		false
	// 	);
	// }
	// else
	// {
	// 	TryActivateEquipAbility(InIndex);
	// }
}
