
#include "NeonActorSyncToMassProcessor.h"

#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "MassEntityManager.h"
#include "MassCommonTypes.h"
#include "MassExecutionContext.h"
#include "NeonMassAICommon.h"
#include "Character/LyraHealthComponent.h"
//----------------------------------------------------------------------//
// UNeonActorSyncToMassProcessor
//----------------------------------------------------------------------//
UNeonActorSyncToMassProcessor::UNeonActorSyncToMassProcessor()
	: EntityQuery(*this)
{
	bAutoRegisterWithProcessingPhases = true;
	ExecutionFlags = (int32)EProcessorExecutionFlags::AllNetModes;

	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::SyncWorldToMass;
}

void UNeonActorSyncToMassProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Super::ConfigureQueries(EntityManager);

	EntityQuery.AddTagRequirement<FNeonAITag>(EMassFragmentPresence::All);
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FNeonAICharacterFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadOnly);
}

void UNeonActorSyncToMassProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonActorSyncToMass"));

	EntityQuery.ForEachEntityChunk(Context, [](FMassExecutionContext& ExecutionContext)
	{
		TConstArrayView<FMassActorFragment> MassActorFragments = ExecutionContext.GetFragmentView<FMassActorFragment>();
		TArrayView<FTransformFragment> TransformFragments = ExecutionContext.GetMutableFragmentView<FTransformFragment>();
		TArrayView<FNeonAICharacterFragment> NeonAICharacterFragments = ExecutionContext.GetMutableFragmentView<FNeonAICharacterFragment>();
		const int32 EntityNum = ExecutionContext.GetNumEntities();
		for (int32 Index = 0; Index < EntityNum; ++Index)
		{
			const FMassActorFragment& MassActorFragment = MassActorFragments[Index];
			FNeonAICharacterFragment& NeonAICharacterFragment = NeonAICharacterFragments[Index];
			FTransformFragment& TransformFragment = TransformFragments[Index];

			if (MassActorFragment.IsValid())
			{
				if (const APawn* Pawn = Cast<APawn>(MassActorFragment.Get()))
				{
					FTransform& Transform = TransformFragment.GetMutableTransform();
					Transform.SetLocation(Pawn->GetNavAgentLocation());
					Transform.SetRotation(Pawn->GetActorRotation().Quaternion());
				}
				else
				{
					TransformFragment.GetMutableTransform() = MassActorFragment.Get()->GetTransform();
				}

				if (const ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(MassActorFragment.Get()))
				{
					NeonAICharacterFragment.Health = NeonAICharacter->GetHealthComponent()->GetHealth();
					NeonAICharacterFragment.bIsDead = !NeonAICharacter->IsAlive();
					NeonAICharacterFragment.AIHandle = NeonAICharacter->GetAIHandle();
				}
			}
		}
	});
}