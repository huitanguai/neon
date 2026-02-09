// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonMassAIClientVisualizationLODProcessor.h"
#include "MassCommonFragments.h"
#include "MassCommonTypes.h"
#include "MassExecutionContext.h"
#include "MassEntityManager.h"
#include "MassRepresentationFragments.h"
#include "NeonMassAICommon.h"

namespace UE::NeonMassAI
{
	int32 bDebugClientVisualizationLOD = 0;
	FAutoConsoleVariableRef CVarDebugClientVisualizationLOD(TEXT("neon.mass.debug.ClientVisualizationLOD"), bDebugClientVisualizationLOD, TEXT("Debug mass ai client visualization LOD"), ECVF_Cheat);

	int32 GNeonAITurnOffClientVisualization = 0;
	FAutoConsoleVariableRef CVarTurnOffClientVisualization(TEXT("neon.mass.TurnOffClientVisualization"), GNeonAITurnOffClientVisualization, TEXT("Turn off client visualization"), ECVF_Cheat);
} // UE::NeonMassAI

//----------------------------------------------------------------------//
// UNeonMassAIClientVisualizationLODProcessor
//----------------------------------------------------------------------//
UNeonMassAIClientVisualizationLODProcessor::UNeonMassAIClientVisualizationLODProcessor()
{
	bAutoRegisterWithProcessingPhases = true;

	ExecutionFlags = (int32)EProcessorExecutionFlags::Client;

	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::LOD;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LODCollector);
}

void UNeonMassAIClientVisualizationLODProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::ConfigureQueries(EntityManager);

	CloseEntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	CloseEntityAdjustDistanceQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	FarEntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	DebugEntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);

	FilterTag = FNeonAITag::StaticStruct();
}

void UNeonMassAIClientVisualizationLODProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();

	ForceOffLOD((bool)UE::NeonMassAI::GNeonAITurnOffClientVisualization);

	TRACE_CPUPROFILER_EVENT_SCOPE(NeonMassAIClientVisualizationLOD)

	Super::Execute(EntityManager, Context);

#if WITH_MASSGAMEPLAY_DEBUG
	if (UE::NeonMassAI::bDebugClientVisualizationLOD)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(DebugDisplayLOD)

		DebugEntityQuery.ForEachEntityChunk(EntityManager, Context, [World](FMassExecutionContext& Context)
		{
			FMassVisualizationLODSharedFragment& LODSharedFragment = Context.GetMutableSharedFragment<FMassVisualizationLODSharedFragment>();
			const TConstArrayView<FTransformFragment> LocationList = Context.GetFragmentView<FTransformFragment>();
			const TConstArrayView<FMassRepresentationLODFragment> VisualizationLODList = Context.GetFragmentView<FMassRepresentationLODFragment>();
			LODSharedFragment.LODCalculator.DebugDisplayLOD(Context, VisualizationLODList, LocationList, World);
		});
	}
#endif // WITH_MASSGAMEPLAY_DEBUG
}
