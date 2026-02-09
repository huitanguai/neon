// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Mass/NeonMassAILODCollectorProcessor.h"

#include "NeonMassAIClientVisualizationLODProcessor.h"
#include "NeonMassAICommon.h"
#include "NeonMassAIVisualizationTrait.h"

//----------------------------------------------------------------------//
// UNeonMassAILODCollectorProcessor
//----------------------------------------------------------------------//
UNeonMassAILODCollectorProcessor::UNeonMassAILODCollectorProcessor()
{
	bAutoRegisterWithProcessingPhases = true;

	ExecutionFlags = (int32)(EProcessorExecutionFlags::AllNetModes);
}

void UNeonMassAILODCollectorProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::ConfigureQueries(EntityManager);
	
	EntityQuery_NotVisibleRangeAndOffLOD.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery_OnLODOnly.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery_VisibleRangeAndOnLOD.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery_VisibleRangeOnly.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);

	EntityQuery_NotVisibleRangeAndOffLOD.AddTagRequirement<FNeonMassCollectDistanceLODViewerInfoTag>(EMassFragmentPresence::None);
	EntityQuery_OnLODOnly.AddTagRequirement<FNeonMassCollectDistanceLODViewerInfoTag>(EMassFragmentPresence::None);
	EntityQuery_VisibleRangeAndOnLOD.AddTagRequirement<FNeonMassCollectDistanceLODViewerInfoTag>(EMassFragmentPresence::None);
	EntityQuery_VisibleRangeOnly.AddTagRequirement<FNeonMassCollectDistanceLODViewerInfoTag>(EMassFragmentPresence::None);
}

void UNeonMassAILODCollectorProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(NeonMassAILODCollector)
	Super::Execute(EntityManager, Context);
}

void UNeonMassAILODDistanceCollectorProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::ConfigureQueries(EntityManager);
	
	EntityQuery_RelevantRangeAndOnLOD.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery_OnLODOnly.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery_RelevantRangeOnly.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery_NotRelevantRangeAndOffLOD.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);

	// 清理掉DistanceCollector原生使用的Tag
	FMassTagBitSet ParentLODViewerInfoTag(*FMassCollectDistanceLODViewerInfoTag::StaticStruct());
	EntityQuery_RelevantRangeAndOnLOD.ClearTagRequirements(ParentLODViewerInfoTag);
	EntityQuery_OnLODOnly.ClearTagRequirements(ParentLODViewerInfoTag);
	EntityQuery_RelevantRangeOnly.ClearTagRequirements(ParentLODViewerInfoTag);
	EntityQuery_NotRelevantRangeAndOffLOD.ClearTagRequirements(ParentLODViewerInfoTag);

	EntityQuery_RelevantRangeAndOnLOD.AddTagRequirement<FNeonMassCollectDistanceLODViewerInfoTag>(EMassFragmentPresence::All);
	EntityQuery_OnLODOnly.AddTagRequirement<FNeonMassCollectDistanceLODViewerInfoTag>(EMassFragmentPresence::All);
	EntityQuery_RelevantRangeOnly.AddTagRequirement<FNeonMassCollectDistanceLODViewerInfoTag>(EMassFragmentPresence::All);
	EntityQuery_NotRelevantRangeAndOffLOD.AddTagRequirement<FNeonMassCollectDistanceLODViewerInfoTag>(EMassFragmentPresence::All);
}

