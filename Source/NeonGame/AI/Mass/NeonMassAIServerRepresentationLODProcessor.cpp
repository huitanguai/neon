
#include "NeonMassAIServerRepresentationLODProcessor.h"
#include "MassRepresentationUtils.h"
#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "Engine/World.h"
#include "MassRepresentationActorManagement.h"
#include "MassExecutionContext.h"
#include "MassRepresentationFragments.h"
#include "MassSignalSubsystem.h"
#include "NeonMassAICommon.h"
#include "NeonMassAIVisualizationTrait.h"

namespace UE::NeonMassAI
{
	int32 bDebugServerRepresentationLOD = 0;
	FAutoConsoleVariableRef CVarDebugServerRepresentationLOD(TEXT("neon.mass.debug.ServerRepresentationLOD"), bDebugServerRepresentationLOD, TEXT("Debug mass ai server representation LOD"), ECVF_Cheat);

	int32 GNeonAITurnOffVisualization = 0;
	FAutoConsoleVariableRef CVarTurnOffVisualization(TEXT("neon.mass.TurnOffVisualization"), GNeonAITurnOffVisualization, TEXT("Turn off visualization"), ECVF_Cheat);
}

//----------------------------------------------------------------------//
// UNeonMassAIServerRepresentationLODProcessor
//----------------------------------------------------------------------//
UNeonMassAIServerRepresentationLODProcessor::UNeonMassAIServerRepresentationLODProcessor()
	: DeadEntityLimitQuery(*this)
{
	bAutoRegisterWithProcessingPhases = true;
	ExecutionFlags = (int32)EProcessorExecutionFlags::Server | (int32)EProcessorExecutionFlags::Standalone;

	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::LOD;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LODCollector);
}

void UNeonMassAIServerRepresentationLODProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::ConfigureQueries(EntityManager);

	CloseEntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	CloseEntityAdjustDistanceQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	FarEntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	DebugEntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);

	FilterTag = FNeonAITag::StaticStruct();

	DeadEntityLimitQuery.AddTagRequirement<FNeonAIDeadTag>(EMassFragmentPresence::All);
	DeadEntityLimitQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	DeadEntityLimitQuery.AddTagRequirement<FMassVisualizationLODProcessorTag>(EMassFragmentPresence::All);
	DeadEntityLimitQuery.AddRequirement<FMassViewerInfoFragment>(EMassFragmentAccess::ReadOnly);
	DeadEntityLimitQuery.AddRequirement<FMassRepresentationLODFragment>(EMassFragmentAccess::ReadWrite);
	DeadEntityLimitQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	DeadEntityLimitQuery.AddConstSharedRequirement<FMassVisualizationLODParameters>();
	DeadEntityLimitQuery.AddSharedRequirement<FMassVisualizationLODSharedFragment>(EMassFragmentAccess::ReadWrite);
	DeadEntityLimitQuery.AddConstSharedRequirement<FMassRepresentationParameters>();
	
	ProcessorRequirements.AddSubsystemRequirement<UMassSignalSubsystem>(EMassFragmentAccess::ReadWrite);
}

void UNeonMassAIServerRepresentationLODProcessor::Execute(FMassEntityManager& EntityManager,
	FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();

	ForceOffLOD((bool)UE::NeonMassAI::GNeonAITurnOffVisualization);

	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonMassAIServerRepresentationLOD"));

	Super::Execute(EntityManager, Context);

	TArray<FMassEntityHandle> EntitiesToSignalDeadFinish;

	// 死亡的实体，LOD限制至不能重新生成Actor
	DeadEntityLimitQuery.ForEachEntityChunk(Context, [&EntitiesToSignalDeadFinish, World](FMassExecutionContext& Context)
	{
		FMassVisualizationLODSharedFragment& LODSharedFragment = Context.GetMutableSharedFragment<FMassVisualizationLODSharedFragment>();
		const FMassRepresentationParameters& RepresentationParams = Context.GetConstSharedFragment<FMassRepresentationParameters>();
		TArrayView<FMassRepresentationLODFragment> RepresentationLODList = Context.GetMutableFragmentView<FMassRepresentationLODFragment>();
		TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();

		for (int32 EntityIndex = 0; EntityIndex < RepresentationLODList.Num(); ++EntityIndex)
		{
			FMassRepresentationLODFragment& RepresentationLODFragment = RepresentationLODList[EntityIndex];
			const FTransformFragment& TransformFragment = TransformList[EntityIndex];

			// 死亡的实体，LOD限制至不能重新生成Actor
			EMassRepresentationType PrevRepresentationType = RepresentationParams.LODRepresentation[RepresentationLODFragment.PrevLOD];
			bool bPrevRepresentationTypeWithActor = PrevRepresentationType == EMassRepresentationType::HighResSpawnedActor || PrevRepresentationType == EMassRepresentationType::LowResSpawnedActor;

			EMassRepresentationType NewRepresentationType = RepresentationParams.LODRepresentation[RepresentationLODFragment.LOD];
			bool bNewRepresentationTypeWithActor = NewRepresentationType == EMassRepresentationType::HighResSpawnedActor || NewRepresentationType == EMassRepresentationType::LowResSpawnedActor;

			if (!bPrevRepresentationTypeWithActor && bNewRepresentationTypeWithActor)
			{
				RepresentationLODFragment.LOD = RepresentationLODFragment.PrevLOD;
			}

			// 
			if (!bPrevRepresentationTypeWithActor)
			{
				EntitiesToSignalDeadFinish.Add(Context.GetEntity(EntityIndex));
			}
		}
	});

	if (!EntitiesToSignalDeadFinish.IsEmpty())
	{
		if (UMassSignalSubsystem* SignalSubsystem = Context.GetMutableSubsystem<UMassSignalSubsystem>())
		{
			SignalSubsystem->SignalEntities(UE::NeonMassAI::CharacterDeadFinishSignal, EntitiesToSignalDeadFinish);
		}
	}

#if WITH_MASSGAMEPLAY_DEBUG
	if (UE::NeonMassAI::bDebugServerRepresentationLOD)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("DebugDisplayLOD"))
		DebugEntityQuery.ForEachEntityChunk(Context, [World](FMassExecutionContext& Context)
		{
			FMassVisualizationLODSharedFragment& LODSharedFragment = Context.GetMutableSharedFragment<FMassVisualizationLODSharedFragment>();
			TConstArrayView<FMassRepresentationLODFragment> RepresentationLODList = Context.GetFragmentView<FMassRepresentationLODFragment>();
			TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();
			LODSharedFragment.LODCalculator.DebugDisplayLOD(Context, RepresentationLODList, TransformList, World);
		});
	}
#endif
}

UNeonMassAIServerDistanceLODProcessor::UNeonMassAIServerDistanceLODProcessor()
	: CloseEntityAdjustDistanceQuery(*this),
	DeadEntityLimitQuery(*this)
	
{
	bAutoRegisterWithProcessingPhases = true;
	ExecutionFlags = (int32)EProcessorExecutionFlags::Server | (int32)EProcessorExecutionFlags::Standalone;

	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::LOD;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LODCollector);
}

void UNeonMassAIServerDistanceLODProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::ConfigureQueries(EntityManager);

	FilterTag = FNeonAITag::StaticStruct();

	CloseEntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	FarEntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	DebugEntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);

	// CloseEntityQuery.AddTagRequirement<FMassVisualizationLODProcessorTag>(EMassFragmentPresence::None);
	// FarEntityQuery.AddTagRequirement<FMassVisualizationLODProcessorTag>(EMassFragmentPresence::None);
	// DebugEntityQuery.AddTagRequirement<FMassVisualizationLODProcessorTag>(EMassFragmentPresence::None);

	CloseEntityQuery.AddConstSharedRequirement<FNeonMassDistanceLODMaxCountParams>();
	FarEntityQuery.AddConstSharedRequirement<FNeonMassDistanceLODMaxCountParams>();
	DebugEntityQuery.AddConstSharedRequirement<FNeonMassDistanceLODMaxCountParams>();

	// 清理掉DistanceLODProcessor原生使用的Tag
	FMassTagBitSet ParentLODViewerInfoTag(*FMassDistanceLODProcessorTag::StaticStruct());
	CloseEntityQuery.ClearTagRequirements(ParentLODViewerInfoTag);
	FarEntityQuery.ClearTagRequirements(ParentLODViewerInfoTag);
	DebugEntityQuery.ClearTagRequirements(ParentLODViewerInfoTag);

	CloseEntityQuery.AddTagRequirement<FNeonMassDistanceLODProcessorTag>(EMassFragmentPresence::All);
	FarEntityQuery.AddTagRequirement<FNeonMassDistanceLODProcessorTag>(EMassFragmentPresence::All);
	DebugEntityQuery.AddTagRequirement<FNeonMassDistanceLODProcessorTag>(EMassFragmentPresence::All);

	CloseEntityAdjustDistanceQuery = CloseEntityQuery;
	CloseEntityAdjustDistanceQuery.AddSharedRequirement<FNeonMassDistanceLODSharedFragment>(EMassFragmentAccess::ReadWrite);
	CloseEntityAdjustDistanceQuery.SetChunkFilter([](const FMassExecutionContext& Context)
	{
		const FNeonMassDistanceLODSharedFragment& LODSharedFragment = Context.GetSharedFragment<FNeonMassDistanceLODSharedFragment>();
		return LODSharedFragment.bHasAdjustedDistancesFromCount;
	});
	
	DeadEntityLimitQuery.AddTagRequirement<FNeonAIDeadTag>(EMassFragmentPresence::All);
	DeadEntityLimitQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	
	DeadEntityLimitQuery.AddTagRequirement<FNeonMassDistanceLODProcessorTag>(EMassFragmentPresence::All);
	DeadEntityLimitQuery.AddRequirement<FMassViewerInfoFragment>(EMassFragmentAccess::ReadOnly);
	DeadEntityLimitQuery.AddRequirement<FMassRepresentationLODFragment>(EMassFragmentAccess::ReadWrite);
	DeadEntityLimitQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	DeadEntityLimitQuery.AddConstSharedRequirement<FMassDistanceLODParameters>();
	DeadEntityLimitQuery.AddSharedRequirement<FMassDistanceLODSharedFragment>(EMassFragmentAccess::ReadWrite);
	DeadEntityLimitQuery.AddConstSharedRequirement<FMassRepresentationParameters>();
	
	ProcessorRequirements.AddSubsystemRequirement<UMassSignalSubsystem>(EMassFragmentAccess::ReadWrite);
}

void UNeonMassAIServerDistanceLODProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	
	ForceOffLOD((bool)UE::NeonMassAI::GNeonAITurnOffVisualization);

	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("UNeonMassAIServerDistanceLODProcessor"));

	Super::Execute(EntityManager, Context);

	// AdjustLODMaxCount
	if (bDoAdjustmentFromCount)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(AdjustDistanceAndLODFromCount)
		EntityManager.ForEachSharedFragment<FNeonMassDistanceLODSharedFragment>([this](FNeonMassDistanceLODSharedFragment& LODSharedFragment)
		{
			if (FilterTag == LODSharedFragment.FilterTag)
			{
				LODSharedFragment.bHasAdjustedDistancesFromCount = LODSharedFragment.LODCalculator.AdjustDistancesFromCount();
			}
		});

		CloseEntityAdjustDistanceQuery.ForEachEntityChunk(Context, [this](FMassExecutionContext& Context)
		{
			FNeonMassDistanceLODSharedFragment& LODSharedFragment = Context.GetMutableSharedFragment<FNeonMassDistanceLODSharedFragment>();
			TConstArrayView<FMassViewerInfoFragment> ViewerInfoList = Context.GetFragmentView<FMassViewerInfoFragment>();
			TArrayView<FMassRepresentationLODFragment> RepresentationLODList = Context.GetMutableFragmentView<FMassRepresentationLODFragment>();
			LODSharedFragment.LODCalculator.AdjustLODFromCount(Context, ViewerInfoList, RepresentationLODList);
		});
		// Far entities do not need to maximize count
	}

	TArray<FMassEntityHandle> EntitiesToSignalDeadFinish;

	// 死亡的实体，LOD限制至不能重新生成Actor
	DeadEntityLimitQuery.ForEachEntityChunk(Context, [&EntitiesToSignalDeadFinish, World](FMassExecutionContext& Context)
	{
		const FMassRepresentationParameters& RepresentationParams = Context.GetConstSharedFragment<FMassRepresentationParameters>();
		TArrayView<FMassRepresentationLODFragment> RepresentationLODList = Context.GetMutableFragmentView<FMassRepresentationLODFragment>();
		TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();

		for (int32 EntityIndex = 0; EntityIndex < RepresentationLODList.Num(); ++EntityIndex)
		{
			FMassRepresentationLODFragment& RepresentationLODFragment = RepresentationLODList[EntityIndex];
			const FTransformFragment& TransformFragment = TransformList[EntityIndex];

			// 死亡的实体，LOD限制至不能重新生成Actor
			EMassRepresentationType PrevRepresentationType = RepresentationParams.LODRepresentation[RepresentationLODFragment.PrevLOD];
			bool bPrevRepresentationTypeWithActor = PrevRepresentationType == EMassRepresentationType::HighResSpawnedActor || PrevRepresentationType == EMassRepresentationType::LowResSpawnedActor;

			EMassRepresentationType NewRepresentationType = RepresentationParams.LODRepresentation[RepresentationLODFragment.LOD];
			bool bNewRepresentationTypeWithActor = NewRepresentationType == EMassRepresentationType::HighResSpawnedActor || NewRepresentationType == EMassRepresentationType::LowResSpawnedActor;

			if (!bPrevRepresentationTypeWithActor && bNewRepresentationTypeWithActor)
			{
				RepresentationLODFragment.LOD = RepresentationLODFragment.PrevLOD;
			}

			// 
			if (!bPrevRepresentationTypeWithActor)
			{
				EntitiesToSignalDeadFinish.Add(Context.GetEntity(EntityIndex));
			}
		}
	});

	if (!EntitiesToSignalDeadFinish.IsEmpty())
	{
		if (UMassSignalSubsystem* SignalSubsystem = Context.GetMutableSubsystem<UMassSignalSubsystem>())
		{
			SignalSubsystem->SignalEntities(UE::NeonMassAI::CharacterDeadFinishSignal, EntitiesToSignalDeadFinish);
		}
	}

#if WITH_MASSGAMEPLAY_DEBUG
	if (UE::NeonMassAI::bDebugServerRepresentationLOD)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("DebugDisplayLOD"))
		DebugEntityQuery.ForEachEntityChunk(Context, [World](FMassExecutionContext& Context)
		{
			FMassDistanceLODSharedFragment& LODSharedFragment = Context.GetMutableSharedFragment<FMassDistanceLODSharedFragment>();
			TConstArrayView<FMassRepresentationLODFragment> RepresentationLODList = Context.GetFragmentView<FMassRepresentationLODFragment>();
			TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();
			LODSharedFragment.LODCalculator.DebugDisplayLOD(Context, RepresentationLODList, TransformList, World);
		});
	}
#endif
}
