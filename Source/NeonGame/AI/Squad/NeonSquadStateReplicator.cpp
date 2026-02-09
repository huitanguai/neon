#include "NeonSquadStateReplicator.h"
#include "Net/UnrealNetwork.h"

ANeonSquadStateReplicator::ANeonSquadStateReplicator()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	NetUpdateFrequency = 5.0f; // Don't need tick-perfect updates, 5Hz is plenty for UI
	SetReplicates(true);
}

void ANeonSquadStateReplicator::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANeonSquadStateReplicator, ReplicatedSquads);
}

void ANeonSquadStateReplicator::Server_UpdateSquadInfo(int32 SquadID, const FNeonSquadReplicatedInfo& NewInfo)
{
	if (!HasAuthority()) return;

	// Find existing and update, or add new
	int32 Idx = ReplicatedSquads.IndexOfByPredicate([&](const FNeonSquadReplicatedInfo& Item)
	{
		return Item.SquadID == SquadID;
	});

	if (Idx != INDEX_NONE)
	{
		ReplicatedSquads[Idx] = NewInfo;
	}
	else
	{
		ReplicatedSquads.Add(NewInfo);
	}
}

void ANeonSquadStateReplicator::Server_RemoveSquadInfo(int32 SquadID)
{
	if (!HasAuthority()) return;

	ReplicatedSquads.RemoveAll([&](const FNeonSquadReplicatedInfo& Item)
	{
		return Item.SquadID == SquadID;
	});
}
