#include "NeonMassAICharacterDeadProcessor.h"

#include "MassCommonTypes.h"
#include "MassExecutionContext.h"
#include "NeonMassAICommon.h"
#include "MassSignalSubsystem.h"

UNeonMassAICharacterDeadStartProcessor::UNeonMassAICharacterDeadStartProcessor()
{
	ExecutionOrder.ExecuteBefore.Add(UE::Mass::ProcessorGroupNames::SyncWorldToMass);
}

void UNeonMassAICharacterDeadStartProcessor::InitializeInternal(UObject& Owner,
	const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::InitializeInternal(Owner, EntityManager);

	UMassSignalSubsystem* SignalSubsystem = UWorld::GetSubsystem<UMassSignalSubsystem>(Owner.GetWorld());
	SubscribeToSignal(*SignalSubsystem, UE::NeonMassAI::CharacterDeadStartSignal);
}

void UNeonMassAICharacterDeadStartProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery.AddRequirement<FNeonAICharacterFragment>(EMassFragmentAccess::ReadOnly);
}

void UNeonMassAICharacterDeadStartProcessor::SignalEntities(FMassEntityManager& EntityManager,
	FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals)
{
	EntityQuery.ForEachEntityChunk(Context, [](const FMassExecutionContext& ExecutionContext)
	{
		const int32 EntityNum = ExecutionContext.GetNumEntities();
		
		for (int32 Index = 0; Index < EntityNum; ++Index)
		{
			ExecutionContext.Defer().AddTag<FNeonAIDeadTag>(ExecutionContext.GetEntity(Index));
		}
	});
}

UNeonMassAICharacterDeadFinishProcesser::UNeonMassAICharacterDeadFinishProcesser()
{
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::UpdateWorldFromMass);
	//ExecutionFlags = (int32)(EProcessorExecutionFlags::Server) | (int32)EProcessorExecutionFlags::Standalone;
}

void UNeonMassAICharacterDeadFinishProcesser::InitializeInternal(UObject& Owner,
	const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::InitializeInternal(Owner, EntityManager);

	UMassSignalSubsystem* SignalSubsystem = UWorld::GetSubsystem<UMassSignalSubsystem>(Owner.GetWorld());
	SubscribeToSignal(*SignalSubsystem, UE::NeonMassAI::CharacterDeadFinishSignal);
}

void UNeonMassAICharacterDeadFinishProcesser::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery.AddRequirement<FNeonAICharacterFragment>(EMassFragmentAccess::ReadOnly);
}

void UNeonMassAICharacterDeadFinishProcesser::SignalEntities(FMassEntityManager& EntityManager,
	FMassExecutionContext& Context, FMassSignalNameLookup& EntitySignals)
{
	TArray<FMassEntityHandle> EntitiesToRecycle;
	
	EntityQuery.ForEachEntityChunk(Context, [&EntitiesToRecycle](const FMassExecutionContext& ExecutionContext)
	{
		const int32 EntityNum = ExecutionContext.GetNumEntities();
		
		for (int32 Index = 0; Index < EntityNum; ++Index)
		{
			EntitiesToRecycle.Add(ExecutionContext.GetEntity(Index));
		}
	});

	Context.Defer().DestroyEntities(EntitiesToRecycle);
}