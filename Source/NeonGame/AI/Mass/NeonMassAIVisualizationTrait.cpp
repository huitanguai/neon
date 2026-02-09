// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonMassAIVisualizationTrait.h"

#include "MassCommonFragments.h"
#include "MassEntityTemplateRegistry.h"
#include "MassRepresentationSubsystem.h"
#include "MassVisualizationLODProcessor.h"
#include "NeonMassAIClientVisualizationProcessor.h"
#include "NeonMassAICommon.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "MassActorSubsystem.h"
#include "MassDistanceLODProcessor.h"
#include "NeonMassAIRepresentationSubsystem.h"
#include "MassRepresentationFragments.h"
#include "NeonMassAgentComponent.h"
#include "NeonMassAISettings.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Performance/Significance/NeonSignificanceComponent.h"

//----------------------------------------------------------------------//
// UNeonMassAIVisualizationTrait
//----------------------------------------------------------------------//
UNeonMassAIVisualizationTrait::UNeonMassAIVisualizationTrait()
{
	RepresentationSubsystemClass = UNeonMassAIRepresentationSubsystem::StaticClass();

	Params.RepresentationActorManagementClass = UNeonMassAIRepresentationActorManagement::StaticClass();
	Params.LODRepresentation[EMassLOD::High] = EMassRepresentationType::HighResSpawnedActor;
	Params.LODRepresentation[EMassLOD::Medium] = EMassRepresentationType::LowResSpawnedActor;
	Params.LODRepresentation[EMassLOD::Low] = EMassRepresentationType::StaticMeshInstance;
	Params.LODRepresentation[EMassLOD::Off] = EMassRepresentationType::None;

#if WITH_EDITORONLY_DATA
	Params.bCanModifyRepresentationActorManagementClass = false;
#endif

	LODParams.BaseLODDistance[EMassLOD::High] = 0.f;
	LODParams.BaseLODDistance[EMassLOD::Medium] = 1000.f;
	LODParams.BaseLODDistance[EMassLOD::Low] = 2500.f;
	LODParams.BaseLODDistance[EMassLOD::Off] = 10000.f;

	LODParams.VisibleLODDistance[EMassLOD::High] = 0.f;
	LODParams.VisibleLODDistance[EMassLOD::Medium] = 2000.f;
	LODParams.VisibleLODDistance[EMassLOD::Low] = 4000.f;
	LODParams.VisibleLODDistance[EMassLOD::Off] = 10000.f;

	LODParams.LODMaxCount[EMassLOD::High] = 50;
	LODParams.LODMaxCount[EMassLOD::Medium] = 100;
	LODParams.LODMaxCount[EMassLOD::Low] = 500;
	LODParams.LODMaxCount[EMassLOD::Off] = 0;

	LODParams.BufferHysteresisOnDistancePercentage = 10.0f;
	LODParams.DistanceToFrustum = 0.0f;
	LODParams.DistanceToFrustumHysteresis = 0.0f;
	
	LODParams.FilterTag = FNeonAITag::StaticStruct();

	ServerDistanceLODParams.LODDistance[EMassLOD::High] = 0.f;
	ServerDistanceLODParams.LODDistance[EMassLOD::Medium] = 2000.f;
	ServerDistanceLODParams.LODDistance[EMassLOD::Low] = 4000.f;
	ServerDistanceLODParams.LODDistance[EMassLOD::Off] = 10000.f;
	ServerDistanceLODParams.FilterTag = FNeonAITag::StaticStruct();

	ServerDistanceLODMaxCount.LODMaxCount[EMassLOD::High] = 30;
	ServerDistanceLODMaxCount.LODMaxCount[EMassLOD::Medium] = 50;
	ServerDistanceLODMaxCount.LODMaxCount[EMassLOD::Low] = 0;
	ServerDistanceLODMaxCount.LODMaxCount[EMassLOD::Off] = 0;

	ClientLODParams.BaseLODDistance[EMassLOD::High] = 0.f;
	ClientLODParams.BaseLODDistance[EMassLOD::Medium] = 1000.f;
	ClientLODParams.BaseLODDistance[EMassLOD::Low] = 2500.f;
	ClientLODParams.BaseLODDistance[EMassLOD::Off] = 10000.f;

	ClientLODParams.VisibleLODDistance[EMassLOD::High] = 0.f;
	ClientLODParams.VisibleLODDistance[EMassLOD::Medium] = 2000.f;
	ClientLODParams.VisibleLODDistance[EMassLOD::Low] = 4000.f;
	ClientLODParams.VisibleLODDistance[EMassLOD::Off] = 10000.f;
	
	ClientLODParams.LODMaxCount[EMassLOD::High] = 30;
	ClientLODParams.LODMaxCount[EMassLOD::Medium] = 100;
	ClientLODParams.LODMaxCount[EMassLOD::Low] = 500;
	ClientLODParams.LODMaxCount[EMassLOD::Off] = 0;

	ClientLODParams.BufferHysteresisOnDistancePercentage = 10.0f;
	ClientLODParams.DistanceToFrustum = 0.0f;
	ClientLODParams.DistanceToFrustumHysteresis = 0.0f;
	
	ClientLODParams.FilterTag = FNeonAITag::StaticStruct();

	if (const UNeonMassAISettings* NeonMassAISettings = UNeonMassAISettings::Get())
	{
		for (int i = 0; i < EMassLOD::Max; i++)
		{
			ClientLODRepresentation[i] = NeonMassAISettings->ClientLODRepresentation[i];
		}
	}
}

void UNeonMassAIVisualizationTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext,
	const UWorld& World) const
{
	bool bIsClient = World.IsNetMode(NM_Client);
	
	BuildContext.RequireFragment<FMassViewerInfoFragment>();
	BuildContext.RequireFragment<FTransformFragment>();
	BuildContext.RequireFragment<FMassActorFragment>();

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(World);

	UMassRepresentationSubsystem* RepresentationSubsystem = Cast<UMassRepresentationSubsystem>(World.GetSubsystemBase(RepresentationSubsystemClass));
	if (RepresentationSubsystem == nullptr && !BuildContext.IsInspectingData())
	{
		UE_LOG(LogNeonMassAI, Error, TEXT("Expecting a valid class for the representation subsystem"));
		RepresentationSubsystem = UWorld::GetSubsystem<UMassRepresentationSubsystem>(&World);
		check(RepresentationSubsystem);
	}

	FMassRepresentationSubsystemSharedFragment SubsystemSharedFragment;
	SubsystemSharedFragment.RepresentationSubsystem = RepresentationSubsystem;
	FSharedStruct SubsystemFragment = EntityManager.GetOrCreateSharedFragment(SubsystemSharedFragment);
	BuildContext.AddSharedFragment(SubsystemFragment);

	if (!Params.RepresentationActorManagementClass)
	{
		UE_LOG(LogNeonMassAI, Error, TEXT("Expecting a valid class for the representation actor management"));
	}

	FMassRepresentationFragment& RepresentationFragment = BuildContext.AddFragment_GetRef<FMassRepresentationFragment>();
	if (LIKELY(BuildContext.IsInspectingData() == false))
	{
		// 跳过对RepresentationFragment的初始化
	}

	if (!bIsClient)
	{
		FConstSharedStruct ParamsFragment = EntityManager.GetOrCreateConstSharedFragment(Params);
		ParamsFragment.Get<const FMassRepresentationParameters>().ComputeCachedValues();
		BuildContext.AddConstSharedFragment(ParamsFragment);
	}
	else
	{
		// Don't attempt to spawn actors natively on clients. Instead, rely on bForceActorRepresentationForExternalActors to 
		// switch to Actor representation once replicated actors are set explicitly in replicated process 
		// and maintain this until the actor is destroyed by the server, whereupon we'll fall back to StaticMeshInstance
		// again.
		FMassRepresentationParameters ParamsCopy = Params;
		for (int i = 0; i < EMassLOD::Max; i++)
		{
			ParamsCopy.LODRepresentation[i] = ClientLODRepresentation[i];
		}
		ParamsCopy.bForceActorRepresentationForExternalActors = true;
		FConstSharedStruct ParamsFragment = EntityManager.GetOrCreateConstSharedFragment(ParamsCopy);
		ParamsFragment.Get<const FMassRepresentationParameters>().ComputeCachedValues();
		BuildContext.AddConstSharedFragment(ParamsFragment);

		FConstSharedStruct RepresentationExternalActorLimitParams = EntityManager.GetOrCreateConstSharedFragment(ClientExternalActorLimitParams);
		BuildContext.AddConstSharedFragment(RepresentationExternalActorLimitParams);
	}

	if (!bIsClient)
	{

		if (bEnableServerVisualizationLOD)
		{
			FConstSharedStruct LODParamsFragment = EntityManager.GetOrCreateConstSharedFragment(LODParams);
			BuildContext.AddConstSharedFragment(LODParamsFragment);
			
			FSharedStruct LODSharedFragment = EntityManager.GetOrCreateSharedFragment<FMassVisualizationLODSharedFragment>(FConstStructView::Make(LODParams), LODParams);
			BuildContext.AddSharedFragment(LODSharedFragment);

			BuildContext.AddTag<FMassVisualizationLODProcessorTag>();
		}
		else
		{
			FConstSharedStruct LODParamsFragment = EntityManager.GetOrCreateConstSharedFragment(ServerDistanceLODParams);
			BuildContext.AddConstSharedFragment(LODParamsFragment);

			FSharedStruct LODSharedFragment = EntityManager.GetOrCreateSharedFragment<FMassDistanceLODSharedFragment>(FConstStructView::Make(ServerDistanceLODParams), ServerDistanceLODParams);
			BuildContext.AddSharedFragment(LODSharedFragment);

			FConstSharedStruct LODMaxCountFragment = EntityManager.GetOrCreateConstSharedFragment(ServerDistanceLODMaxCount);
			BuildContext.AddConstSharedFragment(LODMaxCountFragment);

			FSharedStruct NeonMassDistanceSharedFragment = EntityManager.GetOrCreateSharedFragment<FNeonMassDistanceLODSharedFragment>();
			BuildContext.AddSharedFragment(NeonMassDistanceSharedFragment);

			BuildContext.AddTag<FNeonMassCollectDistanceLODViewerInfoTag>();
			BuildContext.AddTag<FNeonMassDistanceLODProcessorTag>();
		}
	}
	else
	{
		FSharedStruct LODSharedFragment = EntityManager.GetOrCreateSharedFragment<FMassVisualizationLODSharedFragment>(FConstStructView::Make(ClientLODParams), ClientLODParams);
		BuildContext.AddSharedFragment(LODSharedFragment);
		
		FConstSharedStruct LODParamsFragment = EntityManager.GetOrCreateConstSharedFragment(ClientLODParams);
		BuildContext.AddConstSharedFragment(LODParamsFragment);

		BuildContext.AddTag<FMassVisualizationLODProcessorTag>();
	}

	BuildContext.AddTag<FMassVisualizationProcessorTag>();

	BuildContext.AddFragment<FMassRepresentationLODFragment>();
	BuildContext.AddTag<FMassVisibilityCulledByDistanceTag>();
	BuildContext.AddChunkFragment<FMassVisualizationChunkFragment>();

	// Neon AI Begin
	// FNeonAIVisualizationParameters NeonAIVisualizationParams;
	// NeonAIVisualizationParams.RepresentationActorManagementClass = RepresentationActorManagementClass;
	// NeonAIVisualizationParams.ComputeCachedValues();

	// FConstSharedStruct NeonAIVisualizationParamsFragment = EntityManager.GetOrCreateConstSharedFragment(NeonAIVisualizationParams);
	// BuildContext.AddConstSharedFragment(NeonAIVisualizationParamsFragment);

	if (!World.IsNetMode(NM_DedicatedServer))
	{
		BuildContext.AddTag<FMassIndependentISMRepresentationTag>();
		BuildContext.AddFragment<FNeonMassISMFragment>();
		BuildContext.AddFragment<FNeonMassAnimationFragment>();
	}
	BuildContext.AddTag<FNeonAITag>();
}

bool UNeonMassAIVisualizationTrait::ValidateTemplate(const FMassEntityTemplateBuildContext& BuildContext,
	const UWorld& World, FAdditionalTraitRequirements& OutTraitRequirements) const
{
	Super::ValidateTemplate(BuildContext, World, OutTraitRequirements);
#if WITH_EDITOR
	return ValidateParams();
#else
	return true;
#endif // WITH_EDITOR
}

void UNeonMassAIVisualizationTrait::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

#if WITH_EDITOR
	if (GEditor && (Ar.IsLoading() || Ar.IsSaving()))
	{
		ValidateParams();
	}
#endif
}

#if WITH_EDITOR

void UNeonMassAIVisualizationTrait::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

bool UNeonMassAIVisualizationTrait::ValidateParams() const
{
	return true;
}

#endif

EMassActorSpawnRequestAction UNeonMassAIRepresentationActorManagement::OnPostActorSpawn(
	const FMassActorSpawnRequestHandle& SpawnRequestHandle, FConstStructView SpawnRequest,
	TSharedRef<FMassEntityManager> EntityManager) const
{
	const EMassActorSpawnRequestAction Result = Super::OnPostActorSpawn(SpawnRequestHandle, SpawnRequest, EntityManager);
	
	const FMassActorSpawnRequest& MassActorSpawnRequest = SpawnRequest.Get<const FMassActorSpawnRequest>();

	UE_LOG(LogNeonMassAI, Log, TEXT("OnPostActorSpawn for MassAgentEntityHandle: %s, SpawnedActor: %s"), *MassActorSpawnRequest.MassAgent.DebugGetDescription(), *GetNameSafe(MassActorSpawnRequest.SpawnedActor));

	// 引擎原生Bug Hack Fix
	// 移除实体时，需要清除表示实体的句柄
	if (Result == EMassActorSpawnRequestAction::Remove)
	{
		FMassRepresentationFragment& Representation = EntityManager->GetFragmentDataChecked<FMassRepresentationFragment>(MassActorSpawnRequest.MassAgent);
		Representation.ActorSpawnRequestHandle.Invalidate();
	}
	
	if (MassActorSpawnRequest.SpawnedActor == nullptr)
	{
		return Result;
	}
	
	check(MassActorSpawnRequest.SpawnedActor);

	if (UNeonMassAgentComponent* AgentComponent = MassActorSpawnRequest.SpawnedActor->FindComponentByClass<UNeonMassAgentComponent>())
	{
		AgentComponent->InitializeFromEntityHandle(MassActorSpawnRequest.MassAgent, true);
	}

	if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(MassActorSpawnRequest.SpawnedActor))
	{
		// TODO
	}
	return Result;
}

void UNeonMassAIRepresentationActorManagement::SetActorEnabled(const EMassActorEnabledType EnabledType, AActor& Actor,
	const int32 EntityIdx, FMassCommandBuffer& CommandBuffer) const
{
	bool bEnable = EnabledType != EMassActorEnabledType::Disabled;
	
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(&Actor))
	{
		// 先处理重要度系统组件，不然重要度系统解注册时，还会再尝试修改一次ActorComponent的Tick频率
		if (UNeonSignificanceComponent* SignificanceComponent = AICharacter->GetSignificanceComponent())
		{
			if (bEnable)
			{
				if (SignificanceComponent->IsSignificanceActive())
				{
					SignificanceComponent->ActivateSignificance();
				}
			}
			else
			{
				SignificanceComponent->DeactivateSignificance();
			}
			SignificanceComponent->SetComponentTickEnabled(bEnable);
		}
		
		if (UCharacterMovementComponent* CMC = AICharacter->GetCharacterMovement())
		{
			CMC->SetComponentTickEnabled(bEnable);
			
			if (USkeletalMeshComponent* Mesh = AICharacter->GetMesh())
			{
				Mesh->SetComponentTickEnabled(bEnable);
			}
		}

		if (!bEnable)
		{
			AICharacter->SetHiddenByPriority(ENeonAIVisibilityPriority::Mass);
		}
		else
		{
			AICharacter->ClearHiddenByPriority(ENeonAIVisibilityPriority::Mass);
		}

		AICharacter->OnSetActorEnabledByMass(EnabledType);
	}
	else
	{
		Actor.SetActorHiddenInGame(EnabledType == EMassActorEnabledType::Disabled);
	}

	// ResetMesh
	if (Actor.GetLocalRole() == ROLE_SimulatedProxy)
	{
		CommandBuffer.PushCommand<FMassDeferredSetCommand>([&Actor](FMassEntityManager& _Manager)
		{
			UCharacterMovementComponent* CMC = Actor.FindComponentByClass<UCharacterMovementComponent>();
			USkeletalMeshComponent* Mesh = Actor.FindComponentByClass<USkeletalMeshComponent>();
			if (CMC && Mesh)
			{
				FVector WorldLocation = Mesh->GetComponentLocation();
				FVector RelativeLocation = Mesh->GetRelativeLocation();
				RelativeLocation.X = 0.f, RelativeLocation.Y = 0.f;
				Mesh->SetRelativeLocation(RelativeLocation);
				CMC->ResetPredictionData_Client();
			}
		});
	}

	// 最后调用父类的方法，放置重要度组件等解注册时，重新修改Tick
	Super::SetActorEnabled(EnabledType, Actor, EntityIdx, CommandBuffer);
}

void UNeonMassAIRepresentationActorManagement::TeleportActor(const FTransform& Transform, AActor& Actor,
	FMassCommandBuffer& CommandBuffer) const
{
	Super::TeleportActor(Transform, Actor, CommandBuffer);
}
