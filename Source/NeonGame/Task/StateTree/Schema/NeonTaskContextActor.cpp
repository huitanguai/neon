#include "NeonTaskContextActor.h"
#include "StateTreeTypes.h"
#include "TimerManager.h"
#include "AI/Spawn/PCG/NeonAISpawnLevelActor.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Task/NeonTaskLevelInstance.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

ANeonTaskContextActor::ANeonTaskContextActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
}

void ANeonTaskContextActor::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonTaskContextActor::RegisterAll()
{
	TaskContextActorUniqueId = FGuid::NewGuid();
	RegisterToOuterLevelInstance();
}

void ANeonTaskContextActor::OnRep_TaskContextActorUniqueId()
{
	UE_LOG(LogStateTree, Log, TEXT("ANeonTaskContextActor::OnRep_TaskContextActorUniqueId 客户端收到 UniqueId: %s"),
	       *GetTaskContextActorUniqueId().ToString());
	RegisterToOuterLevelInstance();
	// GUID只同步一次，所以当其同步回调时，视为客户端任务Actor网络连接稳定了（临时）。
	OnClientLogin();
}

void ANeonTaskContextActor::RegisterToOuterLevelInstance()
{
	UE_LOG(LogStateTree, Log, TEXT("ANeonTaskContextActor::RegisterToOuterLevelInstance()"));
	ANeonTaskLevelInstance* NeonTaskLevelInstance = Cast<ANeonTaskLevelInstance>(
		UNeonBlueprintFunctionLibrary::GetActorOuterLevelInstance(this));
	if (!IsValid(NeonTaskLevelInstance))
	{
		return;
	}

	NeonTaskLevelInstance->RegisterTaskContextActor(this);
}

FGuid ANeonTaskContextActor::GetTaskContextActorUniqueId() const
{
	return TaskContextActorUniqueId;
}

int32 ANeonTaskContextActor::GetTaskId() const
{
	return TaskId;
}

void ANeonTaskContextActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANeonTaskContextActor, TaskContextActorUniqueId);
}
