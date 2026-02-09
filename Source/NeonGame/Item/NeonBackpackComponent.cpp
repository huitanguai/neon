// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonBackpackComponent.h"


#include "GameFramework/Pawn.h"
#include "Inventory/LyraInventoryItemInstance.h"
//#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/InventoryFragment_EquippableItem.h"
#include "NativeGameplayTags.h"
#include "Net/UnrealNetwork.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Item/ItemData.h"
#include "Item/ItemInteract/PickupItem/NeonItemInteract.h"
#include "Item/ItemInteract/BoxContain/NeonBoxContain.h"
#include "Item/ItemManagerSubsystem.h"
#include "Item/NeonItemGlobalGameSetting.h"
#include "Item/BackpackItemEntry.h"
#include "DataRegistrySubsystem.h"
#include "Player/LyraPlayerState.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "GameFramework/PlayerController.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Task/TaskComponent.h"
#include "Equipment/ItemEqui/NeonItemWheelBarComponent.h"
#include "Equipment/NeonProjectileBarComponent.h"
#include "LyraLogChannels.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonBackpackComponent)

class FLifetimeProperty;


UNeonBackpackComponent::UNeonBackpackComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
}

void UNeonBackpackComponent::GetLifetimeReplicatedProps(TArray< FLifetimeProperty >& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//FDoRepLifetimeParams SharedParams;
	//SharedParams.bIsPushBased = true;
	//DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicationIDList, SharedParams);
	DOREPLIFETIME(ThisClass, PrimaryBackpackList);
}

void UNeonBackpackComponent::BeginPlay()
{
	Super::BeginPlay();
	BeginPlayInAs();
	ENetMode CNetMode = GetNetMode();
	ENetRole CNetRole = GetOwnerRole();
	
	if (ALyraPlayerState* Lps = Cast<ALyraPlayerState>(GetOwner()))
	{
		if (APlayerController* PC = Lps->GetPlayerController())
		{
			PC->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);
		}
	}

	
	if (CNetMode != ENetMode::NM_Client) return;
	OnClientReady();
	// 暂时使用事件来更新背包数据
	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (!IsValid(ItemGlobalGameSetting)) return;
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	InventoryStackEventHandle = MessageSubsystem.RegisterListener(ItemGlobalGameSetting->Inventory_Message_StackChanged, this, &ThisClass::OnInventoryStackChanged);
}

void UNeonBackpackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{

	ENetMode CNetMode = GetNetMode();
	if (CNetMode == ENetMode::NM_Client)
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		MessageSubsystem.UnregisterListener(InventoryStackEventHandle);
	}
	EndPlayInAs(EndPlayReason);
	Super::EndPlay(EndPlayReason);
}

UNeonBackpackComponent* UNeonBackpackComponent::FindNeonBackpackComponent(const AActor* Actor)
{
	if (!Actor) return nullptr;

	return Actor->FindComponentByClass<UNeonBackpackComponent>();
}

ULyraInventoryManagerComponent* UNeonBackpackComponent::GetInventoryManagerComponent()
{
	if (!LyraInventoryManagerComponent.IsValid())
	{
		LyraInventoryManagerComponent = ULyraInventoryManagerComponent::FindInventoryManagerComponent(GetOwner());
	}
	return LyraInventoryManagerComponent.Get();
	
}

bool UNeonBackpackComponent::ConsumeItemsByConfigID(int32 ItemID, int32 NumToConsume, EInventoryChangeReason Reason)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC)) return false;

	return IMC->ConsumeItemsByConfigID(ItemID, NumToConsume, Reason);
}

int32 UNeonBackpackComponent::GetTotalDuraitityByItemID(int32 ItemID, EItemSourceType ItemSourceType)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC)) return 0;
	TArray<int32> ItemUIDList;
	IMC->GetItemUIDsByConfigID(ItemID, ItemUIDList, ItemSourceType);
	int32 MaxDuraitity = UNeonBlueprintFunctionLibrary::GetItemMaxDurability(ItemID);
	int32 Result{ 0 };
	bool bFind{ false };
	for (auto i : ItemUIDList)
	{
		FLyraInventoryEntry& ItemEntry = IMC->GetItemEntryByReplicationID(i, bFind);
		if (!bFind)
		{
			continue;
		}
		ULyraInventoryItemInstance* ItemInstance = ItemEntry.GetItemInstance();
		int32 Duraitity = ItemInstance->GetDuraitity();
		Result += (ItemEntry.GetStackCount() - 1) * MaxDuraitity + Duraitity;
	}
	return Result;
}

bool UNeonBackpackComponent::ConsumeItemDuraitity(int32 ItemID, int32 NumToConsume, EItemSourceType ItemSourceType)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (nullptr == IMC) return false;
	TArray<int32> ItemUIDList;
	IMC->GetItemUIDsByConfigID(ItemID, ItemUIDList, ItemSourceType);
	if (ItemUIDList.Num() <= 0) return false;
	int32 MaxDuraitity = UNeonBlueprintFunctionLibrary::GetItemMaxDurability(ItemID);
	int32 RemainConsume = NumToConsume;
	bool bFind{ false };
	bool bResult{ false };
	TArray<int32> RemoveUIDList;
	for (auto i : ItemUIDList)
	{
		FLyraInventoryEntry& ItemEntry = IMC->GetItemEntryByReplicationID(i, bFind);
		if (!bFind)
		{
			continue;
		}
		ULyraInventoryItemInstance* ItemInstance = ItemEntry.GetItemInstance();
		int32 Duraitity = ItemInstance->GetDuraitity();
		int32 ItemDuraitity = (ItemEntry.GetStackCount() - 1) * MaxDuraitity + Duraitity;
		if (Duraitity > RemainConsume)
		{
			ItemInstance->SetDuraitity(Duraitity - RemainConsume);
			bResult = true;
			break;
		}
		else if (Duraitity == RemainConsume)
		{
			if (ItemEntry.GetStackCount() == 1)
			{
				RemoveUIDList.Add(i);
			}
			else
			{
				ItemInstance->SetDuraitity(MaxDuraitity);
				AddItemEntryStackCount(i, -1);
			}
			bResult = true;
			break;
		}
		else if (ItemDuraitity > RemainConsume)
		{
			int32 sub = int32((RemainConsume - Duraitity) / MaxDuraitity) + 1;
			int32 mod = (ItemDuraitity - RemainConsume) % MaxDuraitity;
			mod = 0 == mod ? MaxDuraitity : mod;
			AddItemEntryStackCount(i, -sub);
			ItemInstance->SetDuraitity(mod);
			bResult = true;
			break;
		}
		else if(ItemDuraitity == RemainConsume)
		{
			RemoveUIDList.Add(i);
			bResult = true;
			break;
		}
		else
		{
			RemoveUIDList.Add(i);
			RemainConsume -= ItemDuraitity;
		}
	}

	if (!bResult)
	{
		return bResult;
	}

	for (auto  i : RemoveUIDList)
	{
		RemoveItemEntry(i, EInventoryChangeReason::DuraitityEmpty);
	}
	return bResult;
}

void UNeonBackpackComponent::OnAddItem(FLyraInventoryEntry &ItemEntry)
{
	OnBackpackAddItem(ItemEntry, ItemEntry.GetItemID());

	UBackpackItemEntry  *BackpackItemEntry = NewObject<UBackpackItemEntry>(GetOwner());
	BackpackItemEntry->SetUID(ItemEntry.ReplicationID);
	BackpackItemEntry->SetInventoryEntry(&ItemEntry);
	BackpackItemEntry->NeonBackpackComponent = this;
	OnAddItemEntry(BackpackItemEntry);
}

void UNeonBackpackComponent::OnRemoveItem(FLyraInventoryEntry& ItemEntry)
{
	OnRemoveItemEntry(ItemEntry.GetItemSourceType(), ItemEntry.ReplicationID);
	//OnBackpackRemoveItem(ItemEntry, ItemEntry.GetItemID());
}

void UNeonBackpackComponent::OnChangeItemEntryStackCount(FLyraInventoryEntry& ItemEntry, int32 Detal)
{
	OnChangeStackCount(ItemEntry.GetItemSourceType(), ItemEntry.ReplicationID, Detal);
}

void UNeonBackpackComponent::OnChangeEntrySlotIndex(FLyraInventoryEntry& ItemEntry, int32 OldSlotIndex, int32 NewSlotIndex, EItemSourceType OldItemSourceType, EItemSourceType NewItemSourceType)
{
	/*
	OnRemoveItemEntry(ItemEntry.GetItemSourceType(), ItemEntry.ReplicationID);
	UBackpackItemEntry* BackpackItemEntry = NewObject<UBackpackItemEntry>(GetOwner());
	BackpackItemEntry->SetUID(ItemEntry.ReplicationID);
	BackpackItemEntry->SetInventoryEntry(&ItemEntry);
	BackpackItemEntry->SetEntryItemSlotIndex(NewSlotIndex);
	BackpackItemEntry->NeonBackpackComponent = this;
	OnAddItemEntry(BackpackItemEntry);
	*/
	OnChangeSlotIndex( ItemEntry.ReplicationID, OldSlotIndex, NewSlotIndex, OldItemSourceType, NewItemSourceType);
}

void UNeonBackpackComponent::BeginPlayInAs_Implementation()
{
}

void UNeonBackpackComponent::EndPlayInAs_Implementation(const EEndPlayReason::Type EndPlayReason)
{
}

void UNeonBackpackComponent::OnClientReady()
{
	DoInventoryListMessageEventCache();
}

bool UNeonBackpackComponent::IsCustomLocallyControlled() const
{
	ALyraPlayerState* PlayerState = Cast<ALyraPlayerState>(GetOwner());
	if (!IsValid(PlayerState))
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::IsCustomLocallyControlled PlayerState is null"));
		return false;
	}
	
	UWorld* World = GetWorld();
	if (!World)
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::IsCustomLocallyControlled World is null"));
		return false;
	}

	if (World->GetNetMode() == NM_Client)
	{
		if (PlayerState->GetNetConnection())
		{
			return true;
		}
		else
		{
			NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::IsCustomLocallyControlled GetNetConnection is null"));
		}

		APlayerController* LocalPC = World->GetFirstPlayerController();

		if (!IsValid(LocalPC))
		{
			NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::IsCustomLocallyControlled LocalPC is null"));
		}

		if (LocalPC->PlayerState == PlayerState)
		{
			NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::IsCustomLocallyControlled LocalPC is null"));
			return true;
		}
	}
	else
	{
		ALyraPlayerController* LocalPlayerController = PlayerState->GetLyraPlayerController();
		if (!IsValid(LocalPlayerController))
		{
			NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::IsCustomLocallyControlled LocalPlayerController is null"));
			return false;
		}
		if (!LocalPlayerController->IsLocalController())
		{
			NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::IsCustomLocallyControlled LocalPlayerController not is IsLocallyControlled"));
			return true;
		}
	}
	return false;
}

void UNeonBackpackComponent::OnAddItemEntry_Implementation(UBackpackItemEntry* BackpackItemEntry)
{

}

void UNeonBackpackComponent::OnRemoveItemEntry_Implementation(EItemSourceType SourceType, int32 ItemUID)
{

}

void UNeonBackpackComponent::OnChangeStackCount_Implementation(EItemSourceType SourceType, int32 ItemUID, int32 Detal)
{
}

void UNeonBackpackComponent::OnChangeSlotIndex_Implementation(int32 ItemUID, int32 OldSlotIndex, int32 NewSlotIndex, EItemSourceType OldItemSourceType, EItemSourceType NewItemSourceType)
{
}

void UNeonBackpackComponent::AddItemEntryByID(int32 ItemID, int32 Amount, EInventoryChangeReason Reason,
											TFunction<void(FLyraInventoryEntry&, int32)> AsynFunc, EItemSourceType SourceType)
{

	int64 NewIndex = GeneratorAddItemFuncIndex();
	AddItemFuncs.Add(NewIndex, AsynFunc);
	AddItemEntryByIDInAs(ItemID, Amount, Reason, SourceType, NewIndex);
}

void UNeonBackpackComponent::AddItemEntryByID(int32 ItemID, int32 Amount, EInventoryChangeReason Reason, EItemSourceType SourceType)
{
	AddItemEntryByIDInAs(ItemID, Amount, Reason, SourceType);
}

void UNeonBackpackComponent::AddItemEntryByIDInAs_Implementation(int32 ItemID, int32 Amount, EInventoryChangeReason Reason, EItemSourceType SourceType, int64 funcIndex)
{
}

void UNeonBackpackComponent::AddItemToInventoryByID(int32 ItemID, int32 Amount, int32 PosIndex, EInventoryChangeReason Reason, EItemSourceType ItemSourceType, int64 funcIndex)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC))
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UNeonBackpackComponent::AddItemToInventoryByID LyraInventoryManagerComponent is NULL, ItemID is %d"), ItemID);
		return;
	}
	TWeakObjectPtr<UNeonBackpackComponent> WeakThis = MakeWeakObjectPtr(this);
	auto AsyncFunc = [WeakThis, ItemID, PosIndex, Reason, ItemSourceType, funcIndex](FLyraInventoryEntry& InventoryEntry, int32 ReplicationID)
	{
		if (!WeakThis.IsValid())
		{
			return;
		}
		if (InventoryEntry.ReplicationID != ReplicationID)
		{
			return;
		}
		InventoryEntry.SetSlotIndex(PosIndex);
		ULyraInventoryItemInstance* NewInstance = InventoryEntry.GetItemInstance();
		if (nullptr != NewInstance)
		{
			NewInstance->SetDuraitity(UNeonBlueprintFunctionLibrary::GetItemMaxDurability(ItemID));
		}
		auto findfunc= WeakThis->AddItemFuncs.Find(funcIndex);
		if (nullptr != findfunc)
		{
			(*findfunc)(InventoryEntry, ReplicationID);
		}
		WeakThis->RemoveAddItemEntryFunc(funcIndex);
	};
	IMC->AddItemByConfigIDWithFunc(ItemID, Amount, Reason, ItemSourceType, AsyncFunc);
}

void UNeonBackpackComponent::RemoveAddItemEntryFunc(int64 funcIndex)
{
	if (funcIndex < 0)
	{
		return;
	}
	auto findfunc = AddItemFuncs.Find(funcIndex);
	if (nullptr != findfunc)
	{
		(*findfunc).Reset();
	}
	AddItemFuncs.Remove(funcIndex);
}

void UNeonBackpackComponent::SetItemEntrySlotIndex(int32 UID, int32 SlotIndex, EItemSourceType ItemSourceType)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC))
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UNeonBackpackComponent::SetItemEntrySlotIndex LyraInventoryManagerComponent is NULL, item UID is %d"), UID);
		return;
	}
	IMC->SetItemEntrySlotIndex(UID, SlotIndex, ItemSourceType);
}

void UNeonBackpackComponent::AddItemEntryStackCount(int32 UID, int32 AddCount, EInventoryChangeReason Reason)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC))
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UNeonBackpackComponent::AddItemEntryStackCount LyraInventoryManagerComponent is NULL, item UID is %d"), UID);
		return;
	}
	IMC->AddItemStackCountByUID(UID, AddCount, Reason);
}

void UNeonBackpackComponent::RemoveItemEntry(int32 UID, EInventoryChangeReason Reason)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC))
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UNeonBackpackComponent::AddItemEntryStackCount RemoveItemEntry is NULL, item UID is %d"), UID);
		return;
	}
	IMC->RemoveItemByUID(UID, Reason);
}

void UNeonBackpackComponent::OnBackpackAddItem(const FLyraInventoryEntry& ItemEntry, int32 ItemID)
{

	//AddItemInWheel(ItemEntry, ItemID);
}

void UNeonBackpackComponent::OnBackpackRemoveItem(const FLyraInventoryEntry& ItemEntry, int32 ItemID)
{
	//RemoveItemInWheel(ItemEntry, ItemID);
}

void UNeonBackpackComponent::DoInventoryListMessageEventCache()
{
	NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::DoInventoryListMessageEventCache begin"));
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC))
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::DoInventoryListMessageEventCache ULyraInventoryManagerComponent is NULL"));
		return;
	}
	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (!IsValid(ItemGlobalGameSetting))
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::DoInventoryListMessageEventCache ItemGlobalGameSetting is NULL"));
		return;
	}
	
	for (auto&  i : IMC->GetInventoryChangeMessageCache())
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::DoInventoryListMessageEventCache ItemIDID:%d  ItemCount %d, ItemSourceType %d "),i.ItemID, i.Delta, i.ItemSourceType);
		OnInventoryStackChanged(ItemGlobalGameSetting->Inventory_Message_StackChanged, i);
	}
	IMC->ClearInventoryChangeMessageCache();
}

void UNeonBackpackComponent::OnInventoryStackChanged(FGameplayTag Channel, const FLyraInventoryChangeMessage& Payload)
{
	//if(Payload.CurChangeReason == EInventoryChangeReason::ThrowAway) return;
	
	if (!IsValid(Payload.InventoryOwner))
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::OnInventoryStackChanged InventoryOwner is null"));
		return;
	}
	
	ALyraPlayerState* TPlayerState = Cast<ALyraPlayerState>(Payload.InventoryOwner->GetOwner());
	if (!IsValid(TPlayerState))
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::OnInventoryStackChanged InventoryOwner->TPlayerState is null"));
		return;
	}

	ALyraPlayerState* LPlayerState = Cast<ALyraPlayerState>(GetOwner());
	if (!IsValid(LPlayerState))
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::OnInventoryStackChanged PlayerState is null"));
		return;
	}

	if (LPlayerState != TPlayerState)
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::OnInventoryStackChanged LPlayerState != TPlayerState"));
		return;
	}

	if (Payload.NewCount <= 0)
	{
		OnRemoveItemEntry(Payload.ItemSourceType, Payload.ReplicationID);
		return;
	}
	ULyraInventoryManagerComponent* InventoryManager = Cast<ULyraInventoryManagerComponent>(Payload.InventoryOwner);
	bool bResult{ false };
	FLyraInventoryEntry &ItemEntry = InventoryManager->GetItemEntryByReplicationID(Payload.ReplicationID, bResult);
	if (!bResult)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UNeonBackpackComponent::OnInventoryStackChanged ItemEntry is NULL"));
		return;
	}
	if (Payload.NewCount == Payload.Delta)
	{
		OnAddItem(ItemEntry);
	}
	else if (Payload.Delta != 0)
	{
		OnChangeItemEntryStackCount(ItemEntry, Payload.Delta);
	}
	if (Payload.OldSlotIndex != Payload.NewSlotIndex || Payload.OldItemSourceType != Payload.ItemSourceType)
	{
		OnChangeEntrySlotIndex(ItemEntry, Payload.OldSlotIndex, Payload.NewSlotIndex, Payload.OldItemSourceType, Payload.ItemSourceType);
	}
}

int32 UNeonBackpackComponent::GetTotalQuantityByItemID(int32 ItemID, EItemSourceType ItemSourceType)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();

	if (!IsValid(IMC))
	{
		return 0;
	}
	
	return IMC->GetTotalItemCountByConfigID(ItemID, ItemSourceType);
}

EItemSourceType UNeonBackpackComponent::GetItemSourceTypeByItemUID(int32 ItemUID)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC)) return EItemSourceType::None;
	bool bResult{ false };
	FLyraInventoryEntry& ItemEntry = IMC->GetItemEntryByReplicationID(ItemUID, bResult);
	if (bResult)
	{
		return ItemEntry.GetItemSourceType();
	}
	return EItemSourceType::None;
}

ULyraInventoryItemInstance* UNeonBackpackComponent::GetItemInstanceByItemUID(int32 ItemUID)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (nullptr == IMC) return nullptr;
	ULyraInventoryItemInstance* ItemInstance = IMC->GetItemInstanceByReplicationID(ItemUID);
	return ItemInstance;
}

EItemSourceType UNeonBackpackComponent::GetCorrItemSourceType(int32 ItemID, EItemSourceType InItemSourceType)
{
	return GetCorrItemSourceTypeAs(ItemID, InItemSourceType);
}

bool UNeonBackpackComponent::GetItemSourceTypeAndSlotIndexByItemUID(int32 ItemUID, EItemSourceType &OutSourceType, int32& OutSlotIndex)
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC)) return false;
	bool bResult{ false };
	FLyraInventoryEntry& ItemEntry = IMC->GetItemEntryByReplicationID(ItemUID, bResult);
	if (!bResult)
	{
		return false;
	}
	OutSourceType = ItemEntry.GetItemSourceType();
	OutSlotIndex = ItemEntry.GetSlotIndex();
	return true;
}

bool UNeonBackpackComponent::CheckCanPutin(int32 ItemID, int32 Amount, EItemSourceType SourceType)
{
	return CheckCanPutinAS(ItemID, ItemID, SourceType);
}

bool UNeonBackpackComponent::CheckCanPutinAS_Implementation(int32 ItemID, int32 Amount, EItemSourceType SourceType)
{
	return true;
}

void UNeonBackpackComponent::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	ALyraCharacter* OldCharacter = Cast<ALyraCharacter>(OldPawn);
	if (IsValid(OldCharacter)) {
		if (IsValid(OldCharacter) && OldCharacter->GetHealthComponent())
		{
			OldCharacter->GetHealthComponent()->OnDeathStarted.RemoveDynamic(this, &ThisClass::OnDeathStartedEvent);
			OldCharacter->GetHealthComponent()->OnDeathFinished.RemoveDynamic(this, &ThisClass::OnDeathFinishedEvent);
		}
	}
	ALyraCharacter* NewCharacter = Cast<ALyraCharacter>(NewPawn);
	if (IsValid(NewCharacter)) {
		if (IsValid(NewCharacter) && NewCharacter->GetHealthComponent())
		{
			NewCharacter->GetHealthComponent()->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStartedEvent);
			NewCharacter->GetHealthComponent()->OnDeathFinished.AddDynamic(this, &ThisClass::OnDeathFinishedEvent);
		}
	}
}

void UNeonBackpackComponent::OnDeathStartedEvent(AActor* OwningActor)
{
	
}

void UNeonBackpackComponent::OnDeathFinishedEvent(AActor* OwningActor)
{

}

int64 UNeonBackpackComponent::GeneratorAddItemFuncIndex()
{
	return ++AddItemFuncIndexGenerat;
}

#pragma region 道具能力
int32 UNeonBackpackComponent::GetWheelSelectGrenadeID()
{
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC))
	{
		return 0;
	}
	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (!IsValid(ItemGlobalGameSetting)) return 0;
	ULyraInventoryItemInstance* ItemInstance = IMC->GetItemInstanceByReplicationID(WheelSelectGrenadeItemUID);
	if (!IsValid(ItemInstance)) return 0;
	int32 GrenadeID = ItemInstance->GetStatTagStackCount(ItemGlobalGameSetting->ItemTag_GrenadeID);
	return GrenadeID;
}

#pragma endregion

#pragma region 道具能力
void UNeonBackpackComponent::GrantedItemAbilities(int32 ItemID)
{
	const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(ItemID);
	ALyraPlayerState* Lps = Cast<ALyraPlayerState>(GetOwner());
	if (!IsValid(Lps)) return;
	ALyraPlayerController* PC = Lps->GetLyraPlayerController();
	if (!IsValid(PC)) return;
	ALyraCharacter* Character = Cast<ALyraCharacter>(PC->GetCharacter());
	if (!IsValid(Character)) return;
	ULyraAbilitySystemComponent* ASC = Character->GetLyraAbilitySystemComponent();
	if (!IsValid(ASC)) return;
	ItemData->GiveToAbilitySystem(ASC, &ItemGrantedAbilityHandles);
}

void UNeonBackpackComponent::RemoveItemAbilities()
{
	ALyraPlayerState* Lps = Cast<ALyraPlayerState>(GetOwner());
	if (!IsValid(Lps)) return;
	ALyraPlayerController* PC = Lps->GetLyraPlayerController();
	if (!IsValid(PC)) return;
	ALyraCharacter* Character = Cast<ALyraCharacter>(PC->GetCharacter());
	if (!IsValid(Character)) return;
	ULyraAbilitySystemComponent* ASC = Character->GetLyraAbilitySystemComponent();
	if (!IsValid(ASC)) return;
	ItemGrantedAbilityHandles.TakeFromAbilitySystem(ASC);
}

#pragma endregion


#pragma region 道具交互
void UNeonBackpackComponent::OnInteractAddItem_Implementation(int32 ItemInstanceIndex, int32 ItemID, int32 Amount)
{
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (!IsValid(ItemManagerSubsystem)) return;
	ANeonItemInteract* ItemInteract = Cast<ANeonItemInteract>(ItemManagerSubsystem->GetItemInstance(ItemInstanceIndex));
	ALyraPlayerState* Lps = Cast<ALyraPlayerState>(GetOwner());
	if (!IsValid(Lps)) return;
	ALyraPlayerController* PC = Lps->GetLyraPlayerController();
	if (!IsValid(PC)) return;
	if (ItemInteract->IsValidLowLevelFast() && PC->GetPawn()->IsA<ALyraCharacter>())
	{
		ItemInteract->OnAddItem(Cast<ALyraCharacter>(PC->GetPawn()), ItemID, Amount);
	}
}
#pragma endregion

#pragma region 宝箱容器
void UNeonBackpackComponent::ApplyOpenBoxContain_Implementation(uint32 ItemInstanceIndex)
{
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (!IsValid(ItemManagerSubsystem)) return;
	ANeonBoxContain* BoxContainInteract = Cast<ANeonBoxContain>(ItemManagerSubsystem->GetItemInstance(ItemInstanceIndex));
	ALyraPlayerState* Lps = Cast<ALyraPlayerState>(GetOwner());
	if (!IsValid(Lps)) return;
	ALyraPlayerController* PC = Lps->GetLyraPlayerController();
	if (!IsValid(PC)) return;
	if (!BoxContainInteract->IsValidLowLevelFast()) return;
	BoxContainInteract->ApplyOpen(PC->GetPawn());
}

void UNeonBackpackComponent::ApplyAddItemToBackpac_Implementation(uint32 ItemInstanceIndex, int32 BoxIndex, int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType)
{
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (!IsValid(ItemManagerSubsystem)) return;
	ANeonBoxContain* BoxContainInteract = Cast<ANeonBoxContain>(ItemManagerSubsystem->GetItemInstance(ItemInstanceIndex));
	ALyraPlayerState* Lps = Cast<ALyraPlayerState>(GetOwner());
	if (!IsValid(Lps)) return;
	ALyraPlayerController* PC = Lps->GetLyraPlayerController();
	if (!IsValid(PC)) return;
	if (!BoxContainInteract->IsValidLowLevelFast()) return;
	BoxContainInteract->ResponseAddItem(Cast<ALyraCharacter>(PC->GetPawn()), BoxIndex, ItemID, Amount, PosIndex, ItemSourceType);
}

void UNeonBackpackComponent::OnAddItemFromBoxContain_Implementation(int32 ItemInstanceIndex, int32 BoxIndex, int32 ItemID, int32 Amount)
{
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (!IsValid(ItemManagerSubsystem)) return;
	ANeonBoxContain* BoxContainInteract = Cast<ANeonBoxContain>(ItemManagerSubsystem->GetItemInstance(ItemInstanceIndex));
	ALyraPlayerState* Lps = Cast<ALyraPlayerState>(GetOwner());
	if (!IsValid(Lps)) return;
	ALyraPlayerController* PC = Lps->GetLyraPlayerController();
	if (!IsValid(PC)) return;
	if (!BoxContainInteract->IsValidLowLevelFast()) return;
	BoxContainInteract->OnAddItem(Cast<ALyraCharacter>(PC->GetPawn()), BoxIndex, ItemID, Amount);
}

#pragma endregion

#pragma region 统计道具价值

void UNeonBackpackComponent::GetPrimaryBackpackList(TArray<FDsItemExportData>& BackpackList)
{
	BackpackList = PrimaryBackpackList;
}

TArray<FDsItemExportData> UNeonBackpackComponent::GetAllCarryOutItemsExportData(EBattleSettlementMode eSettlementMode)
{
	TArray<FDsItemExportData> ExportDatas;
	ULyraInventoryManagerComponent* IMC = GetInventoryManagerComponent();
	if (!IsValid(IMC))
	{
		NEON_UE_LOG(this, LogNeonItem, Log, TEXT("UNeonBackpackComponent::GetAllCarryOutItemsExportData ULyraInventoryManagerComponent is null"));
		return ExportDatas;
	}
	if (eSettlementMode == EBattleSettlementMode::eSouDaChe) // 搜打撤
	{
		IMC->SetAllEntryItemExportData(ExportDatas);
	}

	return ExportDatas;
}

void UNeonBackpackComponent::SetPrimaryBackpackList(const int32 ItemID, const int32 ItemNum, const int32 MaxDurability)
{
	FDsItemExportData ItemData;
	ItemData.ItemCfgID = ItemID;
	ItemData.ItemNum = ItemNum;
	ItemData.CurDuraitity = MaxDurability;
	PrimaryBackpackList.Add(ItemData);
}

#pragma endregion

#pragma region 背包死亡掉落



void UNeonBackpackComponent::DoDeathDrop()
{
	DoDeathDropAs();
}

void UNeonBackpackComponent::DoDeathDropAs_Implementation()
{

}

#pragma endregion