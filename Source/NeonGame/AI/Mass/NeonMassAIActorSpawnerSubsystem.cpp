#include "NeonMassAIActorSpawnerSubsystem.h"

#include "MassAgentComponent.h"
#include "MassCommonFragments.h"
#include "MassEntitySubsystem.h"
#include "MassEntityView.h"
#include "NeonMassAgentComponent.h"
#include "NeonMassAICommon.h"
#include "NeonMassAIEntitySubsystem.h"
#include "ActorPooling/NeonActorPoolSubsystem.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "Engine/World.h"

/**
 * UNeonMassAIActorSpawnerSubsystem
 *
 *	Subsystem for spawning AI Actors on the server.
 */

UNeonMassAIServerActorSpawnerSubsystem::UNeonMassAIServerActorSpawnerSubsystem()
{
	// Mass默认对象池＋项目对象池系统管理
	bActorPoolingEnabled = true;
}

bool UNeonMassAIServerActorSpawnerSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	
	UWorld* World = Cast<UWorld>(Outer);
	return (World != nullptr && World->GetNetMode() != NM_Client);
}

void UNeonMassAIServerActorSpawnerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UMassEntitySubsystem* EntitySubsystem = Collection.InitializeDependency<UMassEntitySubsystem>();
	check(EntitySubsystem);
	EntityManager = EntitySubsystem->GetMutableEntityManager().AsShared();
}

void UNeonMassAIServerActorSpawnerSubsystem::Deinitialize()
{
	EntityManager.Reset();
	SpawnedActors.Reset();
	
	Super::Deinitialize();
}

ESpawnRequestStatus UNeonMassAIServerActorSpawnerSubsystem::SpawnOrRetrieveFromPool(FConstStructView SpawnRequestView,
	TObjectPtr<AActor>& OutSpawnedActor)
{
	return Super::SpawnOrRetrieveFromPool(SpawnRequestView, OutSpawnedActor);
}

ESpawnRequestStatus UNeonMassAIServerActorSpawnerSubsystem::SpawnActor(FConstStructView SpawnRequestView,
	TObjectPtr<AActor>& OutSpawnedActor, FActorSpawnParameters& InOutSpawnParameters) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonMassAIServerActorSpawnerSubsystem::SpawnActor);
	
	UWorld* World = GetWorld();
	check(World);
	check(World->GetNetMode() != NM_Client);

	const FMassActorSpawnRequest& SpawnRequest = SpawnRequestView.Get<const FMassActorSpawnRequest>();

	if (SpawnRequest.Guid.IsValid())
	{
		// offsetting `D` by 1 since `0` has special meaning for FNames
		InOutSpawnParameters.Name = FName(FString::Printf(TEXT("%s_%ud_%ud_%ud"), *SpawnRequest.Template->GetName(), SpawnRequest.Guid.A, SpawnRequest.Guid.B, SpawnRequest.Guid.C), SpawnRequest.Guid.D + 1);
		//InOutSpawnParameters.OverrideLevel = InOutSpawnParameters.OverrideLevel ? OverrideLevel : World->GetCurrentLevel();

		OutSpawnedActor = FindActorByName(InOutSpawnParameters.Name, InOutSpawnParameters.OverrideLevel ? InOutSpawnParameters.OverrideLevel : World->GetCurrentLevel());
		if (OutSpawnedActor)
		{
			OutSpawnedActor->SetActorEnableCollision(true);
			OutSpawnedActor->SetActorHiddenInGame(false);
			return ESpawnRequestStatus::Succeeded;
		}
	}

	if (!EntityManager || !EntityManager->IsEntityValid(SpawnRequest.MassAgent))
	{
		UE_LOG(LogNeonMassAI, Error, TEXT("UNeonMassAIServerActorSpawnerSubsystem::SpawnActor failed, Entity %d is not valid"), SpawnRequest.MassAgent.Index);
		return ESpawnRequestStatus::Failed;
	}

	UNeonAISpawnSubsystem* SpawnSubsystem = GetWorld()->GetSubsystem<UNeonAISpawnSubsystem>();
	if (!SpawnSubsystem)
	{
		UE_LOG(LogNeonMassAI, Error, TEXT("UNeonMassAIServerActorSpawnerSubsystem::SpawnActor failed, NeonAISpawnSubsystem is null"));
		return ESpawnRequestStatus::Failed;
	}

	const FMassEntityView EntityView(*EntityManager.Get(), SpawnRequest.MassAgent);
	FNeonAISpawnFragment* SpawnFragment = EntityView.GetFragmentDataPtr<FNeonAISpawnFragment>();
	FTransformFragment* TransformFragment = EntityView.GetFragmentDataPtr<FTransformFragment>();
	check(SpawnFragment && TransformFragment);

	FNeonAISpawnRuntimeParameters RuntimeSpawnParams;
	RuntimeSpawnParams.SpawnTransform = TransformFragment->GetTransform();
	RuntimeSpawnParams.SpawnType = SpawnFragment->SpawnType;
	RuntimeSpawnParams.OverrideBehavior = SpawnFragment->BehaviorTag;
	RuntimeSpawnParams.MassEntityHandle = SpawnRequest.MassAgent;
	RuntimeSpawnParams.OverrideConfigAssets = SpawnFragment->OverrideConfigAssets;
	RuntimeSpawnParams.Level = SpawnFragment->Level;
	RuntimeSpawnParams.TerritoryID = SpawnFragment->TerritoryID;
	RuntimeSpawnParams.AffiliationTags = SpawnFragment->AffiliationTags;

	FNeonAISpawnParameters SpawnParams = SpawnSubsystem->MakeSpawnParametersSync(SpawnFragment->Type, RuntimeSpawnParams);
	FNeonAISpawnResult SpawnResult = SpawnSubsystem->SpawnAI(SpawnParams);
	OutSpawnedActor = SpawnResult.Pawn;
	
	if (IsValid(OutSpawnedActor))
	{
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(OutSpawnedActor))
		{
			AICharacter->SetDerivedFromMassEntity(true);
		}
		
		// 广播实体已 spawn
		if (OnEntityActorSpawned.IsBound())
		{
			OnEntityActorSpawned.Broadcast(SpawnRequest.MassAgent, OutSpawnedActor);
		}
		
		SpawnedActors.Add(SpawnRequest.SpawnedActor, SpawnRequest.MassAgent);
	}

	UE_LOG(LogNeonMassAI, Log, TEXT("UNeonMassAIServerActorSpawnerSubsystem::SpawnActor for MassAgentEntityHandle: %s, SpawnedActor: %s"), *SpawnRequest.MassAgent.DebugGetDescription(), *GetNameSafe(OutSpawnedActor));
	
	return SpawnResult.SpawnSuccess ? ESpawnRequestStatus::Succeeded : ESpawnRequestStatus::Failed;
}

bool UNeonMassAIServerActorSpawnerSubsystem::ReleaseActorToPool(AActor* Actor)
{
	if (INeonActorPoolInterface* ActorPoolInterface = Cast<INeonActorPoolInterface>(Actor))
	{
		if (UMassAgentComponent* AgentComp = Actor->FindComponentByClass<UMassAgentComponent>())
		{
			if (!AgentComp->IsReadyForPooling())
			{
				UE_LOG(LogNeonMassAI, Warning, TEXT("UNeonMassAIServerActorSpawnerSubsystem::ReleaseActorToPool failed, Actor %s is not ready for pooling"), *Actor->GetName());
				return false;
			}
		}
		
		if (ActorPoolInterface->IsManagedByPool())
		{
			if (!ActorPoolInterface->IsPoolObject())
			{
				return UNeonActorPoolSubsystem::Get(this)->ReturnToPool(Actor);
			}
			else
			{
				UE_LOG(LogNeonMassAI, Error, TEXT("UNeonMassAIServerActorSpawnerSubsystem::ReleaseActorToPool failed, Actor %s is already a pool object"), *Actor->GetName());
				return false;
			}
		}
	}
	return Super::ReleaseActorToPool(Actor);
}

void UNeonMassAIServerActorSpawnerSubsystem::DestroyActor(AActor* Actor, bool bImmediate)
{
	UE_LOG(LogNeonMassAI, Log, TEXT("UNeonMassAIServerActorSpawnerSubsystem::DestroyActor for Actor: %s, bImmediate: %d"), *GetNameSafe(Actor), bImmediate);
	// 发送Actor与Entity解绑事件
	// Actor与EntityHandle的关联关系在其他系统已删除，因此使用单独的缓存数据查询对应Entity
	if (IsValid(Actor) && SpawnedActors.Contains(Actor))
	{
		if (OnEntityActorDespawned.IsBound())
		{
			OnEntityActorDespawned.Broadcast(SpawnedActors[Actor], Actor);
		}
		SpawnedActors.Remove(Actor);
	}
	Super::DestroyActor(Actor, bImmediate);
}

/**
 * UNeonMassAIClientActorSpawnerSubsystem
 *
 *	Subsystem for spawning AI Actors on the client.
 */

bool UNeonMassAIClientActorSpawnerSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	
	UWorld* World = Cast<UWorld>(Outer);
	return (World != nullptr && World->GetNetMode() == NM_Client);
}

ESpawnRequestStatus UNeonMassAIClientActorSpawnerSubsystem::SpawnOrRetrieveFromPool(FConstStructView SpawnRequestView,
	TObjectPtr<AActor>& OutSpawnedActor)
{
	ensureMsgf(false, TEXT("UNeonMassAIClientActorSpawnerSubsystem::SpawnOrRetrieveFromPool unexpectedly called on client where we shouldn't ever be trying to spawn new actors."));

	return ESpawnRequestStatus::Pending;
}

ESpawnRequestStatus UNeonMassAIClientActorSpawnerSubsystem::SpawnActor(FConstStructView SpawnRequestView,
                                                                       TObjectPtr<AActor>& OutSpawnedActor, FActorSpawnParameters& InOutSpawnParameters) const
{
	ensureMsgf(false, TEXT("UNeonMassAIClientActorSpawnerSubsystem::SpawnActor unexpectedly called on client where we shouldn't ever be trying to spawn new actors."));

	return ESpawnRequestStatus::Pending;
}

bool UNeonMassAIClientActorSpawnerSubsystem::ReleaseActorToPool(AActor* Actor)
{
	return Super::ReleaseActorToPool(Actor);
}
