// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraEquipmentManagerComponent.h"

#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/ActorChannel.h"
#include "LyraEquipmentDefinition.h"
#include "LyraEquipmentInstance.h"
#include "Net/UnrealNetwork.h"
#include "Item/ItemData.h"
#include "DataRegistrySubsystem.h"
#include "LyraGameplayAbility_FromEquipment.h"
#include "NeonEquipmentBaseBarComponent.h"
#include "TimerManager.h"
#include "AI/Character/NeonAICharacter.h"
#include "Animation/AnimInstance.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Weapons/NeonEquipmentShowActor.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"


DEFINE_LOG_CATEGORY(NeonEquipmentLog);


#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraEquipmentManagerComponent)

class FLifetimeProperty;
struct FReplicationFlags;

bool FNeonEquipmentDataInfo::SetAllGABarAcitve(ULyraAbilitySystemComponent* ASC,bool bActive)
{
	int32 SuccessCount = 0;
	if (!ASC)
	{
		return false;
	}
	
	for (const FGameplayAbilitySpecHandle& Handle : GrantedHandles.GetAbilitySpecHandles())
	{
		if (FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromHandle(Handle))
		{
			if (ULyraGameplayAbility* GAInstance = Cast<ULyraGameplayAbility>(Spec->GetPrimaryInstance()))
			{
				if (ULyraGameplayAbility_FromEquipment* EquipmentIntanceGAInstance = Cast<ULyraGameplayAbility_FromEquipment>(GAInstance))
				{
					EquipmentIntanceGAInstance -> SetBarActive(bActive);
					if (EquipmentIntanceGAInstance -> GetActivationPolicy() == ELyraAbilityActivationPolicy::OnSpawn)
					{
						if (bActive)
						{
							EquipmentIntanceGAInstance->TryActivateAbilityOnSpawn(EquipmentIntanceGAInstance -> GetCurrentActorInfo(),
								*Spec);
						}
						else
						{
							EquipmentIntanceGAInstance->K2_EndAbility();
						}
					}
					SuccessCount++;
				}
			}
		}
	}
	return SuccessCount >= HandlesCount;
}

bool FNeonEquipmentDataInfo::operator==(const FNeonEquipmentDataInfo& Other) const
{
	return Instance.Get() == Other.Instance.Get();
}

//////////////////////////////////////////////////////////////////////
// FLyraAppliedEquipmentEntry
FString FNeonEquipmentStackEntry::GetDebugString() const
{
	return FString::Printf(
		TEXT(
			"Source:%d Instance:%s,ItemInstance:%s,EquipBarComponent:%s,BarActiveSlotIndex:%d"),
		Source,*GetNameSafe(Instance), *GetNameSafe(ItemInstance), *GetNameSafe(EquipBarComponent.Get()),
		BarActiveSlotIndex);
}

bool FNeonEquipmentStackEntry::operator==(const FNeonEquipmentStackEntry& Other) const
{
	if (Instance != Other.Instance)
	{
		return false;
	}
	return true;
}

bool FNeonEquipmentStackEntry::operator!=(const FNeonEquipmentStackEntry& Other) const
{
	return !(*this == Other);
}

ULyraEquipmentInstance* FNeonEquipmentStack::PushEquipment(ENeonEquipmentStackSource Source,
                                                           UNeonEquipmentBaseBarComponent* EquipBarComponent,
                                                           int32 BarActiveSlotIndex,
                                                           ULyraInventoryItemInstance* ItemInst,
                                                           ULyraEquipmentInstance* EquipInstance)
{
	check(OwnerComponent);
	
	// 先卸载当前激活的装备
	if (!Stack.IsEmpty())
	{
		FNeonEquipmentStackEntry& TopEntry = Stack.Last();
		if (TopEntry.Instance)
		{
			UnequipSingleEntryItem(TopEntry);
		}
	}

	//max detect
	if (Stack.Num() >= MaxStackSize && MaxStackSize > 1)
	{
		Stack.RemoveAt(0);
	}


	// 添加新装备到栈顶
	FNeonEquipmentStackEntry& NewEntry = Stack.AddDefaulted_GetRef();
	NewEntry.Instance = EquipInstance;
	NewEntry.Source = Source;
	NewEntry.ItemInstance = ItemInst;
	NewEntry.EquipBarComponent = EquipBarComponent;
	NewEntry.BarActiveSlotIndex = BarActiveSlotIndex;

	EquipSingleEntryItem(NewEntry);
	
	NEON_UE_LOG(OwnerComponent->GetOwner(),LogNeonEquipment, Log, TEXT("Equipment Stack Push - StackID:%d DebugString:%s"),
	       StackID, *NewEntry.GetDebugString());

	return NewEntry.Instance;
}

void FNeonEquipmentStack::PopEquipment(ENeonEquipmentStackSource Source)
{
	// 从栈中查找并移除指定来源的装备
	for (int32 i = Stack.Num() - 1; i >= 0; --i)
	{
		if (Stack[i].Source == Source)
		{
			// 如果是栈顶装备,先卸载它
			bool bIsTopEntry = i == Stack.Num() - 1;
			if (bIsTopEntry)
			{
				UnequipSingleEntryItem(Stack[i]);
			}
			if (!OwnerComponent)
			{
				continue;
			}
			NEON_UE_LOG(OwnerComponent->GetOwner(),LogNeonEquipment, Log, TEXT("Equipment Stack Pop - StackID:%d DebugString:%s"), StackID,
			       *Stack[i].GetDebugString());

			Stack.RemoveAt(i);
			
			// 如果pop的是栈顶装备 并且还有其他装备,装备新的栈顶装备
			if (bIsTopEntry && !Stack.IsEmpty())
			{
				FNeonEquipmentStackEntry& NewTopEntry = Stack.Last();
				EquipSingleEntryItem(NewTopEntry);

				NEON_UE_LOG(OwnerComponent->GetOwner(),LogNeonEquipment, Log, TEXT("Equipment Stack Reequip -StackID:%d DebugString:%s"),
				       StackID, *NewTopEntry.GetDebugString());
			}
			
			break;
		}
	}
}

ULyraEquipmentInstance* FNeonEquipmentStack::EquipSingleEntryItem(FNeonEquipmentStackEntry& Entry)
{
	// check(Entry.Instance != nullptr);
	
	//刷新bar状态
	if (Entry.EquipBarComponent.IsValid())
	{
		Entry.EquipBarComponent->RefreshEquipItemState(Entry.BarActiveSlotIndex, Entry.Instance);
	}
	
	// 装备新装备
	if (Entry.Instance)
	{
		Entry.Instance->SlotIndex = Entry.BarActiveSlotIndex;
	}
	
	// Entry.Instance->OnEquipped();

	// 设置ItemInstance
	// if (Entry.ItemInstance)
	// {
	// 	Entry.Instance->SetInstigator(Entry.ItemInstance);
	// }

	//添加instance到复制数组
	// OwnerComponent -> AddEquipItemToReplicateList(StackID,Entry.Instance,Entry.EquipmentDefinition);
	//
	// 添加子对象到待复制列表
	// if (OwnerComponent -> IsUsingRegisteredSubObjectList() && OwnerComponent -> IsReadyForReplication())
	// {
	// 	OwnerComponent ->AddReplicatedSubObject(Entry.Instance);
	// }
	if (OwnerComponent)
	{
		
	NEON_UE_LOG(OwnerComponent->GetOwner(),LogNeonEquipment,  Log, TEXT("Equipment Stack EquipTop - StackID:%d DebugString:%s"),
	       StackID, *Entry.GetDebugString());
	}

	return Entry.Instance;
}

ULyraEquipmentInstance* FNeonEquipmentStack::GetActiveEquipment() const
{
	return !Stack.IsEmpty() ? Stack.Last().Instance : nullptr;
}

ENeonEquipmentStackSource FNeonEquipmentStack::GetActiveSource() const
{
	return !Stack.IsEmpty() ? Stack.Last().Source : ENeonEquipmentStackSource::None;
}

FNeonEquipmentStackEntry FNeonEquipmentStack::GetTopEntryCopy() const
{
	return !Stack.IsEmpty() ? Stack.Last() : FNeonEquipmentStackEntry();
}

void FNeonEquipmentStack::Clear(ENeonEquipmentClearStackSource ClearStackSource)
{
	if (!Stack.IsEmpty())
	{
		FNeonEquipmentStackEntry& TopEntry = Stack.Last();
		if (TopEntry.Instance)
		{
			UnequipSingleEntryItem(TopEntry);
		}
		Stack.Empty();
		if (OwnerComponent)
		{
			NEON_UE_LOG(OwnerComponent->GetOwner(),LogNeonEquipment,  Log, TEXT("Equipment Stack Clear - StackID:%d Source:%d"),
		       StackID, ClearStackSource);
		}
	}
}


void FNeonEquipmentStack::UnequipSingleEntryItem(FNeonEquipmentStackEntry& Entry)
{
	if (OwnerComponent)
	{
		NEON_UE_LOG(OwnerComponent->GetOwner(),LogNeonEquipment,  Log, TEXT("Equipment Stack Unequip -StackID:%d DebugString:%s"),
			   StackID, *Entry.GetDebugString());
	}
	
	//通知bar清理状态
	if (Entry.EquipBarComponent.IsValid())
	{
		Entry.EquipBarComponent->RefreshUnequipItemState();
	}
	
	if (Entry.Instance)
	{
		// 卸载装备
		// Entry.Instance->OnUnequipped();

		// //删除attach实例
		// Entry.Instance->DestroyEquipmentActors();
		
		//隐藏实例
		// if (ANeonEquipmentShowActor* ShowActor =Cast<ANeonEquipmentShowActor>(Entry.Instance->GetShowActor()))
		// {
		// 	if (USkeletalMeshComponent* SkeletalMeshComponent = ShowActor -> GetShowSkeletalMesh())
		// 	{
		// 		SkeletalMeshComponent -> SetVisibility(false,true);
		// 	}
		// }
		
		//将instance从复制列表移除
		// OwnerComponent -> RemoveEquipItemFromReplicateList(StackID,Entry.Instance);

		// Entry.Instance = nullptr;
	}
}

ULyraAbilitySystemComponent* FNeonEquipmentStack::GetAbilitySystemComponent() const
{
	check(OwnerComponent);
	AActor* OwningActor = OwnerComponent->GetOwner();
	return Cast<ULyraAbilitySystemComponent>(UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwningActor));
}

FString FLyraAppliedEquipmentEntry::GetDebugString() const
{
	return FString::Printf(TEXT("%s of %s"), *GetNameSafe(Instance), *GetNameSafe(EquipmentDefinition.Get()));
}

//////////////////////////////////////////////////////////////////////
// FLyraEquipmentList

void FLyraEquipmentList::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
	for (int32 Index : RemovedIndices)
	{
		const FLyraAppliedEquipmentEntry& Entry = Entries[Index];
		if (Entry.Instance != nullptr)
		{
			Entry.Instance->OnUnequipped();
			if (OwnerComponent)
			{
				NEON_UE_LOG(OwnerComponent->GetOwner(),LogNeonEquipment,  Log, TEXT("Equipment List PreReplicatedRemove OnUnequipped -DebugString:%s"),*Entry.GetDebugString());
			}
		}
	}
}

void FLyraEquipmentList::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	for (int32 Index : AddedIndices)
	{
		const FLyraAppliedEquipmentEntry& Entry = Entries[Index];
		if (Entry.Instance != nullptr)
		{
			Entry.Instance->OnEquipped();
			if (OwnerComponent)
			{
				NEON_UE_LOG(OwnerComponent->GetOwner(),LogNeonEquipment,  Log, TEXT("Equipment List PostReplicatedAdd OnEquipped  -DebugString:%s"),*Entry.GetDebugString());
			}
		}
	}
}

void FLyraEquipmentList::PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize)
{
	// 	for (int32 Index : ChangedIndices)
	// 	{
	// 		const FGameplayTagStack& Stack = Stacks[Index];
	// 		TagToCountMap[Stack.Tag] = Stack.StackCount;
	// 	}
}

ULyraAbilitySystemComponent* FLyraEquipmentList::GetAbilitySystemComponent() const
{
	check(OwnerComponent);
	AActor* OwningActor = OwnerComponent->GetOwner();
	return Cast<ULyraAbilitySystemComponent>(UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwningActor));
}

ULyraEquipmentInstance* FLyraEquipmentList::AddEntry(TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition,
                                                     bool bGrantAbility)
{
	ULyraEquipmentInstance* Result = nullptr;

	check(EquipmentDefinition != nullptr);
	check(OwnerComponent);
	check(OwnerComponent->GetOwner()->HasAuthority());

	const ULyraEquipmentDefinition* EquipmentCDO = GetDefault<ULyraEquipmentDefinition>(EquipmentDefinition);

	TSubclassOf<ULyraEquipmentInstance> InstanceType = EquipmentCDO->InstanceType;
	if (InstanceType == nullptr)
	{
		InstanceType = ULyraEquipmentInstance::StaticClass();
	}

	FLyraAppliedEquipmentEntry& NewEntry = Entries.AddDefaulted_GetRef();
	NewEntry.EquipmentDefinition = EquipmentDefinition;
	NewEntry.Instance = NewObject<ULyraEquipmentInstance>(OwnerComponent->GetOwner(), InstanceType);
	//@TODO: Using the actor instead of component as the outer due to UE-127172
	Result = NewEntry.Instance;

	ULyraAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (ASC && bGrantAbility)
	{
		for (const TObjectPtr<const ULyraAbilitySet>& AbilitySet : EquipmentCDO->AbilitySetsToGrant)
		{
			AbilitySet->GiveToAbilitySystem(ASC, /*inout*/ &NewEntry.GrantedHandles, Result);
		}
	}
	else
	{
		//@TODO: Warning logging?
	}

	Result->SpawnEquipmentActors(EquipmentCDO->ActorsToSpawn);


	MarkItemDirty(NewEntry);

	return Result;
}

void FLyraEquipmentList::RemoveEntry(ULyraEquipmentInstance* Instance)
{
	for (auto EntryIt = Entries.CreateIterator(); EntryIt; ++EntryIt)
	{
		FLyraAppliedEquipmentEntry& Entry = *EntryIt;
		if (Entry.Instance == Instance)
		{
			if (ULyraAbilitySystemComponent* ASC = GetAbilitySystemComponent())
			{
				Entry.GrantedHandles.TakeFromAbilitySystem(ASC);
			}

			Instance->DestroyEquipmentActors();


			EntryIt.RemoveCurrent();
			MarkArrayDirty();
		}
	}
}

void FLyraEquipmentList::AddEntryOnlyForReplicate(TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition,
	ULyraEquipmentInstance* Instance)
{
	check(Instance != nullptr);
	check(OwnerComponent);
	check(OwnerComponent->GetOwner()->HasAuthority());
	
	FLyraAppliedEquipmentEntry& NewEntry = Entries.AddDefaulted_GetRef();
	NewEntry.EquipmentDefinition = EquipmentDefinition;
	NewEntry.Instance = Instance;
	
	MarkItemDirty(NewEntry);
}

//////////////////////////////////////////////////////////////////////
// ULyraEquipmentManagerComponent

ULyraEquipmentManagerComponent::ULyraEquipmentManagerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
	bWantsInitializeComponent = true;

	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.bCanEverTick = true;
}

void ULyraEquipmentManagerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	SharedParams.Condition = COND_None;
	SharedParams.RepNotifyCondition = ELifetimeRepNotifyCondition::REPNOTIFY_Always;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MainHandSlotEquipmentInstances, SharedParams);
}

bool ULyraEquipmentManagerComponent::ReplicateSubobjects(UActorChannel* Channel, class FOutBunch* Bunch,
                                                         FReplicationFlags* RepFlags)
{
	bool WroteSomething = Super::ReplicateSubobjects(Channel, Bunch, RepFlags);

	// UEnum* EnumPtr = StaticEnum<ENeonEquipmentStackID>();
	// if (ensure(EnumPtr))
	// {
	// 	for (int32 i = 0; i < EnumPtr->NumEnums() - 1; ++i) // -1 to skip the implicit _MAX
	// 	{
	// 		ENeonEquipmentStackID StackID = static_cast<ENeonEquipmentStackID>(i);
	// 		if (FLyraEquipmentList* List = GetEquipmentReplicateList(StackID))
	// 		{
	// 			for (FLyraAppliedEquipmentEntry& Entry : List -> Entries)
	// 			{
	// 				ULyraEquipmentInstance* Instance = Entry.Instance;
	//
	// 				if (IsValid(Instance))
	// 				{
	// 					WroteSomething |= Channel->ReplicateSubobject(Instance, *Bunch, *RepFlags);
	// 				}
	// 			}
	// 		}
	// 	}
	// }

	for (int32 i = 0; i < MainHandSlotEquipmentInstances.Num(); ++i)
	{
		FNeonEquipmentDataInfo& DataInfo = MainHandSlotEquipmentInstances[i];
		if (DataInfo.Instance.Get())
		{
			WroteSomething |= Channel->ReplicateSubobject(DataInfo.Instance, *Bunch, *RepFlags);
		}
	}	

	return WroteSomething;
}

void ULyraEquipmentManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearAllItemFromSlotWhenDestroy();
	Super::EndPlay(EndPlayReason);
}


void ULyraEquipmentManagerComponent::InitializeComponent()
{
	Super::InitializeComponent();
	InitEquipmentStacks();
}

void ULyraEquipmentManagerComponent::UninitializeComponent()
{
	ClearAllStack(ENeonEquipmentClearStackSource::EndPlay);
	ClearAllUnEquipTimerHandle();
	Super::UninitializeComponent();
}

void ULyraEquipmentManagerComponent::ReadyForReplication()
{
	Super::ReadyForReplication();

	// auto AddReplicatedInstances = [this](const TArray<FLyraAppliedEquipmentEntry>& Entries)
	// {
	// 	for (const FLyraAppliedEquipmentEntry& Entry : Entries)
	// 	{
	// 		ULyraEquipmentInstance* Instance = Entry.Instance;
	//
	// 		if (IsValid(Instance))
	// 		{
	// 			AddReplicatedSubObject(Instance);
	// 		}
	// 	}
	// };

	// Register existing LyraEquipmentInstances
	if (IsUsingRegisteredSubObjectList())
	{
		// UEnum* EnumPtr = StaticEnum<ENeonEquipmentStackID>();
		// if (ensure(EnumPtr))
		// {
		// 	for (int32 i = 0; i < EnumPtr->NumEnums() - 1; ++i) // -1 to skip the implicit _MAX
		// 	{
		// 		ENeonEquipmentStackID StackID = static_cast<ENeonEquipmentStackID>(i);
		// 		if (FLyraEquipmentList* List = GetEquipmentReplicateList(StackID))
		// 		{
		// 			AddReplicatedInstances(List -> Entries);
		// 		}
		// 	}
		// }
		
		for (int32 i = 0; i < MainHandSlotEquipmentInstances.Num(); ++i)
		{
			FNeonEquipmentDataInfo& DataInfo = MainHandSlotEquipmentInstances[i];
			if (DataInfo.Instance.Get())
			{
				AddReplicatedSubObject(DataInfo.Instance);
			}
		}	
		
	}
}

ULyraEquipmentInstance* ULyraEquipmentManagerComponent::GetFirstInstanceOfType(
	TSubclassOf<ULyraEquipmentInstance> InstanceType)
{
	// for (FLyraAppliedEquipmentEntry& Entry : MainHandEquipmentList.Entries)
	// {
	// 	if (ULyraEquipmentInstance* Instance = Entry.Instance)
	// 	{
	// 		if (Instance->IsA(InstanceType))
	// 		{
	// 			return Instance;
	// 		}
	// 	}
	// }
	//
	// return nullptr;

	return MainHandActiveEquipmentInstance.Get();
}

TArray<ULyraEquipmentInstance*> ULyraEquipmentManagerComponent::GetEquipmentInstancesOfType(
	TSubclassOf<ULyraEquipmentInstance> InstanceType) const
{
	TArray<ULyraEquipmentInstance*> Results;
	// for (const FLyraAppliedEquipmentEntry& Entry : MainHandEquipmentList.Entries)
	// {
	// 	if (ULyraEquipmentInstance* Instance = Entry.Instance)
	// 	{
	// 		if (Instance->IsA(InstanceType))
	// 		{
	// 			Results.Add(Instance);
	// 		}
	// 	}
	// }
	if (IsValid(MainHandActiveEquipmentInstance))
	{
		if (MainHandActiveEquipmentInstance -> IsA(InstanceType))
		{
			Results.Add(MainHandActiveEquipmentInstance.Get());
		}
	}
	return Results;
}

ULyraEquipmentInstance* ULyraEquipmentManagerComponent::Client_PushEquipment_Implementation(
	ENeonEquipmentStackID StackId, ENeonEquipmentStackSource Source, UNeonEquipmentBaseBarComponent* EquipBarComponent,
	int32 BarActiveSlotIndex, ULyraInventoryItemInstance* ItemInst, ULyraEquipmentInstance* EquipmentInstance,bool ForceChangeOldToBack)
{
	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Cast<ALyraCharacter>(GetOwner())))
	{
		NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Warning, TEXT("Client_PushEquipment_Implementation is not standalone or autonomous proxy StackId[%d] Source[%d] EquipBarComponent[%s] BarActiveSlotIndex[%d] ItemInst[%s]"),
			StackId, Source, *GetNameSafe(EquipBarComponent), BarActiveSlotIndex, *GetNameSafe(ItemInst))
		return nullptr;
	}
	
	if (!IsValid(EquipmentInstance))
	{
		NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Warning, TEXT("Client_PushEquipment_Implementation EquipmentInstance is not valid StackId[%d] Source[%d] EquipBarComponent[%s] BarActiveSlotIndex[%d] ItemInst[%s]"),
			StackId, Source, *GetNameSafe(EquipBarComponent), BarActiveSlotIndex, *GetNameSafe(ItemInst))
		return nullptr;
	}

	//先通知服务器,因为有OnSpawn的预测GA，需要服务器的先激活，客户端才能成功激活 
	ClientToServer_PushEquipment(StackId, Source, EquipBarComponent, BarActiveSlotIndex, ItemInst,EquipmentInstance,ForceChangeOldToBack);
	ULyraEquipmentInstance* Result = PushEquipment(StackId, Source, EquipBarComponent, BarActiveSlotIndex, ItemInst,EquipmentInstance,ForceChangeOldToBack);
	return Result;
}

void ULyraEquipmentManagerComponent::ClientToServer_PushEquipment_Implementation(
	ENeonEquipmentStackID StackId, ENeonEquipmentStackSource Source, UNeonEquipmentBaseBarComponent* EquipBarComponent,
	int32 BarActiveSlotIndex, ULyraInventoryItemInstance* ItemInst, ULyraEquipmentInstance* EquipmentInstance,bool ForceChangeOldToBack)
{
	PushEquipment(StackId, Source, EquipBarComponent, BarActiveSlotIndex, ItemInst,EquipmentInstance,ForceChangeOldToBack);
	UpdateMainHandSlotEquipmentInstances(ForceChangeOldToBack);
}

void ULyraEquipmentManagerComponent::ServerToClient_PushEquipment_Implementation(ENeonEquipmentStackID StackId,
	ENeonEquipmentStackSource Source, UNeonEquipmentBaseBarComponent* EquipBarComponent, int32 BarActiveSlotIndex,
	ULyraInventoryItemInstance* ItemInst, ULyraEquipmentInstance* EquipmentInstance)
{
	Client_PushEquipment(StackId, Source, EquipBarComponent, BarActiveSlotIndex, ItemInst,EquipmentInstance);
}

ULyraEquipmentInstance* ULyraEquipmentManagerComponent::BotPushEquipment_Implementation(ENeonEquipmentStackID StackId,
	ENeonEquipmentStackSource Source, UNeonEquipmentBaseBarComponent* EquipBarComponent, int32 BarActiveSlotIndex,
	ULyraInventoryItemInstance* ItemInst, ULyraEquipmentInstance* EquipmentInstance)
{
	ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
	if (IsValid(OwnerCharacter) && OwnerCharacter->HasAuthority() && OwnerCharacter->IsBotControlled())
	{
		ULyraEquipmentInstance* Result = PushEquipment(StackId, Source, EquipBarComponent, BarActiveSlotIndex, ItemInst,EquipmentInstance);
		UpdateMainHandSlotEquipmentInstances();
		return Result;
	}
	return nullptr;
}


ULyraEquipmentInstance* ULyraEquipmentManagerComponent::AIPushEquipment_Implementation(
	ENeonEquipmentStackID StackId, ENeonEquipmentStackSource Source, UNeonEquipmentBaseBarComponent* EquipBarComponent,
	int32 BarActiveSlotIndex, ULyraInventoryItemInstance* ItemInst, ULyraEquipmentInstance* EquipmentInstance)
{
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetOwner());
	if (IsValid(AICharacter) && AICharacter->HasAuthority())
	{
		ULyraEquipmentInstance* Result = PushEquipment(StackId, Source, EquipBarComponent, BarActiveSlotIndex, ItemInst,
		                                               EquipmentInstance);
		UpdateMainHandSlotEquipmentInstances();
		return Result;
	}
	return nullptr;
}

ULyraEquipmentInstance* ULyraEquipmentManagerComponent::PushEquipment(ENeonEquipmentStackID StackId,
                                                                      ENeonEquipmentStackSource Source,
                                                                      UNeonEquipmentBaseBarComponent* EquipBarComponent,
                                                                      int32 BarActiveSlotIndex,
                                                                      ULyraInventoryItemInstance* ItemInst,
                                                                      ULyraEquipmentInstance* EquipmentInstance,
                                                                      bool ForceChangeOldToBack)
{
	ULyraEquipmentInstance* Result = nullptr;

	if (FNeonEquipmentStack* Stack = GetEquipmentStack(StackId))
	{
		Result = Stack->PushEquipment(Source, EquipBarComponent, BarActiveSlotIndex, ItemInst, EquipmentInstance);

		if (StackId == ENeonEquipmentStackID::MainHand)
		{
			SetMainHandActiveEquipmentInstance(Result,ForceChangeOldToBack);
		}
		
		// 通知栈变化
		OnEquipmentStackChanged.Broadcast(StackId, Source);
	}

	return Result;
}

void ULyraEquipmentManagerComponent::ContinuePopUntilGetAValidInstance_Implementation(ENeonEquipmentStackID StackID)
{
	if (FNeonEquipmentStack* Stack = GetEquipmentStack(StackID))
	{
		while (Stack -> Stack.Num() > 0)
		{
			FNeonEquipmentStackEntry StackTopEntry = Stack -> GetTopEntryCopy();
			if (GetBarEquipmentIntance(StackTopEntry.EquipBarComponent.Get(), StackTopEntry.BarActiveSlotIndex) != nullptr)
			{
				break;
			}

			int32 PrePopStackNum = Stack->Stack.Num();

			NEON_UE_LOG(GetOwner(),LogNeonEquipment, Log, TEXT("Pop Not Vaild Stack Entry! StackId[%d] Source[%d] EquipBarComponent[%s] BarActiveSlotIndex[%d] ItemInst[%s]"),
				StackID, StackTopEntry.Source, *GetNameSafe(StackTopEntry.EquipBarComponent.Get()), StackTopEntry.BarActiveSlotIndex, *GetNameSafe(StackTopEntry.ItemInstance.Get()));
			
			Client_PopEquipment(StackID, StackTopEntry.Source, false);

			//虽然不大可能
			if (Stack->Stack.Num() >= PrePopStackNum)
			{
				NEON_UE_LOG(GetOwner(),LogNeonEquipment, Error, TEXT("PopEquipment did not remove item, possible dead loop!"));
				break; // 避免死循环
			}
		}
		if (Stack -> Stack.Num() <= 0)
		{
			ChangePlayerToEmptyHand();
			NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Log, TEXT("Pop Not Vaild Stack Entry!  Stack Empty ChangeToEmptyHand"));
		}	}

}

void ULyraEquipmentManagerComponent::Client_PopEquipment_Implementation(ENeonEquipmentStackID StackId,
                                                                        ENeonEquipmentStackSource Source,
                                                                        bool bNeedCheckValid,bool ForceChangeOldToBack)
{
	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Cast<ALyraCharacter>(GetOwner())))
	{
		NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Warning, TEXT("Client_PopEquipment_Implementation is not standalone or autonomous proxy"))
		return;
	}
	PopEquipment(StackId, Source,ForceChangeOldToBack);
	ClientToServer_PopEquipment(StackId, Source,ForceChangeOldToBack);

	if (bNeedCheckValid)
	{
		//检测当前栈顶是否合法 如果不合法 则继续弹出直到合法
		ContinuePopUntilGetAValidInstance(StackId);
	}
}

void ULyraEquipmentManagerComponent::ClientToServer_PopEquipment_Implementation(ENeonEquipmentStackID StackId,
	ENeonEquipmentStackSource Source,bool ForceChangeOldToBack)
{
	PopEquipment(StackId, Source,ForceChangeOldToBack);
	UpdateMainHandSlotEquipmentInstances(ForceChangeOldToBack);
}

void ULyraEquipmentManagerComponent::ServerToClient_PopEquipment_Implementation(ENeonEquipmentStackID StackId,
	ENeonEquipmentStackSource Source)
{
	Client_PopEquipment(StackId,Source);
}

void ULyraEquipmentManagerComponent::PopEquipment(ENeonEquipmentStackID StackId, ENeonEquipmentStackSource Source,bool ForceChangeOldToBack)
{
	if (FNeonEquipmentStack* Stack = GetEquipmentStack(StackId))
	{
		Stack->PopEquipment(Source);

		if (StackId == ENeonEquipmentStackID::MainHand)
		{
			SetMainHandActiveEquipmentInstance(Stack -> GetActiveEquipment(),ForceChangeOldToBack);
		}

		// 通知栈变化
		OnEquipmentStackChanged.Broadcast(StackId, Stack->GetActiveSource());
	}
}

void ULyraEquipmentManagerComponent::UpdateMainHandSlotEquipmentInstances(bool ForceChangeOldToBack)
{
	//更新主手同步列表
	for (int32 i = 0; i < MainHandSlotEquipmentInstances.Num(); ++i)
	{
		FNeonEquipmentDataInfo& DataInfo = MainHandSlotEquipmentInstances[i];
		DataInfo.bIsActive = false;
		if (DataInfo.Instance == MainHandActiveEquipmentInstance.Get())
		{
			DataInfo.bIsActive = true;
			DataInfo.bForceChangeOldToBack = ForceChangeOldToBack;
		}
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,MainHandSlotEquipmentInstances,this);
	if (AActor* OwningActor = GetOwner())
	{
		OwningActor -> ForceNetUpdate();
	}
}

void ULyraEquipmentManagerComponent::OnRep_MainHandSlotEquipmentInstances()
{
	bNeedEquipmentDataInfoCheck = true;
}

void ULyraEquipmentManagerComponent::EquipmentGASetActiveCheck_Implementation(float DeltaTime)
{
	if (!bNeedGASetActiveCheck) return;
	if (MainHandActiveEquipmentInstance.Get() == nullptr) return;
	FNeonEquipmentDataInfo DataInfo = GetEquipmentDataInfoByInstance(MainHandActiveEquipmentInstance);
	if (DataInfo.SetAllGABarAcitve(GetAbilitySystemComponent(),true))
	{
		bNeedGASetActiveCheck = false;
	}
	NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Log,
			   TEXT("Equipment EquipmentGASetActiveCheck - Instance:%s"),
			   *GetNameSafe(MainHandActiveEquipmentInstance.Get()));
}

void ULyraEquipmentManagerComponent::EquipmentDataInfoWaitCheckTick(float DeltaTime)
{
	if (!bNeedEquipmentDataInfoCheck) return;
	//changed for turret
	ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(GetOwner());
	if (!Character) return;

	bool bIsShowActorReady = true;
	for (int32 i = 0; i < MainHandSlotEquipmentInstances.Num(); ++i)
	{
		FNeonEquipmentDataInfo& DataInfo = MainHandSlotEquipmentInstances[i];
		if (DataInfo.Instance)
		{
			if (!DataInfo.bIsHaveShowActor)
			{
				continue;
			}
			
			ANeonEquipmentShowActor* ShowActor =Cast<ANeonEquipmentShowActor>(DataInfo.Instance->GetShowActor());
			if (!ShowActor)
			{
				bIsShowActorReady = false;
				break;
			}
		}
	}

	if (!bIsShowActorReady) return;
	bNeedEquipmentDataInfoCheck = false;

	ULyraEquipmentInstance* NewMainHandActiveIntance = nullptr;
	bool bForceChangeOldToBack = false;
	for (int32 i = 0; i < MainHandSlotEquipmentInstances.Num(); ++i)
	{
		FNeonEquipmentDataInfo& DataInfo = MainHandSlotEquipmentInstances[i];
		if (DataInfo.Instance)
		{
			if (DataInfo.bIsActive)
			{
				NewMainHandActiveIntance = DataInfo.Instance;
				bForceChangeOldToBack = DataInfo.bForceChangeOldToBack;
			}

			//初始化显隐
			if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(DataInfo.Instance->GetShowActor()))
			{
				//初始化显隐只用走一次
				if (ShowActor->GetInitialVisible())
				{
					continue;
				}

				ShowActor->SetInitialVisible(true);

				//能挂背的就显示 否则隐藏
				if (USkeletalMeshComponent* MeshComp = ShowActor->GetShowSkeletalMesh())
				{
					if (DataInfo.SpawnActorInfo.bSpawnBackAttachActor)
					{
						MeshComp->SetVisibility(true);
					}
					else
					{
						MeshComp->SetVisibility(false);
					}
				}
			}
		}
	}

	//只有模拟端才需要在这里设置当前激活的武器，并做表现
	if (Character -> GetLocalRole() == ROLE_SimulatedProxy && NewMainHandActiveIntance != MainHandActiveEquipmentInstance.Get())
	{
		SetMainHandActiveEquipmentInstance(NewMainHandActiveIntance,bForceChangeOldToBack);
	}
	
	//主端检测武器变动
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
	{
		CheckMainHandStackTopWhenOnRep();
	}
}

void ULyraEquipmentManagerComponent::CheckMainHandStackTopWhenOnRep_Implementation()
{
	if (FNeonEquipmentStack* Stack = GetEquipmentStack(ENeonEquipmentStackID::MainHand))
	{
		if (Stack -> GetActiveSource() != ENeonEquipmentStackSource::None)
		{
			FNeonEquipmentStackEntry StackEntry = Stack -> GetTopEntryCopy();
			if (StackEntry.EquipBarComponent.IsValid())
			{
				bool bIsFind = false;
				for (int32 i = 0; i < MainHandSlotEquipmentInstances.Num(); ++i)
				{
					FNeonEquipmentDataInfo& DataInfo = MainHandSlotEquipmentInstances[i];
					if (DataInfo.Instance == StackEntry.Instance)
					{
						bIsFind = true;
						break;
					}
				}

				if (!bIsFind)
				{
					Client_PopEquipment(ENeonEquipmentStackID::MainHand,StackEntry.Source);
					if (GetBarEquipmentIntance(StackEntry.EquipBarComponent.Get(), StackEntry.BarActiveSlotIndex) != nullptr)
					{
					StackEntry.EquipBarComponent -> SetActiveSlotIndexForEquipInner(StackEntry.BarActiveSlotIndex);
				}
			}
		}
		}
		else
		{
			//如果没压过任何栈，压入初始栈
			ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
			if (!LyraPC || !LyraPC->IsLocalController())
			{
				return;
			}

			if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Cast<ALyraCharacter>(GetOwner())))
			{
				if (ULyraQuickBarComponent* QuickComp = LyraPC->FindComponentByClass<ULyraQuickBarComponent>())
				{
					if (UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this))
					{
						if (GetBarEquipmentIntance(QuickComp,GlobalWeaponDataAsset -> DefalutQuickBarIndex))
						{
							NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Log, TEXT("Empty Stack Give QuickBar [%d]"),GlobalWeaponDataAsset -> DefalutQuickBarIndex);
							QuickComp -> SetActiveSlotIndexForEquip(GlobalWeaponDataAsset -> DefalutQuickBarIndex);
							}
						}
					
				}	
			}
		}
	}
	
}

ULyraEquipmentInstance* ULyraEquipmentManagerComponent::WhenBarAddItemToSlot(ENeonEquipmentStackID StackId,
                                                                             UNeonEquipmentBaseBarComponent* EquipBarComponent, int32 SlotIndex,
                                                                             TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition, ULyraInventoryItemInstance* ItemInst
                                                                            )
{
	FNeonEquipmentDataInfo NeonEquipmentDataInfo;
	NeonEquipmentDataInfo.OwnerBarComponent = EquipBarComponent;
	NeonEquipmentDataInfo.OwnBarIndex =	SlotIndex;
	
	// 创建新装备实例
	TSubclassOf<ULyraEquipmentInstance> InstanceType;
	TArray<FLyraEquipmentActorToSpawn> ActorsToSpawn = {};
	check(EquipmentDefinition != nullptr);
	const ULyraEquipmentDefinition* EquipmentCDO = GetDefault<ULyraEquipmentDefinition>(EquipmentDefinition);
	InstanceType = EquipmentCDO->InstanceType;
	ActorsToSpawn = EquipmentCDO->ActorsToSpawn;

	if (InstanceType == nullptr)
	{
		InstanceType = ULyraEquipmentInstance::StaticClass();
		NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Error,
		       TEXT("Equipment WhenBarAddItemToSlot -StackID:%d, ItemID:%d Definition:%s InstanceType is nullptr"),
		       StackId, ItemInst->GetItemID(), *GetNameSafe(EquipmentDefinition));
	}

	NeonEquipmentDataInfo.Instance = NewObject<ULyraEquipmentInstance>(GetOwner(), InstanceType);
	
	// 授予能力
	if (ULyraAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		for (const TObjectPtr<const ULyraAbilitySet>& AbilitySet : EquipmentCDO->AbilitySetsToGrant)
		{
			AbilitySet->GiveToAbilitySystem(ASC, /*inout*/ &NeonEquipmentDataInfo.GrantedHandles, NeonEquipmentDataInfo.Instance);
		}
		//Instance初始化Active
		NeonEquipmentDataInfo.SetAllGABarAcitve(ASC, false);
	}

	// 生成Actor
	if (ActorsToSpawn.Num() > 0 && IsValid(ActorsToSpawn[0].ActorToSpawn))
	{
		NeonEquipmentDataInfo.Instance->SpawnInitEquipmentActors(ActorsToSpawn);
		//挂载信息赋值 TODO:以后有配件需要review这块
		NeonEquipmentDataInfo.SpawnActorInfo = ActorsToSpawn[0];
		NeonEquipmentDataInfo.bIsHaveShowActor = true;
	}
	else
	{
		NeonEquipmentDataInfo.bIsHaveShowActor = false;
	}
	
	NeonEquipmentDataInfo.HandlesCount = NeonEquipmentDataInfo.GrantedHandles.GetAbilitySpecHandles().Num();
	
	// 设置ItemInstance
	if (ItemInst)
	{
		NeonEquipmentDataInfo.Instance->SetInstigator(ItemInst);
	}
	
	// OwnerComponent -> AddEquipItemToReplicateList(StackID,Entry.Instance,Entry.EquipmentDefinition);
	
	// 添加子对象到待复制列表
	if (IsUsingRegisteredSubObjectList() && IsReadyForReplication())
	{
		AddReplicatedSubObject(NeonEquipmentDataInfo.Instance);
	}

	
	MainHandSlotEquipmentInstances.Add(NeonEquipmentDataInfo);
	ChangeBulletItemIDWhenSpawn(NeonEquipmentDataInfo.Instance);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,MainHandSlotEquipmentInstances,this);
	if (AActor* OwningActor = GetOwner())
	{
		OwningActor -> ForceNetUpdate();
	}

	OnRep_MainHandSlotEquipmentInstances();

	NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Log, TEXT("Equipment WhenBarAddItemToSlot - StackID:%d, EquipBarComponent:%s SlotIndex:%d Instance:%s EquipmentDefinition:%s"),
		StackId, *GetNameSafe(EquipBarComponent), SlotIndex, *GetNameSafe(NeonEquipmentDataInfo.Instance), *GetNameSafe(EquipmentDefinition));

	return NeonEquipmentDataInfo.Instance;
}

void ULyraEquipmentManagerComponent::WhenBarRemoveItemFromSlot(ENeonEquipmentStackID StackId,
	UNeonEquipmentBaseBarComponent* EquipBarComponent, int32 SlotIndex,ULyraInventoryItemInstance* ItemInst)
{
	if (!ItemInst) return;
	
	ULyraEquipmentInstance* Instance =  GetBarEquipmentIntance(EquipBarComponent,SlotIndex);
	if (Instance == nullptr) return;
	
	NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Log, TEXT("Equipment WhenBarRemoveItemFromSlot - StackID:%d, EquipBarComponent:%s SlotIndex:%d"),
	StackId, *GetNameSafe(EquipBarComponent), SlotIndex);

	FNeonEquipmentDataInfo DataInfo = GetEquipmentDataInfo(Instance);
	
	// 卸载能力
	if (ULyraAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		DataInfo.GrantedHandles.TakeFromAbilitySystem(ASC);
	}

	// //删除attach实例
	Instance->DestroyEquipmentActors();

	//将instance从复制列表移除
	if (IsUsingRegisteredSubObjectList())
	{
		RemoveReplicatedSubObject(Instance);
	}

	MainHandSlotEquipmentInstances.Remove(DataInfo);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass,MainHandSlotEquipmentInstances,this);
	if (AActor* OwningActor = GetOwner())
	{
		OwningActor -> ForceNetUpdate();
	}

	OnRep_MainHandSlotEquipmentInstances();
}

void ULyraEquipmentManagerComponent::ClearAllItemFromSlotWhenDestroy_Implementation()
{
	if (!IsValid(this))
	{
		return;
	}

	if (GetOwnerRole() == ROLE_Authority)
	{
		// 创建一个临时数组来存储要移除的装备信息
		// 因为WhenBarRemoveItemFromSlot会修改MainHandSlotEquipmentInstances
		TArray<FNeonEquipmentDataInfo> EquipmentsToRemove = MainHandSlotEquipmentInstances;
    
		// 遍历并调用移除方法
		for (const FNeonEquipmentDataInfo& EquipDataInfo : EquipmentsToRemove)
		{
			if (IsValid(EquipDataInfo.Instance) && IsValid(EquipDataInfo.OwnerBarComponent))
			{
				// 获取ItemInstance
				ULyraInventoryItemInstance* ItemInst =Cast<ULyraInventoryItemInstance>(EquipDataInfo.Instance->GetInstigator());
				if (ItemInst)
				{
					WhenBarRemoveItemFromSlot(
						ENeonEquipmentStackID::MainHand,  // 或者根据实际情况获取StackId
						EquipDataInfo.OwnerBarComponent.Get(),
						EquipDataInfo.OwnBarIndex,
						ItemInst
					);
				}
			}
		}
	}
	else
	{
		for (const FNeonEquipmentDataInfo& EquipDataInfo : MainHandSlotEquipmentInstances)
		{
			if (IsValid(EquipDataInfo.Instance))
			{
				EquipDataInfo.Instance->DestroyEquipmentActors();
			}
		}
	}
	
}

FNeonEquipmentDataInfo ULyraEquipmentManagerComponent::GetEquipmentDataInfoByInstance(
	ULyraEquipmentInstance* Instance)
{
	FNeonEquipmentDataInfo NeonEquipmentDataInfo;
	for (int32 i = 0; i < MainHandSlotEquipmentInstances.Num(); ++i)
	{
		if (MainHandSlotEquipmentInstances[i].Instance == Instance)
		{
			NeonEquipmentDataInfo = MainHandSlotEquipmentInstances[i];
			break;
		}
	}
	return NeonEquipmentDataInfo;
}

ULyraAbilitySystemComponent* ULyraEquipmentManagerComponent::GetAbilitySystemComponent() const
{
	AActor* OwningActor = GetOwner();
	return Cast<ULyraAbilitySystemComponent>(UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwningActor));
}

void ULyraEquipmentManagerComponent::TempSwitchWeaponForbiddenItem_Implementation(
	ULyraEquipmentInstance* OldEquipmentInstance, ULyraEquipmentInstance* NewEquipmentInstance)
{
	ALyraCharacter* Character = Cast<ALyraCharacter>(GetOwner());
	if (!Character) return;

	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character)) return;
	
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;
	
	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!GlobalWeaponDataAsset) return;

	float ForBiddenWholeTime = 0.1f;
	if (OldEquipmentInstance && OldEquipmentInstance -> GetUnequipMontage())
	{
		if (GlobalWeaponDataAsset -> SpecialForbiddenFireWhenUnEquipitem.Contains(OldEquipmentInstance -> GetOwningItemID()))
		{
			ForBiddenWholeTime += GlobalWeaponDataAsset -> SpecialForbiddenFireWhenUnEquipitem[OldEquipmentInstance -> GetOwningItemID()];
		}
		else
		{
			ForBiddenWholeTime += GlobalWeaponDataAsset -> DefaultForbiddenFireWhenUnEquipitem;
		}
	}

	if (NewEquipmentInstance && NewEquipmentInstance -> GetEquipMontage())
	{
		if (GlobalWeaponDataAsset -> SpecialForbiddenFireWhenEquipitem.Contains(NewEquipmentInstance -> GetOwningItemID()))
		{
			ForBiddenWholeTime += GlobalWeaponDataAsset -> SpecialForbiddenFireWhenEquipitem[NewEquipmentInstance -> GetOwningItemID()];
		}
		else
		{
			ForBiddenWholeTime += GlobalWeaponDataAsset -> DefaultForbiddenFireWhenEquipitem;
		}
	}
	
	//add tag
	if (UAbilitySystemComponent* AbilitySystemComponent = Character->GetAbilitySystemComponent())
	{
		int32 ExistTagCount = AbilitySystemComponent->GetTagCount(GlobalSettings->SwitchEquipItemTag);
		if (ExistTagCount > 0)
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(GlobalSettings->SwitchEquipItemTag, ExistTagCount);
		}
	
		AbilitySystemComponent->AddLooseGameplayTag(GlobalSettings->SwitchEquipItemTag);
	
		TWeakObjectPtr<UAbilitySystemComponent> WeakASC = AbilitySystemComponent;
		FGameplayTag TagToRemove = GlobalSettings->SwitchEquipItemTag;
	
		FTimerDelegate TimerDelegate;
		TimerDelegate.BindLambda([WeakASC, TagToRemove]()
		{
			if (WeakASC.IsValid())
			{
				WeakASC->RemoveLooseGameplayTag(TagToRemove);
			}
		});
	
		GetWorld()->GetTimerManager().SetTimer(
			GetSwitchTagTimerHandle(),
			TimerDelegate,
			ForBiddenWholeTime,
			false
		);
	}
}

void ULyraEquipmentManagerComponent::PerformWeaponShowActorAnimation_Implementation(
	ULyraEquipmentInstance* EquipmentInstance, float DelayTimer,FTimerHandle& TimerHandle,bool bFold)
{
	UWorld* World = GetWorld();
	if (!World) return;

	if (!EquipmentInstance) return;
	
	if (World -> GetTimerManager().IsTimerActive(TimerHandle))
	{
		if (ShowActorMontageTimerHandleMap.Contains(TimerHandle))
		{
			if (ULyraEquipmentInstance* ShowActorInstance = ShowActorMontageTimerHandleMap[TimerHandle])
			{
				if (bFold)
				{
					ShowActorInstance -> PlayShowActorUnEquipMontage();
				}
				else
				{
					ShowActorInstance -> PlayShowActorEquipMontage();
				}
			}
			ShowActorMontageTimerHandleMap.Remove(TimerHandle);
		}
		World -> GetTimerManager().ClearTimer(TimerHandle);
	}

	TArray<FTimerHandle> WillRemoveTimerHandles;
	for (auto Item : ShowActorMontageTimerHandleMap)
	{
		if (Item.Value.Get() == EquipmentInstance)
		{
			WillRemoveTimerHandles.Add(Item.Key);
		}

		if (!World -> GetTimerManager().IsTimerActive(Item.Key))
		{
			WillRemoveTimerHandles.Add(Item.Key);
		}
	}

	for (auto Item : WillRemoveTimerHandles)
	{
		ShowActorMontageTimerHandleMap.Remove(Item);
		World -> GetTimerManager().ClearTimer(Item);
	}

	if (DelayTimer <= 0)
	{
		if (bFold)
		{
			EquipmentInstance -> PlayShowActorUnEquipMontage();
		}
		else
		{
			EquipmentInstance -> PlayShowActorEquipMontage();
		}
	}
	else
	{
		TWeakObjectPtr<ULyraEquipmentInstance> WeakEquipmentIntance = EquipmentInstance;
		World->GetTimerManager().SetTimer(
		 TimerHandle,
		 [this,WeakEquipmentIntance,bFold,TimerHandle]()
		 {
		 	if (WeakEquipmentIntance.IsValid())
		 	{
		 		if (bFold)
		 		{
					 WeakEquipmentIntance -> PlayShowActorUnEquipMontage();
				 }
				 else
				 {
					 WeakEquipmentIntance -> PlayShowActorEquipMontage();
				 }
		 		ShowActorMontageTimerHandleMap . Remove(TimerHandle);
		 	} 
		 },
		 DelayTimer,
		 false
	 );
		
		ShowActorMontageTimerHandleMap . Add(TimerHandle,EquipmentInstance);
	}
}

FNeonEquipmentDataInfo ULyraEquipmentManagerComponent::GetEquipmentDataInfo_Implementation(
	ULyraEquipmentInstance* Instance)
{
	for (int32 i = 0; i < MainHandSlotEquipmentInstances.Num(); ++i)
	{
		FNeonEquipmentDataInfo& DataInfo = MainHandSlotEquipmentInstances[i];
		if (DataInfo.Instance == Instance)
		{
			return DataInfo;
		}
	}
	return  FNeonEquipmentDataInfo();
}

ULyraEquipmentInstance* ULyraEquipmentManagerComponent::GetBarEquipmentIntance_Implementation(
	UNeonEquipmentBaseBarComponent* BarComponent, int32 SlotIndex)
{
	if (BarComponent == nullptr) return nullptr;
	if (SlotIndex < 0) return nullptr;
	for (int32 i = 0; i < MainHandSlotEquipmentInstances.Num(); ++i)
	{
		FNeonEquipmentDataInfo& DataInfo = MainHandSlotEquipmentInstances[i];
		if (DataInfo.OwnerBarComponent.Get() == BarComponent && DataInfo.OwnBarIndex == SlotIndex)
		{
			return DataInfo.Instance;
		}
	}
	return nullptr;
}

void ULyraEquipmentManagerComponent::ClearWeaponSwitchDelegates_Implementation()
{
	if (ALyraCharacter* Character = Cast<ALyraCharacter>(GetOwner()))
	{
		if (UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
		{
			// 清除Unequip动画的BlendOut委托
			if (UAnimMontage* UnequipMontage = CurrentUnequipMontage.Get())
			{
				FOnMontageBlendingOutStarted EmptyBlendOutDelegate;
				AnimInstance->Montage_SetBlendingOutDelegate(EmptyBlendOutDelegate, UnequipMontage);
			}

			// 清除Equip动画的BlendIn委托
			if (UAnimMontage* EquipMontage = CurrentEquipMontage.Get())
			{
				FOnMontageBlendedInEnded EmptyBlendInDelegate;
				AnimInstance->Montage_SetBlendedInDelegate(EmptyBlendInDelegate, EquipMontage);
			}
			OnEquipDelegate.Unbind();
			OnUnEquipDelegate.Unbind();
		}
	}

	// 清除记录的动画引用
	CurrentUnequipMontage = nullptr;
	CurrentEquipMontage = nullptr;
}

void ULyraEquipmentManagerComponent::PerformWeaponSwitchAnimation_Implementation(
	ULyraEquipmentInstance* OldEquipmentInstance, ULyraEquipmentInstance* NewEquipmentInstance, bool ForceChangeOldToBack)
{
    if (!OldEquipmentInstance && !NewEquipmentInstance) return;
    //changed for turret
    ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(GetOwner());
    if (!Character || !Character->GetMesh()) return;
    
    UAnimInstance* AnimInstance = Character->GetMesh()->GetAnimInstance();
    if (!AnimInstance) return;

	UWorld*	World = GetWorld();
	if (!World) return;
	
	UNeonBlueprintFunctionLibrary::InitPerspective(Character);

	//挂背 timer检测
	FNeonEquipmentDataInfo LastEquipInfo = GetEquipmentDataInfo_Implementation(LastMainHandActiveEquipmentInstance);
	if (World -> GetTimerManager().IsTimerActive(UnEquipMontageTimerHandle))
	{
		ChangeWeaponToBackpackOrHidden(LastMainHandActiveEquipmentInstance.Get(),Character,LastEquipInfo);
	}
	if (World -> GetTimerManager().IsTimerActive(EquipMontageTimerHandle))
    {
		ChangeWeaponToHandAndShow(MainHandActiveEquipmentInstance.Get());
    }

	World -> GetTimerManager().ClearTimer(UnEquipMontageTimerHandle);
	World -> GetTimerManager().ClearTimer(EquipMontageTimerHandle);
	UnEquipMontageTimerHandle.Invalidate();
	EquipMontageTimerHandle.Invalidate();
	ClearWeaponSwitchDelegates();
		
	OnceChangeWeaponToBackpackNotify = false;
	OnceChangeWeaponToHandAndShowNotify = false;
	
    if (OldEquipmentInstance)
    {
    	// 获取旧武器的数据信息
    	FNeonEquipmentDataInfo OldEquipInfo = GetEquipmentDataInfo(OldEquipmentInstance);
    	UAnimMontage* UnEquipMontage = OldEquipmentInstance->GetUnequipMontage();
        if (UnEquipMontage && !ForceChangeOldToBack)
        {
        	CurrentUnequipMontage = UnEquipMontage;
        	
            float UnequipLength = AnimInstance->Montage_Play(UnEquipMontage);

        	TWeakObjectPtr<ULyraEquipmentManagerComponent> WeakThis = this;
        	TWeakObjectPtr<ULyraEquipmentInstance> WeakOldEquipmentIntance = OldEquipmentInstance;
			//changed for turret
        	TWeakObjectPtr<ANeonCharacterBase> WeakCharacter = Character;

            // Timer: 武器插槽转移兜底
           World->GetTimerManager().SetTimer(
                UnEquipMontageTimerHandle,
                [WeakThis, WeakOldEquipmentIntance, OldEquipInfo, WeakCharacter]()
                {
                	if (!WeakThis.IsValid() || !WeakOldEquipmentIntance.IsValid() || !WeakCharacter.IsValid())
                	{
						return;
					}
                	WeakThis -> ChangeWeaponToBackpackOrHidden(WeakOldEquipmentIntance.Get(),
                		WeakCharacter.Get(),OldEquipInfo);
                },
                 OldEquipmentInstance->HideWeaponTimeSafe,
                false
            );
        	
        	// 处理武器收起自身折叠动画
        	PerformWeaponShowActorAnimation(OldEquipmentInstance,UnequipLength * OldEquipmentInstance->ShowActorUnEquipMontagePercentage,
        		UnEquipShowActorMontageTimerHandle,true);

        	//监听Montage BlendOut触发下一个动画OR仅仅收背
        	FOnMontageBlendingOutStarted BlendOutDelegate;
        	BlendOutDelegate.BindUObject(this, &ULyraEquipmentManagerComponent::OnUnEquipMontageBlendOut, 
				NewEquipmentInstance,AnimInstance,OldEquipmentInstance);
        	AnimInstance->Montage_SetBlendingOutDelegate(BlendOutDelegate, UnEquipMontage);
        	
        	OnUnEquipDelegate.BindUObject(this,&ULyraEquipmentManagerComponent::OnUnEquipTrigger, 
				NewEquipmentInstance,AnimInstance,OldEquipmentInstance);
        	
        	//如果有新枪的兜底
        	if (NewEquipmentInstance)
        	{
        		TWeakObjectPtr<ULyraEquipmentInstance> WeakNewEquipmentInstance = NewEquipmentInstance;
        		TWeakObjectPtr<UAnimInstance> WeakAnimInstance = AnimInstance;
        		// Timer: 武器插槽转移兜底
        		World->GetTimerManager().SetTimer(
					EquipMontageTimerHandle,
					[WeakThis, WeakNewEquipmentInstance, WeakAnimInstance]()
					{
						if (!WeakThis.IsValid() || !WeakNewEquipmentInstance.IsValid() || !WeakAnimInstance.IsValid())
						{
							return;
						}
						WeakThis -> ChangeWeaponToHandAndShow(WeakNewEquipmentInstance.Get());
					},
					 NewEquipmentInstance->ShowWeaponTimeSafe,
					false
				);
        		
        	}
        }
        else
        {
        	ChangeWeaponToBackpackOrHidden(OldEquipmentInstance,Character,OldEquipInfo);
        	PlayDrawWeaponAnimation(NewEquipmentInstance, AnimInstance);
        }
    }
	else if (NewEquipmentInstance) //只有新武器
    {
        // 直接掏新枪
        PlayDrawWeaponAnimation(NewEquipmentInstance, AnimInstance);
    }
}


void ULyraEquipmentManagerComponent::PlayDrawWeaponAnimation_Implementation(ULyraEquipmentInstance* EquipmentInstance,
	UAnimInstance* AnimInstance)
{
	UWorld*	World =	GetWorld();
	if (!World) return;
	
	if (!EquipmentInstance || !AnimInstance) return;
    
	ALyraCharacter* Character = Cast<ALyraCharacter>(GetOwner());
	if (!Character || !Character->GetMesh()) return;

	TWeakObjectPtr<ULyraEquipmentInstance> WeakNewEquipmentInstance = EquipmentInstance;
	TWeakObjectPtr<UAnimInstance> WeakAnimInstance = AnimInstance;
	TWeakObjectPtr<ULyraEquipmentManagerComponent> WeakThis = this;
	
	// Timer: 武器插槽转移兜底
	World->GetTimerManager().SetTimer(
		EquipMontageTimerHandle,
		[WeakThis, WeakNewEquipmentInstance, WeakAnimInstance]()
		{
			if (!WeakThis.IsValid() || !WeakNewEquipmentInstance.IsValid() || !WeakAnimInstance.IsValid())
			{
				return;
			}
			WeakThis -> ChangeWeaponToHandAndShow(WeakNewEquipmentInstance.Get());
		},
		 EquipmentInstance->ShowWeaponTimeSafe,
		false
	);
	
	// 播放掏枪动画
	 float EquipLength = 0.f;
	if (UAnimMontage* EquipMontage = EquipmentInstance->GetEquipMontage())
	{
		CurrentEquipMontage = EquipMontage;
		EquipLength = AnimInstance->Montage_Play(EquipMontage);
		
		FOnMontageBlendedInEnded BlendInDelegate;
		BlendInDelegate.BindUObject(this, &ULyraEquipmentManagerComponent::OnEquipMontageBlendIn, 
			EquipmentInstance,AnimInstance);
		AnimInstance->Montage_SetBlendedInDelegate(BlendInDelegate, EquipMontage);

		//监听Montage BlendOut 如果被其它动画打断了表现也立马上手
		FOnMontageBlendingOutStarted BlendOutDelegate;
		BlendOutDelegate.BindUObject(this, &ULyraEquipmentManagerComponent::OnEquipMontageBlendOut);
		AnimInstance->Montage_SetBlendingOutDelegate(BlendOutDelegate, EquipMontage);
		
		//Notify绑定
		OnEquipDelegate.BindUObject(this, &ULyraEquipmentManagerComponent::OnEquipTrigger, 
			EquipmentInstance);
	}
	else
	{
		ChangeWeaponToHandAndShow(EquipmentInstance);
	}
	
	// 处理武器收起自身展开动画
	PerformWeaponShowActorAnimation(EquipmentInstance,EquipLength * EquipmentInstance->ShowActorEquipMontagePercentage,
		EquipShowActorMontageTimerHandle,false);
}


void ULyraEquipmentManagerComponent::OnUnEquipMontageBlendOut_Implementation(UAnimMontage* Montage, bool bInterrupted,
	 ULyraEquipmentInstance* NewEquipmentInstance,UAnimInstance* AnimInstance,ULyraEquipmentInstance* OldEquipmentInstance)
{
	OnUnEquipDelegate.ExecuteIfBound();
	OnUnEquipDelegate.Unbind();
	// if (IsValid(OldEquipmentInstance))
	// {
	// 	ChangeWeaponToBackpackOrHidden(OldEquipmentInstance,Cast<ALyraCharacter>(GetOwner()),
	// 		GetEquipmentDataInfo(OldEquipmentInstance));
	// }
	//
	// if (IsValid(NewEquipmentInstance) && IsValid(AnimInstance))
	// {
	// 	PlayDrawWeaponAnimation(NewEquipmentInstance, AnimInstance);
	// }
}


void ULyraEquipmentManagerComponent::ChangeWeaponToBackpackOrHidden_Implementation(
	ULyraEquipmentInstance* EquipmentIntance,ANeonCharacterBase* Character, FNeonEquipmentDataInfo EquipInfo)
{
	if (!EquipmentIntance ||!Character ||!Character->GetMesh()) return;
	
	if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(EquipmentIntance->GetShowActor()))
	{
		if (USkeletalMeshComponent* MeshComp = ShowActor->GetShowSkeletalMesh())
		{
			if (EquipInfo.SpawnActorInfo.bSpawnBackAttachActor)
			{
				// 重新附加到背部
				ShowActor->AttachToCharacter(
					Character->GetMesh(),
					FAttachmentTransformRules::KeepRelativeTransform,
					EquipInfo.SpawnActorInfo.BackAttachSocket,EquipInfo.SpawnActorInfo.BackAttachTransform
				);
				//ShowActor->SetActorRelativeTransform(EquipInfo.SpawnActorInfo.BackAttachTransform);
				MeshComp->SetVisibility(true);
			}
			else
			{
				MeshComp->SetVisibility(false);
			}
		}
	}

	//事件广播
	if (!OnceChangeWeaponToBackpackNotify)
	{
		if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
		{
			if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
			{
				WeaponSubsystem->OnEquipmentInstanceVisualToBack.Broadcast(Character,
					EquipmentIntance);
				OnceChangeWeaponToBackpackNotify = true;
			}
		}
	}
	
}

void ULyraEquipmentManagerComponent::ChangeWeaponToHandAndShow_Implementation(ULyraEquipmentInstance* EquipmentInstance)
{
	if (!EquipmentInstance) return;
    //changed for turret
	ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(GetOwner());
	if (!Character || !Character->GetMesh()) return;
	
	// 获取装备数据
	FNeonEquipmentDataInfo EquipInfo = GetEquipmentDataInfo_Implementation(EquipmentInstance);
	
	// 处理武器显示和附加
	if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(EquipmentInstance->GetShowActor()))
	{
		if (USkeletalMeshComponent* MeshComp = ShowActor->GetShowSkeletalMesh())
		{
			// 附加到手部位置
			ShowActor->AttachToCharacter(
				Character->GetMesh(),
				FAttachmentTransformRules::KeepRelativeTransform,
				EquipInfo.SpawnActorInfo.AttachSocket,EquipInfo.SpawnActorInfo.AttachTransform
			);
			//ShowActor->SetActorRelativeTransform(EquipInfo.SpawnActorInfo.AttachTransform);
			MeshComp->SetVisibility(true);
		}
	}
	
	//事件广播
	if (!OnceChangeWeaponToHandAndShowNotify)
	{
		if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Character))
		{
			if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
			{
				WeaponSubsystem->OnEquipmentInstanceVisualToHand.Broadcast(Character,
					EquipmentInstance);
				OnceChangeWeaponToHandAndShowNotify = true;
			}
		}
	}
	
}


void ULyraEquipmentManagerComponent::OnEquipMontageBlendIn_Implementation(UAnimMontage* Montage,
	ULyraEquipmentInstance* NewEquipmentInstance, UAnimInstance* AnimInstance)
{
	OnEquipDelegate.ExecuteIfBound();
	OnEquipDelegate.Unbind();
	//ChangeWeaponToHandAndShow(NewEquipmentInstance);

}

void ULyraEquipmentManagerComponent::OnUnEquipMontageNotify_Implementation()
{
	OnUnEquipDelegate.ExecuteIfBound();
	OnUnEquipDelegate.Unbind();

}

void ULyraEquipmentManagerComponent::OnUnEquipTrigger_Implementation(ULyraEquipmentInstance* NewEquipmentInstance,
	UAnimInstance* AnimInstance, ULyraEquipmentInstance* OldEquipmentInstance)
{
	UWorld* World = GetWorld();
	if (!World) return;
	
	if (IsValid(OldEquipmentInstance))
	{
		ChangeWeaponToBackpackOrHidden(OldEquipmentInstance,Cast<ALyraCharacter>(GetOwner()),
			GetEquipmentDataInfo(OldEquipmentInstance));

		//清理兜底
		if (World -> GetTimerManager().IsTimerActive(UnEquipMontageTimerHandle))
		{
			World -> GetTimerManager().ClearTimer(UnEquipMontageTimerHandle);
			UnEquipMontageTimerHandle.Invalidate();
		}
	}
	
	if (IsValid(NewEquipmentInstance) && IsValid(AnimInstance))
	{
		PlayDrawWeaponAnimation(NewEquipmentInstance, AnimInstance);
	}
}

void ULyraEquipmentManagerComponent::OnEquipMontageNotify_Implementation()
{
	OnEquipDelegate.ExecuteIfBound();
	OnEquipDelegate.Unbind();
}

void ULyraEquipmentManagerComponent::OnEquipTrigger_Implementation(ULyraEquipmentInstance* NewEquipmentInstance)
{
	UWorld* World = GetWorld();
	if (!World) return;
	
	ChangeWeaponToHandAndShow(NewEquipmentInstance);

	//清理兜底
	if (World -> GetTimerManager().IsTimerActive(EquipMontageTimerHandle))
	{
		World -> GetTimerManager().ClearTimer(EquipMontageTimerHandle);
		EquipMontageTimerHandle.Invalidate();
	}
}

void ULyraEquipmentManagerComponent::OnEquipMontageBlendOut_Implementation(UAnimMontage* Montage, bool bInterrupted)
{
	OnEquipDelegate.ExecuteIfBound();
	OnEquipDelegate.Unbind();
}

ULyraEquipmentInstance* ULyraEquipmentManagerComponent::GetMainHandActiveEquipmentInstance()
{
	return MainHandActiveEquipmentInstance.Get();
}

FGameplayTag ULyraEquipmentManagerComponent::GetMainHandActiveEquipmentInstanceLocomotionTag()
{
	if(MainHandActiveEquipmentInstance.Get())
	{
		return MainHandActiveEquipmentInstance -> GetLocomotionGameplayTag();
	}
	return FGameplayTag();
}

void ULyraEquipmentManagerComponent::SetMainHandActiveEquipmentInstance_Implementation(ULyraEquipmentInstance* Instance, bool ForceChangeOldToBack)
{
	if (MainHandActiveEquipmentInstance != Instance)
	{
		if (MainHandActiveEquipmentInstance.Get())
		{
			MainHandActiveEquipmentInstance -> OnUnequipped();
			if (GetOwnerRole() != ROLE_SimulatedProxy)
			{
				FNeonEquipmentDataInfo DataInfo = GetEquipmentDataInfoByInstance(MainHandActiveEquipmentInstance);
				DataInfo.SetAllGABarAcitve(GetAbilitySystemComponent(),false);
			}
		}

		//表演以及换位attach
		PerformWeaponSwitchAnimation(MainHandActiveEquipmentInstance,Instance,ForceChangeOldToBack);

		//临时禁用开火功能
		TempSwitchWeaponForbiddenItem(MainHandActiveEquipmentInstance,Instance);
		
		LastMainHandActiveEquipmentInstance = MainHandActiveEquipmentInstance;
		MainHandActiveEquipmentInstance = Instance;
		
		//事件广播
		if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
		{
			WeaponSubsystem->OnAnyOneChangeMainHandEquipmentInstance.Broadcast(Cast<ALyraCharacter>(GetOwner()),
				LastMainHandActiveEquipmentInstance.Get(),Instance);
		}
		
		if (MainHandActiveEquipmentInstance.Get())
		{
			MainHandActiveEquipmentInstance -> OnEquipped();
			if (GetOwnerRole() != ROLE_SimulatedProxy)
			{
				FNeonEquipmentDataInfo DataInfo = GetEquipmentDataInfoByInstance(MainHandActiveEquipmentInstance);
				if(!DataInfo.SetAllGABarAcitve(GetAbilitySystemComponent(),true))
				{
					bNeedGASetActiveCheck = true;
				}
			}
		}
	}
}

void ULyraEquipmentManagerComponent::ChangePlayerToEmptyHand_Implementation(bool bForceChangeOldToBack)
{
	if (!UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(Cast<ALyraCharacter>(GetOwner())))
	{
		NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Warning, TEXT("ChangePlayerToEmptyHand is not standalone or autonomous proxy"))
		return;
	}
	
	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (!LyraPC || !LyraPC->IsLocalController())
	{
		return;
	}
	
	if (ULyraQuickBarComponent* QuickComp = LyraPC->FindComponentByClass<ULyraQuickBarComponent>())
	{
		QuickComp -> SetActiveSlotIndexForEquip(2,bForceChangeOldToBack);
	}	
}

void ULyraEquipmentManagerComponent::RemoveActiveWeaponInst()
{
	Client_PopEquipment(ENeonEquipmentStackID::MainHand, ENeonEquipmentStackSource::QuickBar);
}

void ULyraEquipmentManagerComponent::InitEquipmentStacks()
{
	//MainHandStacks
	EquipmentMainHandStacks = FNeonEquipmentStack(this);
	EquipmentMainHandStacks.StackID = ENeonEquipmentStackID::MainHand;
}

void ULyraEquipmentManagerComponent::AddEquipItemToReplicateList(ENeonEquipmentStackID StackID,
	ULyraEquipmentInstance* ItemInstance, TSubclassOf<ULyraEquipmentDefinition> EquipmentDefinition)
{
	check(ItemInstance!= nullptr);
	if (FLyraEquipmentList* List = GetEquipmentReplicateList(StackID))
	{
		List -> AddEntryOnlyForReplicate(EquipmentDefinition, ItemInstance);
	}
	
}

void ULyraEquipmentManagerComponent::RemoveEquipItemFromReplicateList(ENeonEquipmentStackID StackID,ULyraEquipmentInstance* ItemInstance)
{
	if (ItemInstance != nullptr)
	{
		if (IsUsingRegisteredSubObjectList())
		{
			RemoveReplicatedSubObject(ItemInstance);
		}

		if (FLyraEquipmentList* List = GetEquipmentReplicateList(StackID))
		{
			List -> RemoveEntry(ItemInstance);
		}
		
	}
}

void ULyraEquipmentManagerComponent::ClearAllStack(ENeonEquipmentClearStackSource Source)
{
	UEnum* EnumPtr = StaticEnum<ENeonEquipmentStackID>();
	if (ensure(EnumPtr))
	{
		for (int32 i = 0; i < EnumPtr->NumEnums() - 1; ++i) // -1 to skip the implicit _MAX
		{
			ENeonEquipmentStackID StackID = static_cast<ENeonEquipmentStackID>(i);
			if (FNeonEquipmentStack* Stack = GetEquipmentStack(StackID))
			{
				Stack->Clear(ENeonEquipmentClearStackSource::EndPlay);
			}
		}
		
		SetMainHandActiveEquipmentInstance(nullptr);
	}
}

FTimerHandle& ULyraEquipmentManagerComponent::GetSwitchTagTimerHandle()
{
	return SwitchTagTimerHandle;
}

void ULyraEquipmentManagerComponent::ChangeBulletItemIDWhenSpawn(TObjectPtr<ULyraEquipmentInstance> EquipmentInstance)
{
	if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(EquipmentInstance))
	{
		ShootWeaponInstance -> InitSetCurrentMagazineItemID();
				}
}

void ULyraEquipmentManagerComponent::ClearAllUnEquipTimerHandle_Implementation()
{
	UWorld*	World =	GetWorld();
	if (!World) return;

	if (EquipMontageTimerHandle.IsValid())
	{
		World -> GetTimerManager().ClearTimer(EquipMontageTimerHandle);
	}
	if (UnEquipMontageTimerHandle.IsValid())
	{
		World -> GetTimerManager().ClearTimer(UnEquipMontageTimerHandle);
	}
	if (EquipShowActorMontageTimerHandle.IsValid())
	{
		World -> GetTimerManager().ClearTimer(EquipShowActorMontageTimerHandle);
	}
	if (UnEquipShowActorMontageTimerHandle.IsValid())
	{
		World -> GetTimerManager().ClearTimer(UnEquipShowActorMontageTimerHandle);
	}
	ShowActorMontageTimerHandleMap.Empty();
	
	if (SwitchTagTimerHandle.IsValid())
	{
		World -> GetTimerManager().ClearTimer(SwitchTagTimerHandle);
	}
}

FNeonEquipmentStack* ULyraEquipmentManagerComponent::GetEquipmentStack(ENeonEquipmentStackID StackId)
{
	if (StackId == ENeonEquipmentStackID::MainHand)
	{
		return &EquipmentMainHandStacks;
	}

	NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Error, TEXT("Invalid StackId:%d"), StackId)
	return nullptr;
}

FLyraEquipmentList* ULyraEquipmentManagerComponent::GetEquipmentReplicateList(ENeonEquipmentStackID StackId)
{
	// if (StackId == ENeonEquipmentStackID::MainHand)
	// {
	// 	return &MainHandEquipmentList;
	// }
	//
	// NEON_UE_LOG(GetOwner(),LogNeonEquipment,  Error, TEXT("Invalid StackId:%d"), StackId)
	return nullptr;
}

void ULyraEquipmentManagerComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
                                                   FActorComponentTickFunction* ThisTickFunction)
{
	// auto TickInstance = [this](const TArray<FLyraAppliedEquipmentEntry>& Entries, float DeltaTime)
	// {
	// 	for (const FLyraAppliedEquipmentEntry& Entry :Entries)
	// 	{
	// 		ULyraEquipmentInstance* Instance = Entry.Instance;
	// 		if (IsValid(Instance) && Instance->bCanEverTick)
	// 		{
	// 			Instance->Tick(DeltaTime);
	// 		}
	// 	}
	// };
	//
	// UEnum* EnumPtr = StaticEnum<ENeonEquipmentStackID>();
	// if (ensure(EnumPtr))
	// {
	// 	for (int32 i = 0; i < EnumPtr->NumEnums() - 1; ++i) // -1 to skip the implicit _MAX
	// 	{
	// 		ENeonEquipmentStackID StackID = static_cast<ENeonEquipmentStackID>(i);
	// 		if (FLyraEquipmentList* List = GetEquipmentReplicateList(StackID))
	// 		{
	// 			TickInstance(List -> Entries, DeltaTime);
	// 		}
	// 	}
	// }

	//TickMainHandInstance
	if (MainHandActiveEquipmentInstance && MainHandActiveEquipmentInstance->bCanEverTick)
	{
		MainHandActiveEquipmentInstance->Tick(DeltaTime);
	}

	// delay check show actor and simulat active weapon
	EquipmentDataInfoWaitCheckTick(DeltaTime);

	// if GA not active first time continue active for replicat problem
	EquipmentGASetActiveCheck(DeltaTime);
}