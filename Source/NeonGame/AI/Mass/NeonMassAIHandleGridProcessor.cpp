#include "NeonMassAIHandleGridProcessor.h"

#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "NeonMassAICommon.h"
#include "AI/Subsystem/NeonAIManager.h"

UNeonMassAIHandleGridProcessor::UNeonMassAIHandleGridProcessor()
	: EntityQuery(*this)
{
	bAutoRegisterWithProcessingPhases = true;
	ExecutionFlags = (int32)EProcessorExecutionFlags::AllNetModes;
	bRequiresGameThreadExecution = true;
	ProcessingPhase = EMassProcessingPhase::PostPhysics;
}

void UNeonMassAIHandleGridProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FNeonAICharacterFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FNeonAISpawnFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
	EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
}

void UNeonMassAIHandleGridProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	if (!World)
	{
		return;
	}

	UNeonAIManager* AIManager = World->GetSubsystem<UNeonAIManager>();
	if (!AIManager)
	{
		return;
	}

	EntityQuery.ForEachEntityChunk(Context, [AIManager](FMassExecutionContext& ExecutionContext)
	{
		const TConstArrayView<FTransformFragment> TransformList = ExecutionContext.GetFragmentView<FTransformFragment>();
		const TConstArrayView<FNeonAICharacterFragment> CharacterList = ExecutionContext.GetFragmentView<FNeonAICharacterFragment>();
		const TConstArrayView<FNeonAISpawnFragment> SpawnList = ExecutionContext.GetFragmentView<FNeonAISpawnFragment>();
		const TConstArrayView<FAgentRadiusFragment> RadiusList = ExecutionContext.GetFragmentView<FAgentRadiusFragment>();

		for (FMassExecutionContext::FEntityIterator EntityIt = ExecutionContext.CreateEntityIterator(); EntityIt; ++EntityIt)
		{
			const FNeonAICharacterFragment& CharacterFragment = CharacterList[EntityIt];
			if (!CharacterFragment.AIHandle.IsValid())
			{
				continue;
			}

			const FVector Location = TransformList[EntityIt].GetTransform().GetLocation();
			const float Radius = RadiusList.IsEmpty() ? 0.f : RadiusList[EntityIt].Radius;
			const ENeonAISpawnType SpawnType = SpawnList.IsEmpty() ? ENeonAISpawnType::Default : SpawnList[EntityIt].SpawnType;

			AIManager->UpsertHandleGridEntry(CharacterFragment.AIHandle, SpawnType, Location, Radius);
		}
	});
}

UNeonMassAIHandleGridRemoverProcessor::UNeonMassAIHandleGridRemoverProcessor()
	: EntityQuery(*this)
{
	ObservedType = FNeonAICharacterFragment::StaticStruct();
	ObservedOperations = EMassObservedOperationFlags::Remove;
	ExecutionFlags = (int32)EProcessorExecutionFlags::AllNetModes;
	bRequiresGameThreadExecution = true;
}

void UNeonMassAIHandleGridRemoverProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FNeonAICharacterFragment>(EMassFragmentAccess::ReadOnly);
}

void UNeonMassAIHandleGridRemoverProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	if (!World)
	{
		return;
	}

	UNeonAIManager* AIManager = World->GetSubsystem<UNeonAIManager>();
	if (!AIManager)
	{
		return;
	}

	EntityQuery.ForEachEntityChunk(Context, [AIManager](FMassExecutionContext& ExecutionContext)
	{
		const TConstArrayView<FNeonAICharacterFragment> CharacterList = ExecutionContext.GetFragmentView<FNeonAICharacterFragment>();
		for (FMassExecutionContext::FEntityIterator EntityIt = ExecutionContext.CreateEntityIterator(); EntityIt; ++EntityIt)
		{
			const FNeonAIHandle Handle = CharacterList[EntityIt].AIHandle;
			if (Handle.IsValid())
			{
				AIManager->RemoveHandleGridEntry(Handle);
			}
		}
	});
}
