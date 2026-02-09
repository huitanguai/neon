#include "NeonMassAIUpdateISMProcessor.h"

#include "MassCommonFragments.h"
#include "MassRepresentationFragments.h"
#include "MassRepresentationTypes.h"
#include "NeonMassAICommon.h"

UNeonMassAIUpdateISMProcessor::UNeonMassAIUpdateISMProcessor()
	: EntityQuery(*this)
{
	ExecutionFlags = (int32)(EProcessorExecutionFlags::Client | EProcessorExecutionFlags::Standalone);

	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::Representation);
	bRequiresGameThreadExecution = true;
}

void UNeonMassAIUpdateISMProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FMassRepresentationFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassRepresentationLODFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddChunkRequirement<FMassVisualizationChunkFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.SetChunkFilter(&FMassVisualizationChunkFragment::AreAnyEntitiesVisibleInChunk);
	EntityQuery.AddSharedRequirement<FMassRepresentationSubsystemSharedFragment>(EMassFragmentAccess::ReadWrite);

	// ignore entities configured to have their representation static (@todo maybe just check if there's not movement fragment?)
	EntityQuery.AddTagRequirement<FMassStaticRepresentationTag>(EMassFragmentPresence::None);
	EntityQuery.AddTagRequirement<FMassIndependentISMRepresentationTag>(EMassFragmentPresence::All);

	// Neon begin
	EntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery.AddRequirement<FNeonMassISMFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FNeonMassAnimationFragment>(EMassFragmentAccess::ReadWrite);
}

void UNeonMassAIUpdateISMProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	EntityQuery.ForEachEntityChunk(Context, [](FMassExecutionContext& ExecutionContext)
	{
		const TConstArrayView<FTransformFragment> TransformList = ExecutionContext.GetFragmentView<FTransformFragment>();
		const TArrayView<FMassRepresentationFragment> RepresentationList = ExecutionContext.GetMutableFragmentView<FMassRepresentationFragment>();
		const TConstArrayView<FMassRepresentationLODFragment> RepresentationLODList = ExecutionContext.GetFragmentView<FMassRepresentationLODFragment>();
		const TArrayView<FNeonMassISMFragment> ISMList = ExecutionContext.GetMutableFragmentView<FNeonMassISMFragment>();
		const TArrayView<FNeonMassAnimationFragment> AnimationList = ExecutionContext.GetMutableFragmentView<FNeonMassAnimationFragment>();

		for (FMassExecutionContext::FEntityIterator EntityIt = ExecutionContext.CreateEntityIterator(); EntityIt; ++EntityIt)
		{
			const FTransformFragment& TransformFragment = TransformList[EntityIt];
			const FMassRepresentationLODFragment& RepresentationLOD = RepresentationLODList[EntityIt];
			FMassRepresentationFragment& Representation = RepresentationList[EntityIt];
			FNeonMassISMFragment& ISMFragment = ISMList[EntityIt];
			FNeonMassAnimationFragment& AnimationFragment = AnimationList[EntityIt];

			if (Representation.CurrentRepresentation == EMassRepresentationType::StaticMeshInstance)
			{
				// TODO
				// UpdateISMTransform
				// UpdateISMVertexAnimation
			}
			Representation.PrevTransform = TransformFragment.GetTransform();
			Representation.PrevLODSignificance = RepresentationLOD.LODSignificance;
		}
	});
}

UNeonMassAIISMRepresentationFragmentDestructor::UNeonMassAIISMRepresentationFragmentDestructor()
	: EntityQuery(*this)
{
	ObservedType = FMassRepresentationFragment::StaticStruct();
	ObservedOperations = EMassObservedOperationFlags::Remove;
	ExecutionFlags = (int32)EProcessorExecutionFlags::AllWorldModes;
	bRequiresGameThreadExecution = true;
}

void UNeonMassAIISMRepresentationFragmentDestructor::ConfigureQueries(
	const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FMassRepresentationFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddConstSharedRequirement<FMassRepresentationParameters>();
	EntityQuery.AddSharedRequirement<FMassRepresentationSubsystemSharedFragment>(EMassFragmentAccess::ReadWrite);

	EntityQuery.AddTagRequirement<FMassIndependentISMRepresentationTag>(EMassFragmentPresence::All);
	EntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery.AddRequirement<FNeonMassISMFragment>(EMassFragmentAccess::ReadWrite);
}

void UNeonMassAIISMRepresentationFragmentDestructor::Execute(FMassEntityManager& EntityManager,
	FMassExecutionContext& Context)
{
	EntityQuery.ForEachEntityChunk(Context, [](FMassExecutionContext& ExecutionContext)
	{
		const TArrayView<FMassRepresentationFragment> RepresentationList = ExecutionContext.GetMutableFragmentView<FMassRepresentationFragment>();
		const TArrayView<FNeonMassISMFragment> ISMList = ExecutionContext.GetMutableFragmentView<FNeonMassISMFragment>();

		for (FMassExecutionContext::FEntityIterator EntityIt = ExecutionContext.CreateEntityIterator(); EntityIt; ++EntityIt)
		{
			FMassRepresentationFragment& Representation = RepresentationList[EntityIt];
			FNeonMassISMFragment& ISMFragment = ISMList[EntityIt];

			if (Representation.CurrentRepresentation == EMassRepresentationType::StaticMeshInstance)
			{
				// TODO 清理ISM表现
			}
		}
	});
}
