#include "NeonMassAIServerRepresentationProcessor.h"
#include "MassRepresentationSubsystem.h"
#include "MassRepresentationUtils.h"
#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "Engine/World.h"
#include "MassRepresentationActorManagement.h"
#include "MassExecutionContext.h"
#include "NeonMassAICommon.h"

//----------------------------------------------------------------------//
// UNeonMassAIServerRepresentationProcessor
//----------------------------------------------------------------------//
UNeonMassAIServerRepresentationProcessor::UNeonMassAIServerRepresentationProcessor()
{
	ExecutionFlags = (int32)EProcessorExecutionFlags::Server | (int32)EProcessorExecutionFlags::Standalone;
	bAutoRegisterWithProcessingPhases = true;
	bRequiresGameThreadExecution = true;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LOD);
}

void UNeonMassAIServerRepresentationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::ConfigureQueries(EntityManager);

	EntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	//EntityQuery.AddConstSharedRequirement<FNeonAIVisualizationParameters>(EMassFragmentPresence::All);
}

void UNeonMassAIServerRepresentationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonMassAIServerRepresentation"));
	Super::Execute(EntityManager, Context);
}