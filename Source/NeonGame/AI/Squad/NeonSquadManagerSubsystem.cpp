#include "NeonSquadManagerSubsystem.h"
#include "NeonSquadStateReplicator.h"
#include "NeonSquadMemberInterface.h"
#include "DataRegistrySubsystem.h"
#include "AI/Squad/NeonAISquadSettings.h"
#include "AI/Data/DataTable/NeonAISquadTemplateConfigDataTable.h"
#include "AI/Data/DataAsset/NeonAISquadConfigDataAsset.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Tools/NeonLogSetting.h"

void UNeonSquadManagerSubsystem::Initialize(FSubsystemCollectionBase &Collection)
{
	Super::Initialize(Collection);
	ActiveSquads.Reset();
}

void UNeonSquadManagerSubsystem::OnWorldBeginPlay(UWorld &InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (InWorld.IsGameWorld() && InWorld.GetNetMode() < NM_Client)
	{
		SpawnReplicator();
	}
}

void UNeonSquadManagerSubsystem::Deinitialize()
{
	Super::Deinitialize();
	ActiveSquads.Reset();
}

void UNeonSquadManagerSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Tick all active controllers
	for (auto It = ActiveSquads.CreateIterator(); It; ++It)
	{
		if (UNeonSquadController *Controller = It.Value())
		{
			Controller->Tick(DeltaTime);
		}
	}
}

TStatId UNeonSquadManagerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonSquadManagerSubsystem, STATGROUP_Tickables);
}

void UNeonSquadManagerSubsystem::SpawnReplicator()
{
	if (!GetWorld())
		return;

	// Double check authority just in case
	if (GetWorld()->GetNetMode() == NM_Client)
		return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Spawn invisible info actor
	Replicator = GetWorld()->SpawnActor<ANeonSquadStateReplicator>(ANeonSquadStateReplicator::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

	NEON_UE_LOG(this, LogNeonSquad, Log, TEXT("Replicator Spawned: %s"), Replicator ? *Replicator->GetName() : TEXT("Failed"));
}

int32 UNeonSquadManagerSubsystem::CreateSquad(const TArray<AActor*>& Members)
{
	return CreateSquadWithTemplateTag(Members, FGameplayTag());
}

int32 UNeonSquadManagerSubsystem::CreateSquadWithTemplateTag(const TArray<AActor*>& Members, FGameplayTag SquadTemplateTag)
{
	// Authority Only Check
	if (GetWorld()->GetNetMode() == NM_Client)
	{
		NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("CreateSquadWithTemplateTag called on Client. Ignored."));
		return InvalidSquadID;
	}

	if (Members.Num() == 0)
		return InvalidSquadID;

	int32 NewID = NextSquadID++;

	// Create Controller UObject
	UNeonSquadController* NewController = NewObject<UNeonSquadController>(this);
	NewController->Init(NewID, Members);
	if (const UNeonAISquadConfigDataAsset* SquadConfig = ResolveSquadConfigByTemplateTag(SquadTemplateTag))
	{
		NewController->ApplyConfigDataAsset(SquadConfig);
	}

	ActiveSquads.Add(NewID, NewController);

	// Log
	TArray<FString> MemberNames;
	for (AActor* Member : Members)
	{
		MemberNames.Add(Member ? Member->GetName() : TEXT("None"));
	}
	NEON_UE_LOG(this, LogNeonSquad, Log, TEXT("Squad %d Created with %d members: %s, TemplateTag=%s"),
		NewID, Members.Num(), *FString::Join(MemberNames, TEXT(", ")), *SquadTemplateTag.ToString());

	// Update Replicator
	if (Replicator)
	{
		FNeonSquadReplicatedInfo RepInfo;
		RepInfo.SquadID = NewID;
		RepInfo.LeaderID = 0; // Default leader
		Replicator->Server_UpdateSquadInfo(NewID, RepInfo);
	}

	return NewID;
}

const UNeonAISquadConfigDataAsset* UNeonSquadManagerSubsystem::ResolveSquadConfigByTemplateTag(const FGameplayTag& SquadTemplateTag) const
{
	if (!SquadTemplateTag.IsValid())
	{
		return nullptr;
	}

	const UNeonAISquadSettings* SquadSettings = UNeonAISquadSettings::Get();
	if (!SquadSettings)
	{
		NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("ResolveSquadConfigByTemplateTag failed: SquadSettings is invalid."));
		return nullptr;
	}

	UDataRegistrySubsystem* RegistrySubsystem = UDataRegistrySubsystem::Get();
	if (!RegistrySubsystem)
	{
		NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("ResolveSquadConfigByTemplateTag failed: DataRegistrySubsystem is invalid."));
		return nullptr;
	}

	const FDataRegistryId RegistryId(SquadSettings->RegistryType_SquadTemplate, SquadTemplateTag.GetTagName());
	const FNeonAISquadTemplateConfigTableRow* Row = RegistrySubsystem->GetCachedItem<FNeonAISquadTemplateConfigTableRow>(RegistryId);
	if (!Row)
	{
		NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("ResolveSquadConfigByTemplateTag failed: DR row not found. RegistryType=%s, Tag=%s"),
			*SquadSettings->RegistryType_SquadTemplate.ToString(), *SquadTemplateTag.ToString());
		return nullptr;
	}

	if (Row->SquadConfigAsset.IsNull())
	{
		NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("ResolveSquadConfigByTemplateTag failed: SquadConfigAsset is null. Tag=%s"),
			*SquadTemplateTag.ToString());
		return nullptr;
	}

	const UNeonAISquadConfigDataAsset* SquadConfig = Row->SquadConfigAsset.LoadSynchronous();
	if (!SquadConfig)
	{
		NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("ResolveSquadConfigByTemplateTag failed: SquadConfigAsset load failed. Tag=%s, Asset=%s"),
			*SquadTemplateTag.ToString(), *Row->SquadConfigAsset.ToString());
		return nullptr;
	}

	return SquadConfig;
}

int32 UNeonSquadManagerSubsystem::AddMembersToSquad(int32 SquadID, const TArray<AActor*>& Members)
{
	// Authority Only Check
	if (GetWorld()->GetNetMode() == NM_Client)
	{
		NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("AddMembersToSquad called on Client. Ignored."));
		return InvalidSquadID;
	}

	if (Members.Num() == 0)
	{
		return SquadID;
	}

	UNeonSquadController *Controller = GetSquadController(SquadID);
	if (!Controller)
	{
		NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("AddMembersToSquad failed. Invalid SquadID=%d"), SquadID);
		return InvalidSquadID;
	}

	TArray<AActor*> ValidMembers;
	for (AActor* Member : Members)
	{
		if (Member && Member->Implements<UNeonSquadMemberInterface>())
		{
			ValidMembers.Add(Member);
		}
	}

	if (ValidMembers.Num() == 0)
	{
		return SquadID;
	}

	Controller->AddMembers(ValidMembers);

	// Debug log
	TArray<FString> MemberNames;
	for (AActor* Member : ValidMembers)
	{
		MemberNames.Add(Member ? Member->GetName() : TEXT("None"));
	}
	NEON_UE_LOG(this, LogNeonSquad, Log, TEXT("Squad %d AddMembers: %s"), SquadID, *FString::Join(MemberNames, TEXT(", ")));

	return SquadID;
}

void UNeonSquadManagerSubsystem::RemoveMemberFromSquad(int32 SquadID, AActor* Member)
{
	// Authority Only Check
	if (GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}

	if (!Member)
	{
		return;
	}

	UNeonSquadController* Controller = GetSquadController(SquadID);
	if (!Controller)
	{
		NEON_UE_LOG(this, LogNeonSquad, Verbose, TEXT("RemoveMemberFromSquad ignored. Invalid SquadID=%d"), SquadID);
		return;
	}

	Controller->RemoveMember(Member, false);

	if (Controller->GetMembers().Num() == 0)
	{
		DisbandSquad(SquadID);
	}
}

void UNeonSquadManagerSubsystem::DisbandSquad(int32 SquadID)
{
	// Authority Only Check
	if (GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}

	if (ActiveSquads.Contains(SquadID))
	{
		// Cleanup Logic (Notify members, etc)
		if (UNeonSquadController* Controller = ActiveSquads[SquadID])
		{
			TArray<FString> MemberNames;
			for (const FNeonSquadMemberInfo& Info : Controller->GetMembers())
			{
				MemberNames.Add(Info.AgentActor ? Info.AgentActor->GetName() : TEXT("None"));
			}
			NEON_UE_LOG(this, LogNeonSquad, Log, TEXT("Squad %d Disbanding, members: %s"), SquadID, *FString::Join(MemberNames, TEXT(", ")));
		}

		ActiveSquads.Remove(SquadID);

		if (Replicator)
		{
			Replicator->Server_RemoveSquadInfo(SquadID);
		}

		NEON_UE_LOG(this, LogNeonSquad, Log, TEXT("Squad %d Disbanded"), SquadID);
	}
}

UNeonSquadController* UNeonSquadManagerSubsystem::GetSquadController(int32 SquadID) const
{
	if (const TObjectPtr<UNeonSquadController>* Found = ActiveSquads.Find(SquadID))
	{
		return *Found;
	}
	return nullptr;
}

int32 UNeonSquadManagerSubsystem::GetSquadIDForActor(AActor* Actor) const
{
	if (!Actor || !Actor->Implements<UNeonSquadMemberInterface>())
		return InvalidSquadID;

	// In the future optimizing this lookup would be good (e.g. reverse map or member property)
	// For now we trust the interface function to query the member itself
	return INeonSquadMemberInterface::Execute_GetSquadID(Actor);
}

bool UNeonSquadManagerSubsystem::IsActorInSquad(AActor* Actor) const
{
	int32 SquadID = GetSquadIDForActor(Actor);
	return SquadID != InvalidSquadID;
}

bool UNeonSquadManagerSubsystem::IsActorSquadLeader(AActor* Actor) const
{
	if (Actor == nullptr)
	{
		return false;
	}
	int32 SquadID = GetSquadIDForActor(Actor);
	if (SquadID == InvalidSquadID)
	{
		return false;
	}

	UNeonSquadController* Controller = GetSquadController(SquadID);
	if (!Controller)
	{
		return false;
	}

	return Controller->GetLeader() == Actor;
}

bool UNeonSquadManagerSubsystem::AreSquadMembersInFormation(int32 SquadID, float DistanceTolerance,
	float SpeedTolerance) const
{
	UNeonSquadController* Controller = GetSquadController(SquadID);
	if (!Controller)
	{
		return false;
	}

	return Controller->AreMembersInFormation(DistanceTolerance, SpeedTolerance);
}

UNeonSquadManagerSubsystem* UNeonSquadManagerSubsystem::Get(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	UWorld* World = WorldContextObject->GetWorld();
	return World ? World->GetSubsystem<UNeonSquadManagerSubsystem>() : nullptr;
}
