	#include "NeonMassAIEntitySpawnInitializer.h"

#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassRepresentationFragments.h"
#include "NeonMassAICommon.h"
#include "NeonMassAIRepresentationSubsystem.h"
#include "VisualLogger/VisualLogger.h"

UNeonMassAIEntitySpawnInitializer::UNeonMassAIEntitySpawnInitializer()
	: EntityQuery(*this)
{
	bAutoRegisterWithProcessingPhases = false;
}

void UNeonMassAIEntitySpawnInitializer::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassRepresentationFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FNeonAISpawnFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddSharedRequirement<FMassRepresentationSubsystemSharedFragment>(EMassFragmentAccess::ReadWrite);
}

void UNeonMassAIEntitySpawnInitializer::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	if (!ensure(Context.ValidateAuxDataType<FNeonAISpawnParametersArray>()))
	{
		UE_VLOG_UELOG(this, LogNeonMassAI, Log, TEXT("Execution context has invalid AuxData or it's not FMassSpawnAuxData. Entity transforms won't be initialized."));
		return;
	}

	const UWorld* World = EntityManager.GetWorld(); 
	check(World);

	const ENetMode NetMode = World->GetNetMode();

	FNeonAISpawnParametersArray& AuxData = Context.GetMutableAuxData().GetMutable<FNeonAISpawnParametersArray>();

	TArray<FNeonAISpawnParameters>& SpawnParams = AuxData.ParamArray;
	const int32 NumSpawnParams = SpawnParams.Num();

	if (NumSpawnParams == 0)
	{
		UE_VLOG_UELOG(this, LogNeonMassAI, Error, TEXT("No spawn parameters found in AuxData. Entity transforms won't be initialized."));
	}

	int32 NumRequiredSpawnParams = 0;
	EntityQuery.ForEachEntityChunk(Context, [&NumRequiredSpawnParams](const FMassExecutionContext& ExecutionContext)
	{
		NumRequiredSpawnParams += ExecutionContext.GetNumEntities();
	});

	const int32 NumToAdd = NumRequiredSpawnParams - NumSpawnParams;
	if (NumToAdd > 0)
	{
		UE_VLOG_UELOG(this, LogNeonMassAI, Warning,
			TEXT("Not enough spawn locations provided (%d) for all entities (%d). Existing locations will be reused randomly to fill the %d missing positions."),
			NumSpawnParams, NumRequiredSpawnParams, NumToAdd);

		SpawnParams.AddUninitialized(NumToAdd);
		for (int EntityIndex = 0; EntityIndex < NumToAdd; ++EntityIndex)
		{
			SpawnParams[NumSpawnParams + EntityIndex] = SpawnParams[FMath::RandRange(0, NumSpawnParams - 1)];
		}
	}

	int32 NextParamsIndex = 0;
	EntityQuery.ForEachEntityChunk(Context, [&SpawnParams, &NextParamsIndex](FMassExecutionContext& ExecutionContext)
	{
		UMassRepresentationSubsystem* RepresentationSubsystem = ExecutionContext.GetMutableSharedFragment<FMassRepresentationSubsystemSharedFragment>().RepresentationSubsystem;
		check(RepresentationSubsystem);
		const int32 NumEntities = ExecutionContext.GetNumEntities();
		TArrayView<FTransformFragment> LocationList = ExecutionContext.GetMutableFragmentView<FTransformFragment>();
		TArrayView<FNeonAISpawnFragment> SpawnParamList = ExecutionContext.GetMutableFragmentView<FNeonAISpawnFragment>();
		TArrayView<FMassRepresentationFragment> RepresentationList = ExecutionContext.GetMutableFragmentView<FMassRepresentationFragment>();

		check(NextParamsIndex + NumEntities <= SpawnParams.Num());
		for (int EntityIndex = 0; EntityIndex < NumEntities; ++EntityIndex)
		{
			const FNeonAISpawnParameters& SpawnParam = SpawnParams[NextParamsIndex];
			LocationList[EntityIndex].GetMutableTransform() = SpawnParam.RuntimeParameters.SpawnTransform;
			SpawnParamList[EntityIndex].Type = SpawnParam.AIType;
			SpawnParamList[EntityIndex].BehaviorTag = SpawnParam.RuntimeParameters.OverrideBehavior;
			SpawnParamList[EntityIndex].SpawnType = SpawnParam.RuntimeParameters.SpawnType;
			SpawnParamList[EntityIndex].OverrideConfigAssets = SpawnParam.RuntimeParameters.OverrideConfigAssets;
			SpawnParamList[EntityIndex].Level = SpawnParam.RuntimeParameters.Level;
			SpawnParamList[EntityIndex].TerritoryID = SpawnParam.RuntimeParameters.TerritoryID;
			SpawnParamList[EntityIndex].AffiliationTags = SpawnParam.RuntimeParameters.AffiliationTags;

			if (ensure(SpawnParam.PawnClass.Get()))
			{
				RepresentationList[EntityIndex].HighResTemplateActorIndex = RepresentationSubsystem->FindOrAddTemplateActor(SpawnParam.PawnClass);
				RepresentationList[EntityIndex].LowResTemplateActorIndex = RepresentationSubsystem->FindOrAddTemplateActor(SpawnParam.PawnClass);
			}
			else
			{
				UE_VLOG_UELOG(RepresentationSubsystem, LogNeonMassAI, Error, TEXT("Spawn parameter %s has invalid PawnClass. Entity representation won't be initialized."), *SpawnParam.AIType.ToString());
			}
	
			NextParamsIndex++;
			UE_LOG(LogNeonMassAI, Log, TEXT("UNeonMassAIEntitySpawnInitializer::Execute for EntityIndex: %d, SpawnParam: %s"), EntityIndex, *SpawnParam.ToString());
		}
	});
}

UNeonMassAIEntitySpawnClientInitializer::UNeonMassAIEntitySpawnClientInitializer()
	: EntityQuery(*this)
{
	bAutoRegisterWithProcessingPhases = false;
}

void UNeonMassAIEntitySpawnClientInitializer::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassRepresentationFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddSharedRequirement<FMassRepresentationSubsystemSharedFragment>(EMassFragmentAccess::ReadWrite);
}

void UNeonMassAIEntitySpawnClientInitializer::Execute(FMassEntityManager& EntityManager,
	FMassExecutionContext& Context)
{
	EntityQuery.ForEachEntityChunk(Context, [&EntityManager, &Context](FMassExecutionContext& ExecutionContext)
	{
		const int32 NumEntities = ExecutionContext.GetNumEntities();
		TArrayView<FTransformFragment> LocationList = ExecutionContext.GetMutableFragmentView<FTransformFragment>();
		TArrayView<FMassRepresentationFragment> RepresentationList = ExecutionContext.GetMutableFragmentView<FMassRepresentationFragment>();

		for (int EntityIndex = 0; EntityIndex < NumEntities; ++EntityIndex)
		{
			// 客户端生成的Entity从Actor派生而来，初始应该是有效Representation，后续LOD切换逻辑才能正常执行
			RepresentationList[EntityIndex].CurrentRepresentation = EMassRepresentationType::HighResSpawnedActor;
		}
	});
}
