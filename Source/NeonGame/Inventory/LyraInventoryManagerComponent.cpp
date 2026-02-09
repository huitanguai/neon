// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraInventoryManagerComponent.h"

#include "DataRegistrySubsystem.h"
#include "Engine/ActorChannel.h"
#include "Engine/World.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Item/ItemData.h"
#include "Item/NeonBackpackComponent.h"
#include "Item/NeonItemGlobalGameSetting.h"
#include "LyraInventoryItemDefinition.h"
#include "LyraInventoryItemInstance.h"
#include "NativeGameplayTags.h"
#include "Net/UnrealNetwork.h"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "LyraLogChannels.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraInventoryManagerComponent)

class FLifetimeProperty;
struct FReplicationFlags;

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Lyra_Inventory_Message_StackChanged, "Lyra.Inventory.Message.StackChanged");

//////////////////////////////////////////////////////////////////////
// FLyraInventoryEntry

FString FLyraInventoryEntry::GetDebugString() const
{
	TSubclassOf<ULyraInventoryItemDefinition> ItemDef;
	if (IsValid(Instance))
	{
		ItemDef = Instance->GetItemDef();
	}

	return FString::Printf(TEXT("%s (%d x %s)"), *GetNameSafe(Instance), StackCount, *GetNameSafe(ItemDef));
}

ULyraInventoryItemInstance* FLyraInventoryEntry::GetItemInstance() const
{
	return Instance;
}

const int32 FLyraInventoryEntry::GetItemID()
{
	if (IsValid(Instance))
	{
		return Instance->GetItemID();
	}
	return 0;
}

void FLyraInventoryEntry::SetItemSourceType(EItemSourceType Value)
{
	LastObservedItemSourceType = Value;
	ItemSourceType = Value;
}

void FLyraInventoryEntry::SetSlotIndex(int32 Value)
{
	LastObservedSlotIndex = Value;
	SlotIndex = Value;
}

//////////////////////////////////////////////////////////////////////
// FLyraInventoryList

void FLyraInventoryList::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
	for (int32 Index : RemovedIndices)
	{
		FLyraInventoryEntry& Stack = Entries[Index];
		TArray<int32>* UIDList = ItemIDToUIDListMap.Find(Stack.Instance->GetItemID());
		if (UIDList)
		{
			UIDList->Remove(Stack.ReplicationID);
		}
		Stack.InventoryChangeReason = EInventoryChangeReason::None;
		BroadcastChangeMessage(Stack, /*OldCount=*/ Stack.StackCount, /*NewCount=*/ 0);
		Stack.LastObservedCount = 0;
	}

	// 客户端处理索引表移除元素
	for (int32 i : RemovedIndices)
	{
		TempRemoveIndexList.Add(i);
		FLyraInventoryEntry& Stack = Entries[i];
		UIDToIndexMap.Remove(Stack.ReplicationID);
	}
}

void FLyraInventoryList::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	for (int32 Index : AddedIndices)
	{
		FLyraInventoryEntry& Stack = Entries[Index];
		if (!IsValid(Stack.Instance)) continue;
		UpdateUIDMap(Stack.ReplicationID, Stack.Instance->GetItemID(), Index);
		BroadcastChangeMessage(Stack, /*OldCount=*/ 0, /*NewCount=*/ Stack.StackCount);
		Stack.LastObservedCount = Stack.StackCount;
		Stack.LastObservedSlotIndex = Stack.SlotIndex;
		Stack.LastObservedItemSourceType = Stack.ItemSourceType;
	}
}

void FLyraInventoryList::PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize)
{
	for (int32 Index : ChangedIndices)
	{
		FLyraInventoryEntry& Stack = Entries[Index];
		check(Stack.LastObservedCount != INDEX_NONE);
		BroadcastChangeMessage(Stack, /*OldCount=*/ Stack.LastObservedCount, /*NewCount=*/ Stack.StackCount);
		Stack.LastObservedCount = Stack.StackCount;
		Stack.LastObservedSlotIndex = Stack.SlotIndex;
		Stack.LastObservedItemSourceType = Stack.ItemSourceType;
	}
}

FLyraInventoryEntry& FLyraInventoryList::AddEntryByConfigID(int32 ItemID, const FItemData* ItemData, int32 StackCount, EInventoryChangeReason Reason, EItemSourceType ItemSourceType)
{
	check(ItemID > 0);
	check(OwnerComponent);

	AActor* OwningActor = OwnerComponent->GetOwner();
	check(OwningActor->HasAuthority());

	check(ItemData);

	FLyraInventoryEntry& NewEntry = Entries.AddDefaulted_GetRef();
	NewEntry.Instance = NewObject<ULyraInventoryItemInstance>(OwnerComponent->GetOwner());  //@TODO: Using the actor instead of component as the outer due to UE-127172
	NewEntry.Instance->SetItemID(ItemID);
	NewEntry.StackCount = StackCount;
	NewEntry.InventoryChangeReason = Reason;
	NewEntry.ItemSourceType = ItemSourceType;
	MarkItemDirty(NewEntry);
	UpdateUIDMap(NewEntry.ReplicationID, ItemID, Entries.Num() - 1);
	NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("FLyraInventoryList::AddEntryByConfigID ItemID : %d UID ：%d  StackCount:%d   Reason %d,  ItemSourceType %d"), ItemID, NewEntry.ReplicationID, StackCount, Reason, ItemSourceType);
	ItemData->OnItemInstanceCreated(NewEntry.Instance);
	return NewEntry;
}

int32 FLyraInventoryList::FindFirstIndexByConfigID(int32 ItemID)
{
	const TArray<int32>* UIDList = ItemIDToUIDListMap.Find(ItemID);
	if (nullptr == UIDList || UIDList->IsEmpty()) return INDEX_NONE;
	int32* indexPtr = UIDToIndexMap.Find((*UIDList)[0]);
	if (nullptr == indexPtr)return INDEX_NONE;
	return *indexPtr;
}

int32 FLyraInventoryList::FindLastIndexByConfigID(int32 ItemID)
{
	const TArray<int32>* UIDList = ItemIDToUIDListMap.Find(ItemID);
	if (nullptr == UIDList || UIDList->IsEmpty()) return INDEX_NONE;
	int32* indexPtr = UIDToIndexMap.Find(UIDList->Last());
	if (nullptr == indexPtr)return INDEX_NONE;
	return *indexPtr;
}

void FLyraInventoryList::UpdateUIDMap(int32 ReplicationID, int32 ItemID, int32 Index)
{
	UIDToIndexMap.Add(ReplicationID, Index);
	if (ItemID <= 0) return;
	if (!ItemIDToUIDListMap.Contains(ItemID))
	{
		ItemIDToUIDListMap.Add(ItemID, TArray<int32>());
	}
	ItemIDToUIDListMap[ItemID].Add(ReplicationID);
}

void FLyraInventoryList::OnEntriesChange()
{
	// UIDToIndexMap更新交换后的数据
	for (auto i : TempRemoveIndexList)
	{
		if (!Entries.IsValidIndex(i))  continue;
		UIDToIndexMap.Add(Entries[i].ReplicationID, i);
	}
	TempRemoveIndexList.Empty();
}

void FLyraInventoryList::BroadcastChangeMessage(FLyraInventoryEntry& Entry, int32 OldCount, int32 NewCount)
{	
	FLyraInventoryChangeMessage Message;
	Message.InventoryOwner = OwnerComponent;
	Message.NewCount = NewCount;
	Message.Delta = NewCount - OldCount;
	Message.ItemID = Entry.Instance->GetItemID();
	Message.ReplicationID = Entry.ReplicationID;
	Message.CurChangeReason = Entry.InventoryChangeReason;
	Message.OldSlotIndex = Entry.LastObservedSlotIndex;
	Message.NewSlotIndex = Entry.SlotIndex;
	Message.OldItemSourceType = Entry.LastObservedItemSourceType;
	Message.ItemSourceType = Entry.ItemSourceType;
	NEON_UE_LOG(nullptr, LogNeonItem, Log, TEXT("FLyraInventoryList::BroadcastChangeMessage ItemID : %d UID ：%d  StackCount:%d  Delta : %d  Reason %d,  ItemSourceType %d"), Entry.GetItemID(), Entry.ReplicationID, Entry.StackCount, Message.Delta, Entry.InventoryChangeReason, Entry.ItemSourceType);
	UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(OwnerComponent->GetWorld());
	MessageSystem.BroadcastMessage(TAG_Lyra_Inventory_Message_StackChanged, Message);
	
	// 判断是否需要缓存消息事件
	ULyraInventoryManagerComponent* InventoryManagerComponent = Cast<ULyraInventoryManagerComponent>(OwnerComponent);
	if (IsValid(InventoryManagerComponent))
	{
		InventoryManagerComponent->ClientCacheDoInventoryListMessageEvent(Message);
	}
}


ULyraInventoryItemInstance* FLyraInventoryList::AddEntry(TSubclassOf<ULyraInventoryItemDefinition> ItemDef, int32 StackCount)
{
	ULyraInventoryItemInstance* Result = nullptr;

	check(ItemDef != nullptr);
 	check(OwnerComponent);

	AActor* OwningActor = OwnerComponent->GetOwner();
	check(OwningActor->HasAuthority());


	FLyraInventoryEntry& NewEntry = Entries.AddDefaulted_GetRef();
	NewEntry.Instance = NewObject<ULyraInventoryItemInstance>(OwnerComponent->GetOwner());  //@TODO: Using the actor instead of component as the outer due to UE-127172
	NewEntry.Instance->SetItemDef(ItemDef);
	for (ULyraInventoryItemFragment* Fragment : GetDefault<ULyraInventoryItemDefinition>(ItemDef)->Fragments)
	{
		if (Fragment != nullptr)
		{
			Fragment->OnInstanceCreated(NewEntry.Instance);
		}
	}
	NewEntry.StackCount = StackCount;
	Result = NewEntry.Instance;

	//const ULyraInventoryItemDefinition* ItemCDO = GetDefault<ULyraInventoryItemDefinition>(ItemDef);
	MarkItemDirty(NewEntry);
	UpdateUIDMap(NewEntry.ReplicationID, NewEntry.Instance->GetItemID(), Entries.Num() - 1);
	return Result;
}

void FLyraInventoryList::AddEntry(ULyraInventoryItemInstance* Instance)
{
	unimplemented();
}

void FLyraInventoryList::RemoveEntry(ULyraInventoryItemInstance* Instance, EInventoryChangeReason Reason)
{
	/*
	for (auto EntryIt = Entries.CreateIterator(); EntryIt; ++EntryIt)
	{
		FLyraInventoryEntry& Entry = *EntryIt;
		if (Entry.Instance == Instance)
		{
			EntryIt.RemoveCurrent();
			MarkArrayDirty();
		}
	}
	*/
	for (int32 i = 0; i < Entries.Num(); i++)
	{
		FLyraInventoryEntry& Entry = Entries[i];		
		if (Entry.Instance == Instance)
		{
			RemoveEntryByIndex(i, Reason);
			return;
		}
	}
}

void FLyraInventoryList::AddEntryStackCount(int32 index, int32 AddStackCount, EInventoryChangeReason Reason)
{
	if (!Entries.IsValidIndex(index))
	{
		return;
	}
	// 增加指定元素堆叠数量数量
	FLyraInventoryEntry& NewEntry = Entries[index];
	NewEntry.StackCount += AddStackCount;
	NewEntry.InventoryChangeReason = Reason;

	// 处理道具堆叠后
	ULyraInventoryManagerComponent* InventoryManagerComponent = Cast<ULyraInventoryManagerComponent>(OwnerComponent);
	if (IsValid(InventoryManagerComponent))
	{
		InventoryManagerComponent->OnEntryStackCountChange(NewEntry, AddStackCount, Reason);
	}
	MarkItemDirty(NewEntry);
}

void FLyraInventoryList::SubEntryStackCount(int32 index, int32 SubStackCount, EInventoryChangeReason Reason)
{
	if (!Entries.IsValidIndex(index))
	{
		return;
	}
	// 如果是减少外面判断减的数量少于物品数量,如若不够减可以跳过这步直接remove
	FLyraInventoryEntry& NewEntry = Entries[index];
	NewEntry.StackCount -= SubStackCount;
	NewEntry.InventoryChangeReason = Reason;


	// 处理道具堆叠后
	ULyraInventoryManagerComponent* InventoryManagerComponent = Cast<ULyraInventoryManagerComponent>(OwnerComponent);
	if (IsValid(InventoryManagerComponent))
	{
		InventoryManagerComponent->OnEntryStackCountChange(NewEntry, -SubStackCount, Reason);
	}

	MarkItemDirty(NewEntry);
}

void FLyraInventoryList::RemoveEntryByIndex(int32 index, EInventoryChangeReason Reason)
{
	if (!Entries.IsValidIndex(index))
	{
		return;
	}
	// 移除元素
	Entries[index].InventoryChangeReason = Reason;


	//Entries.RemoveAt(index);
	if (Entries[index].Instance->GetItemID() > 0 && ItemIDToUIDListMap.Contains(Entries[index].Instance->GetItemID()))
	{
		ItemIDToUIDListMap[Entries[index].Instance->GetItemID()].Remove(Entries[index].ReplicationID);
	}

	// 处理通过道具实例移除的前的操作
	ULyraInventoryManagerComponent* InventoryManagerComponent = Cast<ULyraInventoryManagerComponent>(OwnerComponent);
	if (IsValid(InventoryManagerComponent))
	{
		InventoryManagerComponent->OnPreRemoveItemInstance(Entries[index], Reason);
	}

	UIDToIndexMap.Remove(Entries[index].ReplicationID);

	Entries.RemoveAtSwap(index);
	// 如果删除的不是最后一个元素, 那么Index位置的ReplicationID是最后一个元素的。
	// 是最后一个则，删除最后的映射就行了
	if (index < Entries.Num())
	{
		int32 MovedReplicationID = Entries[index].ReplicationID;
		UIDToIndexMap.Add(MovedReplicationID, index);
	}
	MarkArrayDirty();
}

void FLyraInventoryList::SetEntrySlotIndex(int32 index, int32 SlotIndex, EItemSourceType ItemSourceType)
{
	if (!Entries.IsValidIndex(index))
	{
		return;
	}
	int32 OldSlotIndex = Entries[index].SlotIndex;
	EItemSourceType OldItemSourceType = Entries[index].ItemSourceType;
	Entries[index].SlotIndex = SlotIndex;
	Entries[index].ItemSourceType = ItemSourceType;
	// 处理通过道具实例移除的前的操作
	ULyraInventoryManagerComponent* InventoryManagerComponent = Cast<ULyraInventoryManagerComponent>(OwnerComponent);
	if (IsValid(InventoryManagerComponent))
	{
		InventoryManagerComponent->OnEntrySlotIndexChange(Entries[index], OldSlotIndex, SlotIndex, OldItemSourceType, ItemSourceType);
	}
	MarkItemDirty(Entries[index]);
}

ULyraInventoryItemInstance* FLyraInventoryList::GetEntryInstance(int32 index)
{
	if (Entries.IsValidIndex(index))
	{
		return Entries[index].Instance;
	}
	return nullptr;
}

TArray<ULyraInventoryItemInstance*> FLyraInventoryList::GetAllItems() const
{
	TArray<ULyraInventoryItemInstance*> Results;
	Results.Reserve(Entries.Num());
	for (const FLyraInventoryEntry& Entry : Entries)
	{
		if (Entry.Instance != nullptr) //@TODO: Would prefer to not deal with this here and hide it further?
		{
			Results.Add(Entry.Instance);
		}
	}
	return Results;
}

//////////////////////////////////////////////////////////////////////
// ULyraInventoryManagerComponent

ULyraInventoryManagerComponent::ULyraInventoryManagerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, InventoryList(this)
{
	SetIsReplicatedByDefault(true);
}

void ULyraInventoryManagerComponent::BeginPlay()
{
	Super::BeginPlay();
}

void ULyraInventoryManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ULyraInventoryManagerComponent::GetLifetimeReplicatedProps(TArray< FLifetimeProperty >& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, InventoryList);
}

bool ULyraInventoryManagerComponent::CanAddItemDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef, int32 StackCount)
{
	//@TODO: Add support for stack limit / uniqueness checks / etc...
	return true;
}

ULyraInventoryItemInstance* ULyraInventoryManagerComponent::AddItemDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef, int32 StackCount)
{
	ULyraInventoryItemInstance* Result = nullptr;
	if (ItemDef != nullptr)
	{
		Result = InventoryList.AddEntry(ItemDef, StackCount);
		
		if (IsUsingRegisteredSubObjectList() && IsReadyForReplication() && Result)
		{
			AddReplicatedSubObject(Result);
		}
	}
	return Result;
}

void ULyraInventoryManagerComponent::AddItemInstance(ULyraInventoryItemInstance* ItemInstance, EInventoryChangeReason Reason)
{
	InventoryList.AddEntry(ItemInstance);
	if (IsUsingRegisteredSubObjectList() && IsReadyForReplication() && ItemInstance)
	{
		AddReplicatedSubObject(ItemInstance);
	}
}

void ULyraInventoryManagerComponent::RemoveItemInstance(ULyraInventoryItemInstance* ItemInstance, EInventoryChangeReason Reason)
{
	InventoryList.RemoveEntry(ItemInstance, Reason);

	if (ItemInstance && IsUsingRegisteredSubObjectList())
	{
		RemoveReplicatedSubObject(ItemInstance);
	}
}

TArray<ULyraInventoryItemInstance*> ULyraInventoryManagerComponent::GetAllItems() const
{
	return InventoryList.GetAllItems();
}

ULyraInventoryItemInstance* ULyraInventoryManagerComponent::FindFirstItemStackByDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef) const
{
	for (const FLyraInventoryEntry& Entry : InventoryList.Entries)
	{
		ULyraInventoryItemInstance* Instance = Entry.Instance;

		if (IsValid(Instance))
		{
			if (Instance->GetItemDef() == ItemDef)
			{
				return Instance;
			}
		}
	}

	return nullptr;
}

int32 ULyraInventoryManagerComponent::GetTotalItemCountByDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef) const
{
	int32 TotalCount = 0;
	for (const FLyraInventoryEntry& Entry : InventoryList.Entries)
	{
		ULyraInventoryItemInstance* Instance = Entry.Instance;

		if (IsValid(Instance))
		{
			if (Instance->GetItemDef() == ItemDef)
			{
				++TotalCount;
			}
		}
	}

	return TotalCount;
}

bool ULyraInventoryManagerComponent::ConsumeItemsByDefinition(TSubclassOf<ULyraInventoryItemDefinition> ItemDef, int32 NumToConsume)
{
	AActor* OwningActor = GetOwner();
	if (!OwningActor || !OwningActor->HasAuthority())
	{
		return false;
	}

	//@TODO: N squared right now as there's no acceleration structure
	int32 TotalConsumed = 0;
	while (TotalConsumed < NumToConsume)
	{
		if (ULyraInventoryItemInstance* Instance = ULyraInventoryManagerComponent::FindFirstItemStackByDefinition(ItemDef))
		{
			InventoryList.RemoveEntry(Instance);
			++TotalConsumed;
		}
		else
		{
			return false;
		}
	}

	return TotalConsumed == NumToConsume;
}

void ULyraInventoryManagerComponent::ReadyForReplication()
{
	Super::ReadyForReplication();

	// Register existing ULyraInventoryItemInstance
	if (IsUsingRegisteredSubObjectList())
	{
		for (const FLyraInventoryEntry& Entry : InventoryList.Entries)
		{
			ULyraInventoryItemInstance* Instance = Entry.Instance;

			if (IsValid(Instance))
			{
				AddReplicatedSubObject(Instance);
			}
		}
	}
}

ULyraInventoryManagerComponent* ULyraInventoryManagerComponent::FindInventoryManagerComponent(const AActor* Actor)
{
	if (!Actor) return nullptr;
	return Actor->FindComponentByClass<ULyraInventoryManagerComponent>();
}

bool ULyraInventoryManagerComponent::CanAddItemByConfigID(int32 ItemID, int32 StackCount)
{
	//@TODO: Add support for stack limit / uniqueness checks / etc...
	return true;
}

ULyraInventoryItemInstance* ULyraInventoryManagerComponent::AddItemByConfigID(int32 ItemID, int32 StackCount, EInventoryChangeReason Reason, EItemSourceType ItemSourceType)
{
	ULyraInventoryItemInstance* Result = nullptr;
	if (ItemID > 0)
	{
		// 读取道具配置表
		FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemID)));
		const FItemData* ItemData = UDataRegistrySubsystem::Get()->GetCachedItem<FItemData>(ItemRegistryId);
		if (!ItemData)
		{
			// 注册表数据项未缓存, 强制加载
			TWeakObjectPtr<ULyraInventoryManagerComponent> WeakThis = MakeWeakObjectPtr(this);
			UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, ItemID, StackCount, Reason, ItemSourceType](const FDataRegistryAcquireResult& ItemHandle) {
			if (!WeakThis.IsValid())
			{
				return;
			}
			if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
			{
				WeakThis->HandleItemDataLoadedForAddItem(ItemData, ItemID, StackCount, Reason, ItemSourceType);
			}
			// ToDo: 此处应增加异步回调函数, 解决Lambda函数无法设置返回值的不足
			}));
		}
		else
		{
			Result = HandleItemDataLoadedForAddItem(ItemData, ItemID, StackCount, Reason, ItemSourceType);
		}
	}

	return Result;
}

void ULyraInventoryManagerComponent::AddItemByConfigIDWithFunc(int32 ItemID, int32 StackCount, EInventoryChangeReason Reason, EItemSourceType ItemSourceType, TFunction<void(FLyraInventoryEntry&, int32)> AsynFunc)
{
	if (ItemID > 0)
	{
		// 读取道具配置表
		FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemID)));
		const FItemData* ItemData = UDataRegistrySubsystem::Get()->GetCachedItem<FItemData>(ItemRegistryId);
		if (!ItemData)
		{
			// 注册表数据项未缓存, 强制加载
			TWeakObjectPtr<ULyraInventoryManagerComponent> WeakThis = MakeWeakObjectPtr(this);
			UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, ItemID, StackCount, Reason, ItemSourceType, AsynFunc](const FDataRegistryAcquireResult& ItemHandle) {
				if (!WeakThis.IsValid())
				{
					return;
				}
				if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
				{
					WeakThis->HandleItemDataLoadedForAddItem(ItemData, ItemID, StackCount, Reason, ItemSourceType,  AsynFunc);
				}
				}));
		}
		else
		{
			HandleItemDataLoadedForAddItem(ItemData, ItemID, StackCount, Reason, ItemSourceType, AsynFunc);
		}
	}

}

ULyraInventoryItemInstance* ULyraInventoryManagerComponent::HandleItemDataLoadedForAddItem(const FItemData* ItemData, int32 ItemID, int32 StackCount, EInventoryChangeReason Reason, EItemSourceType ItemSourceType, TFunction<void(FLyraInventoryEntry&, int32)> AsynFunc)
{
	if (ItemData)
	{
		FLyraInventoryEntry& Entry = InventoryList.AddEntryByConfigID(ItemID, ItemData, StackCount, Reason, ItemSourceType);
		if (IsValid(Entry.Instance))
		{
			if (AsynFunc)
			{
				AsynFunc(Entry, Entry.ReplicationID);
			}
			// 子对象复制
			if (IsUsingRegisteredSubObjectList() && IsReadyForReplication() && Entry.Instance)
			{
				AddReplicatedSubObject(Entry.Instance);
			}

			// 处理道具新增后
			OnAddItemEntry(Entry, StackCount, Reason);
			return  Entry.Instance;
		}
	}

	return nullptr;
}

void ULyraInventoryManagerComponent::RemoveItemByIndex(int32 Index, EInventoryChangeReason Reason)
{
	ENetMode CNetMode = GetNetMode();
	if (CNetMode >= ENetMode::NM_Client) return;
	ULyraInventoryItemInstance* ItemInstance = InventoryList.Entries[Index].Instance;
	
	InventoryList.RemoveEntryByIndex(Index, Reason);
	if (ItemInstance && IsUsingRegisteredSubObjectList())
	{
		RemoveReplicatedSubObject(ItemInstance);
	}
}

ULyraInventoryItemInstance* ULyraInventoryManagerComponent::FindFirstItemStackByConfigID(int32 ItemID) const
{
	const TArray<int32>* UIDList = InventoryList.ItemIDToUIDListMap.Find(ItemID);
	if (nullptr == UIDList) return nullptr;
	if (!UIDList->IsEmpty())
	{
		const int32* index = InventoryList.UIDToIndexMap.Find(UIDList->operator[](0));
		if (InventoryList.Entries.IsValidIndex(*index))
		{
			return InventoryList.Entries[*index].Instance;
		}
	}
	return nullptr;
}

int32 ULyraInventoryManagerComponent::GetTotalItemCountByConfigID(int32 ItemID, EItemSourceType ItemSourceType) const
{
	int32 TotalCount = 0;
	const TArray<int32>* UIDList = InventoryList.ItemIDToUIDListMap.Find(ItemID);
	if (nullptr == UIDList) return TotalCount;
	for (auto i : *UIDList)
	{
		const int32* index = InventoryList.UIDToIndexMap.Find(i);
		if (nullptr == index) continue;
		if(!InventoryList.Entries.IsValidIndex(*index)) continue;
		if(ItemSourceType != EItemSourceType::None && InventoryList.Entries[*index].ItemSourceType != ItemSourceType) continue;
		TotalCount += InventoryList.Entries[*index].StackCount;
	}
	return TotalCount;
}

void ULyraInventoryManagerComponent::AddItemStackCountByUID(int32 ReplicationID, int32 StackCount, EInventoryChangeReason Reason)
{
	int32* IndexPrt = InventoryList.UIDToIndexMap.Find(ReplicationID);
	if (nullptr == IndexPrt)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::AddItemStackCountByUID Invalid UID UID is: %d"), ReplicationID);
		return;
	}
	int32 Index = *IndexPrt;
	if (!InventoryList.Entries.IsValidIndex(Index))
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::AddItemStackCountByUID Invalid Index Index is: %d"), Index);
		return;
	}
	InventoryList.AddEntryStackCount(Index, StackCount, Reason);
}

void ULyraInventoryManagerComponent::AddItemInstanceStackCount(ULyraInventoryItemInstance* ItemInstance, int32 StackCount)
{
	for (int32 i = 0; i < InventoryList.Entries.Num(); i++)
	{
		// 查找对应ItemInst实例
		if (ItemInstance == InventoryList.Entries[i].Instance)
		{
			InventoryList.AddEntryStackCount(i, StackCount);
			return;
		}
	}
}

bool ULyraInventoryManagerComponent::ConsumeItemsByConfigID(int32 ItemID, int32 NumToConsume, EInventoryChangeReason Reason)
{
	AActor* OwningActor = GetOwner();
	if (!OwningActor || !OwningActor->HasAuthority())
	{
		return false;
	}

	// 待消耗数量大于库存数量, 不进行扣减
	if (NumToConsume > GetTotalItemCountByConfigID(ItemID))
	{
		return false;
	}

	int32 RemainConsumed = NumToConsume;
	TArray<int32> RemoveList;
	const TArray<int32>* UIDList = InventoryList.ItemIDToUIDListMap.Find(ItemID);
	if (nullptr == UIDList) return false;
	// 获得该ItemID对应的实例UID列表
	for (auto i : *UIDList)
	{
		const int32* index = InventoryList.UIDToIndexMap.Find(i);
		if (nullptr == index) continue;
		if (!InventoryList.Entries.IsValidIndex(*index)) continue;
		if (RemainConsumed > InventoryList.Entries[*index].StackCount)
		{// 待消耗数量大于当前道具的库存数量, 则先完整扣除这个, 随后再扣除其他的
			// 添加到待删除列表
			RemoveList.Add(*index);
			RemainConsumed -= InventoryList.Entries[*index].StackCount;
			continue;
		}
		else if(RemainConsumed == InventoryList.Entries[*index].StackCount)
		{// 待消耗数量等于库存数量, 直接删除该Item, 并终止循环
			RemoveList.Add(*index);
			RemainConsumed = 0;
			break;
		}
		else
		{
			// 待消耗数量小于库存数量, 正常扣除
			InventoryList.SubEntryStackCount(*index, RemainConsumed, Reason);
			RemainConsumed = 0;
		}
	}

	// 移除数量为0的Item实例
	if (RemoveList.Num() > 0)
	{
		for (int32 idx=RemoveList.Num()-1; idx >= 0; --idx)
		{
			RemoveItemByIndex(RemoveList[idx], Reason);
		}
	}

	return RemainConsumed == 0;
}

void ULyraInventoryManagerComponent::RemoveItemsByConfigID(int32 ItemID, EInventoryChangeReason Reason)
{
	AActor* OwningActor = GetOwner();
	if (!OwningActor || !OwningActor->HasAuthority())
	{
		return;
	}
	TArray<int32> RemoveList;
	const TArray<int32>* UIDList = InventoryList.ItemIDToUIDListMap.Find(ItemID);
	if (nullptr == UIDList) return;
	for (auto i : *UIDList)
	{
		const int32* index = InventoryList.UIDToIndexMap.Find(i);
		if (nullptr == index) continue;
		if (!InventoryList.Entries.IsValidIndex(*index)) continue;
		RemoveList.Add(*index);
	}
	if (RemoveList.Num() <= 0) return;
	for (int32 idx = RemoveList.Num() - 1; idx >= 0; --idx)
	{
		RemoveItemByIndex(RemoveList[idx], Reason);
	}
}

void ULyraInventoryManagerComponent::RemoveItemByUID(int32 ReplicationID, EInventoryChangeReason Reason)
{
	int32* IndexPrt = InventoryList.UIDToIndexMap.Find(ReplicationID);
	if(nullptr == IndexPrt) return;
	int32 Index = *IndexPrt;
	RemoveItemByIndex(Index, Reason);
}

ULyraInventoryItemInstance* ULyraInventoryManagerComponent::GetItemInstanceByReplicationID(int32 ReplicationID)
{

	int32* IndexPrt = InventoryList.UIDToIndexMap.Find(ReplicationID);
	if (nullptr == IndexPrt)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::GetItemInstanceByReplicationID Invalid UID UID is: %d"), ReplicationID);
		return nullptr;
	}
	int32 Index = *IndexPrt;
	if (!InventoryList.Entries.IsValidIndex(Index))
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::GetItemInstanceByReplicationID Invalid Index  is: %d"), Index);
		return nullptr;
	}
	return InventoryList.Entries[Index].Instance;
}

ULyraInventoryItemInstance* ULyraInventoryManagerComponent::K2_GetItemInstanceByReplicationID(int32 ReplicationID)
{
	return GetItemInstanceByReplicationID(ReplicationID);
}

FLyraInventoryEntry& ULyraInventoryManagerComponent::GetItemEntryByReplicationID(int32 ReplicationID, bool& bResult)
{
	int32* IndexPrt = InventoryList.UIDToIndexMap.Find(ReplicationID);
	//checkf(IndexPrt != nullptr, TEXT("ULyraInventoryManagerComponent::GetItemEntryByReplicationID Invalid UID."));
	if (nullptr == IndexPrt)
	{
		bResult = false;
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::GetItemEntryByReplicationID Invalid UID UID is: %d"), ReplicationID);
		return EmptyInventoryEntry;
	}
	int32 Index = *IndexPrt;

	//checkf(InventoryList.Entries.IsValidIndex(Index), TEXT("ULyraInventoryManagerComponent::GetItemEntryByReplicationID Invalid Index."));

	if (!InventoryList.Entries.IsValidIndex(Index))
	{
		bResult = false;
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::GetItemEntryByReplicationID Invalid Index is: %d"), Index);
		return EmptyInventoryEntry;
	}
	bResult = true;
	return InventoryList.Entries[Index];
}

void ULyraInventoryManagerComponent::SetItemEntrySlotIndex(int32 ReplicationID, int32 SlotIndex, EItemSourceType ItemSourceType)
{
	int32 *IndexPrt = InventoryList.UIDToIndexMap.Find(ReplicationID);
	if (nullptr == IndexPrt)
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::SetItemEntrySlotIndex Invalid UID UID is: %d"), ReplicationID);
		return;
	}
	int32 Index = *IndexPrt;
	if (!InventoryList.Entries.IsValidIndex(Index))
	{
		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::SetItemEntrySlotIndex Invalid Index is: %d"), Index);
		return;
	}
	InventoryList.SetEntrySlotIndex(Index, SlotIndex, ItemSourceType);
}

UNeonBackpackComponent* ULyraInventoryManagerComponent::GetBackpackComponent()
{
	if (!NeonBackpackComponent.IsValid())
	{
		ALyraPlayerState* LPlayerState = Cast<ALyraPlayerState>(GetOwner());
		if (!IsValid(LPlayerState)) return nullptr;
		NeonBackpackComponent = UNeonBackpackComponent::FindNeonBackpackComponent(LPlayerState);
	}
	return NeonBackpackComponent.Get();
}

void ULyraInventoryManagerComponent::SetAllEntryItemExportData(TArray<FDsItemExportData>& DsItemExportDatas)
{
	for (const FLyraInventoryEntry& Entry : InventoryList.Entries)
	{
		ULyraInventoryItemInstance* Instance = Entry.GetItemInstance();
		if (!IsValid(Instance))
		{
			continue;
		}
		int32 ItemID = Instance->GetItemID();
		int32 Duraitity = Instance->GetDuraitity();
		int32 Num = Entry.GetStackCount();

		NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::SetAllEntryItemExportData ItemID: %d, Num: %d, Duraitity: %d"), ItemID, Num, Duraitity);
		DsItemExportDatas.Add(FDsItemExportData{ ItemID , Num ,Duraitity });
	}
}

void ULyraInventoryManagerComponent::NotifyBackpackAddItem(int32 ReplicationID)
{
	UNeonBackpackComponent* BackpackC = GetBackpackComponent();
	if (IsValid(BackpackC) && InventoryList.UIDToIndexMap.Contains(ReplicationID))
	{
		int32 Index = InventoryList.UIDToIndexMap[ReplicationID];
		if (!InventoryList.Entries.IsValidIndex(Index))
		{
			NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::NotifyBackpackAddItem Invalid Index UID: %d"), ReplicationID);
			return;
		}
		BackpackC->OnAddItem(InventoryList.Entries[Index]);
	}
}

void ULyraInventoryManagerComponent::NotifyBackpackRemoveItem(int32 ReplicationID)
{
	UNeonBackpackComponent* BackpackC = GetBackpackComponent();
	if (IsValid(BackpackC) && InventoryList.UIDToIndexMap.Contains(ReplicationID))
	{
		int32 Index = InventoryList.UIDToIndexMap[ReplicationID];
		if (!InventoryList.Entries.IsValidIndex(Index))
		{
			NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("ULyraInventoryManagerComponent::NotifyBackpackRemoveItem Invalid Index UID: %d"), ReplicationID);
			return;
		}
		BackpackC->OnRemoveItem(InventoryList.Entries[Index]);
	}
}

void ULyraInventoryManagerComponent::OnAddItemEntry(const FLyraInventoryEntry& Entry, int32 AddStackCount, EInventoryChangeReason Reason)
{
	NotifyBackpackAddItem(Entry.ReplicationID);
	ServerBroadcastChangeMessage(Entry, 0, Entry.GetStackCount());
}

void ULyraInventoryManagerComponent::OnPreRemoveItemInstance(const FLyraInventoryEntry& Entry, EInventoryChangeReason Reason)
{
	ENetMode CNetMode = GetNetMode();
	if (CNetMode == ENetMode::NM_Client)
	{
		return;
	}
	
	NotifyBackpackRemoveItem(Entry.ReplicationID);
	ServerBroadcastChangeMessage(Entry, Entry.GetStackCount(), 0);
}

void ULyraInventoryManagerComponent::OnEntryStackCountChange(FLyraInventoryEntry& Entry, int32 AddStackCount, EInventoryChangeReason Reason)
{
	UNeonBackpackComponent* BackpackC = GetBackpackComponent();
	if (BackpackC)
	{
		BackpackC->OnChangeItemEntryStackCount(Entry, AddStackCount);
	}
	ServerBroadcastChangeMessage(Entry, Entry.GetStackCount() - AddStackCount, Entry.GetStackCount());
}

void ULyraInventoryManagerComponent::OnEntrySlotIndexChange(FLyraInventoryEntry& Entry, int32 OldSlotIndex, int32 NewSlotIndex, 
	EItemSourceType OldItemSourceType, EItemSourceType NewItemSourceType)
{
	UNeonBackpackComponent* BackpackC = GetBackpackComponent();
	if (BackpackC)
	{
		BackpackC->OnChangeEntrySlotIndex(Entry, OldSlotIndex, NewSlotIndex, OldItemSourceType, NewItemSourceType);
	}
}

void ULyraInventoryManagerComponent::GetItemUIDsByConfigID(int32 ItemID, TArray<int32>& OutList, EItemSourceType ItemSourceType)
{
	const TArray<int32>* UIDList = InventoryList.ItemIDToUIDListMap.Find(ItemID);
	if (nullptr == UIDList) return;
	for (auto i : *UIDList)
	{
		const int32* index = InventoryList.UIDToIndexMap.Find(i);
		if (nullptr == index) continue;
		if (!InventoryList.Entries.IsValidIndex(*index)) continue;
		if (ItemSourceType != EItemSourceType::None && InventoryList.Entries[*index].ItemSourceType != ItemSourceType) continue;
		OutList.Add(i);
	}
}

void ULyraInventoryManagerComponent::ClientCacheDoInventoryListMessageEvent(FLyraInventoryChangeMessage& Message)
{
	UNeonBackpackComponent* BackpackC = GetBackpackComponent();
	if (IsValid(BackpackC))
	{
		if (BackpackC->HasBegunPlay()) return;
	}
	NEON_UE_LOG(this, LogNeonItem, Log, TEXT("FLyraInventoryList::ClientCacheDoInventoryListMessageEvent"));
	ClientCacheInventoryChangeMessages.Add(Message);
}

TArray<FLyraInventoryChangeMessage>& ULyraInventoryManagerComponent::GetInventoryChangeMessageCache()
{
	return ClientCacheInventoryChangeMessages;
}

void ULyraInventoryManagerComponent::ClearInventoryChangeMessageCache()
{
	ClientCacheInventoryChangeMessages.Empty();
}

void ULyraInventoryManagerComponent::OnRep_InventoryList()
{
	InventoryList.OnEntriesChange();
}

bool ULyraInventoryManagerComponent::ReplicateSubobjects(UActorChannel* Channel, class FOutBunch* Bunch, FReplicationFlags* RepFlags)
{
	bool WroteSomething = Super::ReplicateSubobjects(Channel, Bunch, RepFlags);

	for (FLyraInventoryEntry& Entry : InventoryList.Entries)
	{
		ULyraInventoryItemInstance* Instance = Entry.Instance;

		if (Instance && IsValid(Instance))
		{
			WroteSomething |= Channel->ReplicateSubobject(Instance, *Bunch, *RepFlags);
		}
	}

	return WroteSomething;
}

ULyraInventoryItemInstance* ULyraInventoryManagerComponent::GiveItemByItemID(int32 ItemID, int32 StackCount, EInventoryChangeReason Reason, EItemSourceType SourceType)
{
	ULyraInventoryItemInstance* Result = nullptr;
	// 全局Tag
	const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>();
	
	// 判断玩家是否为初次Spawn
	auto IsFirstSpawn = [this]() -> bool
	{
		if (ALyraPlayerState* PS = Cast<ALyraPlayerState>(GetOwner()))
		{
			return PS->IsFirstSpawn();
		}
		return true;
	};

	if (ItemID > 0)
	{
		// 读取道具配置表
		FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemID)));
		const FItemData* ItemData = UDataRegistrySubsystem::Get()->GetCachedItem<FItemData>(ItemRegistryId);
		if (!ItemData)
		{
			// 注册表数据项未缓存, 强制加载
			TWeakObjectPtr<ULyraInventoryManagerComponent> WeakThis = MakeWeakObjectPtr(this);
			UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, 
				ItemID, StackCount, Reason, SourceType, IsFirstSpawn, GlobalTags](const FDataRegistryAcquireResult& ItemHandle) {
				if (!WeakThis.IsValid())
				{
					return;
				}
				if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
				{
					if (IsFirstSpawn() || !GlobalTags || !ItemData->HasStatTag(GlobalTags->ItemTag_RetainOnDeath))
					{
						WeakThis->AddItemByConfigID(ItemID, StackCount, Reason, SourceType);
					}
				}
				// ToDo: 此处应增加异步回调函数, 解决Lambda函数无法设置返回值的不足
			}));
		}
		else
		{
			if (IsFirstSpawn() || !GlobalTags || !ItemData->HasStatTag(GlobalTags->ItemTag_RetainOnDeath))
			{
				Result = AddItemByConfigID(ItemID, StackCount, Reason, SourceType);
			}
			else
			{
				// 直接在仓库查找对应ItemID的道具, 作为返回值
				Result = FindFirstItemStackByConfigID(ItemID);
			}
		}
	}

	return Result;
}

void ULyraInventoryManagerComponent::GiveItemByItemIDWithFunc(int32 ItemID, int32 StackCount, const TFunction<void(ULyraInventoryItemInstance*)>& AsynFunc)
{
	if (ItemID > 0)
	{
		// 读取道具配置表
		FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemID)));
		const FItemData* ItemData = UDataRegistrySubsystem::Get()->GetCachedItem<FItemData>(ItemRegistryId);
		if (!ItemData)
		{
			// 注册表数据项未缓存, 强制加载
			TWeakObjectPtr<ULyraInventoryManagerComponent> WeakThis = MakeWeakObjectPtr(this);
			UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, ItemID, StackCount, AsynFunc](const FDataRegistryAcquireResult& ItemHandle) {
				if (!WeakThis.IsValid())
				{
					return;
				}
				if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
				{
					NEON_UE_LOG(nullptr, LogNeonSkill, Log, TEXT("GiveItemByItemIDWithFunc, ItemID: %d"), ItemData->ItemID);
					WeakThis->GiveItemByItemIDInner(ItemID, StackCount, ItemData, AsynFunc);
				}
			}));
		}
		else
		{
			GiveItemByItemIDInner(ItemID, StackCount, ItemData, AsynFunc);
		}
	}
}

void ULyraInventoryManagerComponent::GiveItemByItemIDInner(int32 ItemID, int32 StackCount, const FItemData* ItemData, const TFunction<void(ULyraInventoryItemInstance*)>& AsynFunc)
{
	if (!ItemData)
	{
		return;
	}

	// 全局Tag配置
	const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>();

	// 判断玩家是否为初次Spawn
	auto IsFirstSpawn = [this]() -> bool
	{
		if (ALyraPlayerState* PS = Cast<ALyraPlayerState>(GetOwner()))
		{
			return PS->IsFirstSpawn();
		}
		return true;
	};

	ULyraInventoryItemInstance* ItemInst;
	if (IsFirstSpawn())
	{
		// 死亡重生时重置的道具
		NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("GiveItemByItemIDInner !GlobalTags=%s !HasRetainOnDeath=%s"), !GlobalTags ? TEXT("True") : TEXT("False"), !ItemData->HasStatTag(GlobalTags->ItemTag_RetainOnDeath) ? TEXT("True") : TEXT("False"));
		ItemInst = AddItemByConfigID(ItemID, StackCount);
	}
	else
	{
		// 死亡重生不清理的道具, 直接在装备管理器查找对应ItemID的道具
		ItemInst = FindFirstItemStackByConfigID(ItemID);
		NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("Respawn not clean, ItemID:%d, ItemInst:%s"), ItemID, *GetNameSafe(ItemInst));
		
		if (!ItemInst)
		{
			// 兜底逻辑: 装备管理器查找不到则再次增加
			ItemInst = AddItemByConfigID(ItemID, StackCount);
			NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("Try AddItem twice, ItemID:%d, ItemInst:%s"), ItemID, *GetNameSafe(ItemInst));
		}
	}

	// 调用Lamdba业务函数
	if (AsynFunc)
	{
		NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("GiveItemByItemIDInner, ItemID:%d, ItemInst:%s"), ItemID, *GetNameSafe(ItemInst));
		AsynFunc(ItemInst);
	}
}

void ULyraInventoryManagerComponent::ServerBroadcastChangeMessage(const FLyraInventoryEntry& Entry, int32 OldCount, int32 NewCount)
{
	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (!IsValid(ItemGlobalGameSetting)) return;
	FLyraInventoryChangeMessage Message;
	Message.InventoryOwner = this;
	Message.NewCount = NewCount;
	Message.Delta = NewCount - OldCount;
	Message.ItemID = Entry.Instance->GetItemID();
	Message.ReplicationID = Entry.ReplicationID;
	Message.CurChangeReason = Entry.InventoryChangeReason;
	Message.OldSlotIndex = Entry.LastObservedSlotIndex;
	Message.NewSlotIndex = Entry.SlotIndex;
	Message.OldItemSourceType = Entry.LastObservedItemSourceType;
	Message.ItemSourceType = Entry.ItemSourceType;

	UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(GetWorld());
	MessageSystem.BroadcastMessage(ItemGlobalGameSetting->Inventory_Message_ItemChanged, Message);
}

//////////////////////////////////////////////////////////////////////
//

// UCLASS(Abstract)
// class ULyraInventoryFilter : public UObject
// {
// public:
// 	virtual bool PassesFilter(ULyraInventoryItemInstance* Instance) const { return true; }
// };

// UCLASS()
// class ULyraInventoryFilter_HasTag : public ULyraInventoryFilter
// {
// public:
// 	virtual bool PassesFilter(ULyraInventoryItemInstance* Instance) const { return true; }
// };


