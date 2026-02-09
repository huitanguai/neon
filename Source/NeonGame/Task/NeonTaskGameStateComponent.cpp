#include "NeonTaskGameStateComponent.h"

#include "GameModes/LyraGameState.h"
#include "Misc/CoreDelegates.h"
#include "Net/UnrealNetwork.h"
#include "StateTree/Schema/NeonTaskContextActor.h"

UNeonTaskGameStateComponent::UNeonTaskGameStateComponent()
	: UGameStateComponent(FObjectInitializer::Get())
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);

	ServerData.OnTaskServerDataAddDelegate.BindUObject(
		this, &UNeonTaskGameStateComponent::OnServerDataPostAdd);
	ServerData.OnTaskServerDataChangeDelegate.BindUObject(
		this, &UNeonTaskGameStateComponent::OnServerDataPostChange);
	ServerData.OnTaskServerDataReceiveDelegate.BindUObject(
		this, &UNeonTaskGameStateComponent::OnServerDataPostReplicated);
}

void UNeonTaskGameStateComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UNeonTaskGameStateComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	FCoreDelegates::OnEndFrame.RemoveAll(this);
}

void UNeonTaskGameStateComponent::MarkTaskDataDirtyInternal(const int32& Index)
{
	ServerData.MarkTaskDataDirty(Index);
}

void UNeonTaskGameStateComponent::MarkTaskArrayDirtyInternal()
{
	ServerData.MarkTaskArrayDirty();
}

const TMap<int32, int32>& UNeonTaskGameStateComponent::GetItemMap()
{
	return ServerData.ItemMap;
}

int32 UNeonTaskGameStateComponent::GetItemReplicationID(const int32& Index)
{
	if (!ServerData.Entries.IsValidIndex(Index))
	{
		return INDEX_NONE;
	}

	return ServerData.Entries[Index].ReplicationID;
}

int32 UNeonTaskGameStateComponent::GetItemReplicationKey(const int32& Index)
{
	if (!ServerData.Entries.IsValidIndex(Index))
	{
		return INDEX_NONE;
	}

	return ServerData.Entries[Index].ReplicationKey;
}

int32 UNeonTaskGameStateComponent::GetArrayReplicationKey()
{
	return ServerData.ArrayReplicationKey;
}

void UNeonTaskGameStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UNeonTaskGameStateComponent, ServerData);
}
