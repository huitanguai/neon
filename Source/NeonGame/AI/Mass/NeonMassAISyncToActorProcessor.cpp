
#include "NeonMassAISyncToActorProcessor.h"

#include "MassActorSubsystem.h"
#include "MassEntityManager.h"
#include "MassCommonTypes.h"
#include "MassExecutionContext.h"
#include "MassRepresentationFragments.h"
#include "NeonMassAgentComponent.h"
#include "NeonMassAICommon.h"

//----------------------------------------------------------------------//
// NeonMassAISyncToActorProcessor
//----------------------------------------------------------------------//
UNeonMassAISyncToActorProcessor::UNeonMassAISyncToActorProcessor()
	: EntityQuery(*this)
{
	bAutoRegisterWithProcessingPhases = true;
	ExecutionFlags = (int32)EProcessorExecutionFlags::AllNetModes;

	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::UpdateWorldFromMass;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::Movement);
}

void UNeonMassAISyncToActorProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::ConfigureQueries(EntityManager);

	EntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery.AddRequirement<FNeonMassAgentComponentWrapperFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FNeonAICharacterFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
	EntityQuery.AddRequirement<FMassRepresentationLODFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
}

void UNeonMassAISyncToActorProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	UWorld* World = EntityManager.GetWorld();
	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonMassAISyncToActor"));
	
	EntityQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& ExecutionContext)
	{
		const int EntityNum = ExecutionContext.GetNumEntities();
		TArrayView<FNeonMassAgentComponentWrapperFragment> AgentComponentList = ExecutionContext.GetMutableFragmentView<FNeonMassAgentComponentWrapperFragment>();
		TConstArrayView<FNeonAICharacterFragment> CharacterList = ExecutionContext.GetFragmentView<FNeonAICharacterFragment>();
		TConstArrayView<FMassRepresentationLODFragment> LODList = ExecutionContext.GetFragmentView<FMassRepresentationLODFragment>();
		
		for (int32 Index = 0; Index < EntityNum; Index++)
		{
			FNeonMassAgentComponentWrapperFragment& AgentComponentFragment = AgentComponentList[Index];
			const FNeonAICharacterFragment* CharacterFragment = CharacterList.IsEmpty() ? nullptr : &CharacterList[Index];
			const FMassRepresentationLODFragment* LODFragment = LODList.IsEmpty() ? nullptr : &LODList[Index];

			if (AgentComponentFragment.AgentComponent.IsValid())
			{
				AgentComponentFragment.AgentComponent.Get()->SetMassLOD(LODFragment ? LODFragment->LOD : -1);
			}
		}
	});
	
}