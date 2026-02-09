#include "NeonMassAIRepresentationSubsystem.h"

#include "NeonMassAICommon.h"

void UNeonMassAIRepresentationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TSubclassOf<UMassActorSpawnerSubsystem> SpawnerSubsystemClass = UE::NeonMassAI::DetermineActorSpawnerSubsystemClass(GetWorldRef());
	if (SpawnerSubsystemClass)
	{
		ActorSpawnerSubsystem = Cast<UMassActorSpawnerSubsystem>(Collection.InitializeDependency(SpawnerSubsystemClass));
		ensureMsgf(ActorSpawnerSubsystem, TEXT("Trying to initialize dependency on class %s failed."), *SpawnerSubsystemClass->GetName());
	}
}

void UNeonMassAIRepresentationSubsystem::Deinitialize()
{
	ActorSpawnerSubsystem = nullptr;
	Super::Deinitialize();
}

// bool UNeonMassAIRepresentationSubsystem::ForceReleaseEntityAgent(const FMassEntityHandle EntityHandle)
// {
// 	const int32 RefCount = --HandledMassAgents.FindChecked(EntityHandle);
// 	checkf(RefCount >= 0, TEXT("RefCount is expected to be greater than or equal to 0"));
// 	if (RefCount == 0)
// 	{
// 		HandledMassAgents.Remove(EntityHandle);
// 		return true;
// 	}
// 	return false;
// }
//
// void UNeonMassAIRepresentationSubsystem::ForceRegisterEntityAgent(const FMassEntityHandle EntityHandle)
// {
// 	++HandledMassAgents.FindOrAdd(EntityHandle);
// }
