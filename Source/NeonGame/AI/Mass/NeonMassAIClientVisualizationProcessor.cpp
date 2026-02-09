// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonMassAIClientVisualizationProcessor.h"
#include "MassExecutionContext.h"
#include "MassActorSubsystem.h"
#include "MassRepresentationFragments.h"
#include "NeonMassAICommon.h"

namespace UE::NeonMassAI
{
	int32 bDebugClientisualization = 0;
	FAutoConsoleVariableRef CVarDebugClientisualization(TEXT("neon.mass.debug.ClientVisualization"), bDebugClientisualization, TEXT("Debug mass ai client visualization"), ECVF_Cheat);

	FColor ClientVisualizationTypesColors[] =
	{
		FColor::Red,
		FColor::Yellow,
		FColor::Emerald,
		FColor::White,
	};
} // UE::NeonMassAI

//----------------------------------------------------------------------//
// UNeonMassAIClientVisualizationProcessor
//----------------------------------------------------------------------//
UNeonMassAIClientVisualizationProcessor::UNeonMassAIClientVisualizationProcessor()
{
	ExecutionFlags = (int32)EProcessorExecutionFlags::Client;

	bAutoRegisterWithProcessingPhases = true;

	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LOD);

	bRequiresGameThreadExecution = true;
}

void UNeonMassAIClientVisualizationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::ConfigureQueries(EntityManager);

	EntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
}

// TODO: 客户端开启了bForceActorRepresentationForExternalActors，但是在较远的距离上仍应使用StaticMesh表示，以优化性能？
void UNeonMassAIClientVisualizationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();

	TRACE_CPUPROFILER_EVENT_SCOPE(NeonMassAIClientVisualization)

	Super::Execute(EntityManager, Context);

#if WITH_MASSGAMEPLAY_DEBUG
	if (UE::NeonMassAI::bDebugClientisualization && World)
	{
		EntityQuery.ForEachEntityChunk(Context, [World](const FMassExecutionContext& Context)
		{
			const TConstArrayView<FMassRepresentationFragment> VisualizationList = Context.GetFragmentView<FMassRepresentationFragment>();
			const TConstArrayView<FMassActorFragment> ActorList = Context.GetFragmentView<FMassActorFragment>();
			const TConstArrayView<FTransformFragment> EntityLocationList = Context.GetFragmentView<FTransformFragment>();

			const int32 NumEntities = Context.GetNumEntities();
			for (int EntityIdx = 0; EntityIdx < NumEntities; EntityIdx++)
			{
				const FTransformFragment& EntityLocation = EntityLocationList[EntityIdx];
				const FMassRepresentationFragment& Visualization = VisualizationList[EntityIdx];
				const FMassActorFragment& ActorInfo = ActorList[EntityIdx];
				const int32 RepresentationTypeIdx = (int32)Visualization.CurrentRepresentation;
				// Show replicated actors
				if (ActorInfo.IsValid() && !ActorInfo.IsOwnedByMass())
				{
					DrawDebugBox(World, EntityLocation.GetTransform().GetLocation() + FVector(0.0f, 0.0f, 120.0f), FVector(25.0f), UE::NeonMassAI::ClientVisualizationTypesColors[RepresentationTypeIdx]);
				}
				else
				{
					DrawDebugSolidBox(World, EntityLocation.GetTransform().GetLocation() + FVector(0.0f, 0.0f, 120.0f), FVector(25.0f), UE::NeonMassAI::ClientVisualizationTypesColors[RepresentationTypeIdx]);
				}
			}
		});
	}
#endif // WITH_MASSGAMEPLAY_DEBUG
}