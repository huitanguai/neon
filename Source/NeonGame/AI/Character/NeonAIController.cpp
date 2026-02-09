// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Character/NeonAIController.h"

#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "GameFramework/Pawn.h"

#include "AI/Component/NeonAIHatredComponent.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/PlayerController.h"
#include "Navigation/PathFollowingComponent.h"
#include "AI/Component/NeonAIPathFollowingComponent.h"
#include "HAL/IConsoleManager.h"
#include "NavigationSystem.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"

namespace UE::NeonAI::CVars
{
	bool bForceStopAILogic = false;
	static FAutoConsoleVariableRef CVarForceStopAILogic(
		TEXT("Neon.AI.Behavior.ForceStopAILogic"), bForceStopAILogic,
		TEXT("If true, AI logic will be forcefully stopped.\n")
		TEXT("If false, AI logic will resume."),
		ECVF_Default);
}

ANeonAIController::ANeonAIController(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	AIControllerConfig.SetOwner(*this);
}

void ANeonAIController::BeginPlay()
{
	// 在组件BeginPlay之前调用
	// 应用默认配置
	ProcessAIControllerConfig();
	
	//UE_LOG(LogXChaseAI, Log, TEXT("%hs, DEBUG Enter Name:%s"), __FUNCTION__, *GetName());
	Super::BeginPlay();
}

void ANeonAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	//UE_LOG(LogXChaseAI, Log, TEXT("%hs, DEBUG Enter Name:%s"), __FUNCTION__, *GetName());
	Super::EndPlay(EndPlayReason);
}

void ANeonAIController::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
}

void ANeonAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	TickHandleGM(DeltaTime);
}

void ANeonAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	LocalPawn = InPawn;
	if (auto AICharacter = Cast<ANeonAICharacter>(LocalPawn))
	{
		//AICharacter->OnPlayerDeathDelegate.AddUniqueDynamic(this, &AXChaseAIController::OnCharacterDead);
		//AICharacter->InitXChaseAIData(this);
		if (PerceptionComponent)
		{
			PerceptionComponent->RequestStimuliListenerUpdate();
		}
	}
}

void ANeonAIController::OnUnPossess()
{
	Super::OnUnPossess();
	if (auto AICharacter = Cast<ANeonAICharacter>(LocalPawn))
	{
		//AICharacter->OnPlayerDeathDelegate.RemoveDynamic(this, &AXChaseAIController::OnCharacterDead);
		if (PerceptionComponent)
		{
			PerceptionComponent->RequestStimuliListenerUpdate();
		}
	}
}

void ANeonAIController::UpdateControlRotation(float DeltaTime, bool bUpdatePawn)
{
	if (bEnableControllerRotationUpdate)
	{
		Super::UpdateControlRotation(DeltaTime, bUpdatePawn);
	}
}

FGenericTeamId ANeonAIController::GetGenericTeamId() const
{
	if (auto AICharacter = Cast<ANeonAICharacter>(LocalPawn))
	{
		return AICharacter->GetGenericTeamId();
	}
	return Super::GetGenericTeamId();
}

bool ANeonAIController::CanBePooled_Implementation()
{
	return true;
}

void ANeonAIController::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	check(PoolingRequestType == ENeonPoolingRequestType::Authority);
	SetActorTickEnabled(true);
	auto AllControllerComponents = GetComponents().Array();
	for (UActorComponent* InComp : AllControllerComponents)
	{
		if (!IsValid(InComp))
		{
			continue;
		}

		if (INeonObjectPoolInterface* CastedComp = Cast<INeonObjectPoolInterface>(InComp))
		{
			DO_PREPARE_FOR_GAME(InComp, PoolingRequestType);
		}
		else if (CacheTickableCompList.Contains(InComp))
		{
			InComp->SetComponentTickEnabled(true);
		}
	}
	
	if (auto* Brain = GetBrainComponent())
	{
		// if (UBehaviorTreeComponent* BehaviorTreeComponent = Cast<UBehaviorTreeComponent>(Brain))
		// {
		// 	// if (auto* BehaviorTree = BehaviorTreeComponent->GetRootTree())
		// 	// BehaviorTreeComponent->StartTree(*BehaviorTree);
		// 	BehaviorTreeComponent->RestartTree(EBTRestartMode::CompleteRestart);
		// }
		// else
		{
			NeonPool_ResetTickFromCDO(Brain, false);
			Brain->SetComponentTickEnabled(true);
			ensure(!Brain->IsRunning());
			if (Brain->IsPaused())
			{
				Brain->ResumeLogic(TEXT("PrepareForGame"));
			}
			else
			{
				Brain->RestartLogic();
			}
			// 可能是未激活对应行为
			if (!Brain->IsRunning())
			{
				if (UBehaviorTreeComponent* BehaviorTreeComponent = Cast<UBehaviorTreeComponent>(Brain))
				{
					// 激活默认行为树
					if (UBehaviorTree* DefaultBehaviorTree = UNeonAIBehaviorSettings::Get()->DefaultBehaviorTree.LoadSynchronous())
					{
						RunBehaviorTree(DefaultBehaviorTree);
					}
				}
			}
		}
	}
}

void ANeonAIController::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	check(PoolingRequestType == ENeonPoolingRequestType::Authority);
	
	SetActorTickEnabled(false);
	auto AllControllerComponents = GetComponents().Array();
	for (UActorComponent* InComp : AllControllerComponents)
	{
		if (!IsValid(InComp))
		{
			continue;
		}

		if (INeonObjectPoolInterface* CastedComp = Cast<INeonObjectPoolInterface>(InComp))
		{
			DO_PREPARE_FOR_POOLING(InComp, PoolingRequestType);
		}
		else if (InComp->IsComponentTickEnabled())
		{
			InComp->SetComponentTickEnabled(false);
			CacheTickableCompList.Add(InComp);
		}
	}

	ClearFocus(EAIFocusPriority::Gameplay);
	bEnableControllerRotationUpdate = true;
	bGMForceStopedAILogic = false;

	// CleanupBrainComponent();
	if (auto* Brain = GetBrainComponent())
	{
		// if (UBehaviorTreeComponent* BehaviorTreeComponent = Cast<UBehaviorTreeComponent>(Brain))
		// {
		// 	BehaviorTreeComponent->StopTree(EBTStopMode::Forced);
		// }
		// else
		{
			if (Brain->IsRunning() || Brain->IsPaused())
			{
				Brain->StopLogic(TEXT("Pooling"));
			}
		}
		Brain->SetComponentTickEnabled(false);
	}
	if (UBlackboardComponent* BlackboardComponent = GetBlackboardComponent())
	{
		int32 NumKeys = BlackboardComponent->GetNumKeys();
		for (int32 i = 0; i < NumKeys; i++)
		{
			BlackboardComponent->ClearValue(FBlackboard::FKey(i));
		}
	}
}

void ANeonAIController::SetFocus(AActor* NewFocus, EAIFocusPriority::Type InPriority)
{
	if (InPriority >= EAIFocusPriority::Gameplay)
	{
		if (FocusInformation.Priorities.IsValidIndex(InPriority))
		{
			if (AActor* FocusActor = FocusInformation.Priorities[InPriority].Actor.Get())	
			{
				UnregisterFocusActorDelegates(FocusActor);
			}
		}
	}
	
	Super::SetFocus(NewFocus, InPriority);
	
	if (InPriority >= EAIFocusPriority::Gameplay)
	{
		RegisterFocusActorDelegates(NewFocus);
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetPawn()))
		{
			AICharacter->SetGameplayFocusActor(NewFocus);
		}
	}
}

void ANeonAIController::SetFocalPoint(FVector NewFocus, EAIFocusPriority::Type InPriority)
{
	Super::SetFocalPoint(NewFocus, InPriority);
	if (InPriority >= EAIFocusPriority::Gameplay)
	{
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetPawn()))
		{
			AICharacter->SetGameplayFocalPoint(NewFocus);
		}
	}
}

void ANeonAIController::ClearFocus(EAIFocusPriority::Type InPriority)
{
	if (InPriority >= EAIFocusPriority::Gameplay)
	{
		if (FocusInformation.Priorities.IsValidIndex(InPriority))
		{
			if (AActor* FocusActor = FocusInformation.Priorities[InPriority].Actor.Get())	
			{
				UnregisterFocusActorDelegates(FocusActor);
			}
		}
	}
	
	Super::ClearFocus(InPriority);
	
	if (InPriority >= EAIFocusPriority::Gameplay)
	{
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetPawn()))
		{
			AICharacter->SetGameplayFocusActor(nullptr);
			AICharacter->SetGameplayFocalPoint(FAISystem::InvalidLocation);
		}
	}
}

void ANeonAIController::SetAIHatredComponent(UNeonAIHatredComponent* InAIHatredComponent)
{
	AIHatredComponent = InAIHatredComponent;
}

void ANeonAIController::SetAIStrategyComponent(UNeonAIStrategyComponent& InAIStrategyComponent)
{
	if (AIStrategyComponent == nullptr)
	{
		AIStrategyComponent = &InAIStrategyComponent;
	}
}

void ANeonAIController::SetAISpawnSubsystem(UNeonAISpawnSubsystem* InAISpawnSubsystem)
{
	AISpawnSubsystem = InAISpawnSubsystem;
}

void ANeonAIController::BroadcastPerceptedTarget(AActor* TargetActor, bool SendOrRecv, float DistanceLimit)
{
	if (SendOrRecv)
	{
		if (AISpawnSubsystem)
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
			AISpawnSubsystem->BroadcastPerceptedTarget(this, TargetActor, DistanceLimit);
		PRAGMA_ENABLE_DEPRECATION_WARNINGS
	}
	else
	{
		if (AIHatredComponent)
		{
			AIHatredComponent->AddBroadcastTarget(TargetActor);
		}
	}
}

void ANeonAIController::TryAddClosestPlayerCharacterToHatred(float SearchDistance)
{
	if (AIHatredComponent && GetPawn())
	{
		const FVector MyLocation = GetPawn()->GetActorLocation();
		float ClosestDistance = FLT_MAX;
		ACharacter* ClosestCharacter = nullptr;
		if (SearchDistance < 0.f)
		{
			SearchDistance = FLT_MAX;
		}
		for (auto PlayerIt = GetWorld()->GetPlayerControllerIterator(); PlayerIt; ++PlayerIt)
		{
			if (PlayerIt->IsValid())
			{
				if (ACharacter* PlayerCharacter = Cast<ACharacter>(PlayerIt->Get()->GetCharacter()))
				{
					FVector PlayerLocation = PlayerCharacter->GetActorLocation();
					float ToPlayerDistance = FVector::Dist2D(PlayerLocation, MyLocation);
					if (ToPlayerDistance < SearchDistance && ToPlayerDistance < ClosestDistance)
					{
						ClosestDistance = ToPlayerDistance;
						ClosestCharacter = PlayerCharacter;
					}
				}
			}
		}
		if (ClosestCharacter)
		{
			AIHatredComponent->ForceAddPotentialTarget(ClosestCharacter, false);
		}
	}
}

void ANeonAIController::TryAddPlayerCharacterToHatred(float SearchDistance)
{
	if (AIHatredComponent && GetPawn() && SearchDistance > 0.f)
	{
		const FVector MyLocation = GetPawn()->GetActorLocation();
		for (auto PlayerIt = GetWorld()->GetPlayerControllerIterator(); PlayerIt; ++PlayerIt)
		{
			if (PlayerIt->IsValid())
			{
				if (ACharacter* PlayerCharacter = Cast<ACharacter>(PlayerIt->Get()->GetCharacter()))
				{
					FVector PlayerLocation = PlayerCharacter->GetActorLocation();
					if (FVector::DistSquared(PlayerLocation, MyLocation) < SearchDistance * SearchDistance)
						AIHatredComponent->ForceAddPotentialTarget(PlayerCharacter, false);
				}
			}
		}
	}
}

FVector ANeonAIController::GetPawnLocation() const
{
	APawn* const MyPawn = GetPawn();
	if (MyPawn)
	{
		return MyPawn->GetActorLocation();
	}
	return FVector::ZeroVector;
}

void ANeonAIController::SetAIControllerConfig(const FNeonAIConfig& InConfig, bool bForce)
{
	if (InConfig != AIControllerConfig || bForce)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Display, TEXT("%s, SetAIControllerConfig, new config: %s, bForce: %d"), *GetNameSafe(this), *AIControllerConfig.GetDebugString(), bForce);
		AIControllerConfig = InConfig;

		// 如果已经开始，立即应用配置
		if (HasActorBegunPlay())
		{
			ProcessAIControllerConfig();
		}
	}
}

#pragma region Navigation

bool ANeonAIController::IsMoveBlockDetectionActive() const
{
	if (GetPathFollowingComponent())
	{
		return GetPathFollowingComponent()->IsBlockDetectionActive();
	}
	return false;
}

void ANeonAIController::SetMoveBlockDetectionParams(float DistanceThreshold, float Interval, int32 NumSamples)
{
	if (GetPathFollowingComponent())
	{
		GetPathFollowingComponent()->SetBlockDetection(DistanceThreshold, Interval, NumSamples);
	}
}

void ANeonAIController::FindPathForMoveRequest(const FAIMoveRequest& MoveRequest, FPathFindingQuery& Query, FNavPathSharedPtr& OutPath) const
{
	SCOPE_CYCLE_COUNTER(STAT_AI_Overall);

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys)
	{
		return;
	}

	const ANavigationData* NavData = Query.NavData.Get();
	TSubclassOf<UNavigationQueryFilter> FilterClass = MoveRequest.GetNavigationFilter();
	if (FilterClass == nullptr)
	{
		FilterClass = DefaultNavigationFilterClass;
	}

	UNeonAIPathFollowingComponent* NeonPathComp = Cast<UNeonAIPathFollowingComponent>(GetPathFollowingComponent());
	FPathFindingResult CachedResult;
	if (NeonPathComp && NavData && NeonPathComp->TryGetCachedPathResult(Query.StartLocation, Query.EndLocation, NavData, FilterClass, CachedResult))
	{
		if (CachedResult.Path.IsValid())
		{
			CachedResult.Path->EnableRecalculationOnInvalidation(true);
			OutPath = CachedResult.Path;
		}
		return;
	}

	FPathFindingResult PathResult = NavSys->FindPathSync(Query);
	if (PathResult.Result != ENavigationQueryResult::Error)
	{
		if (PathResult.IsSuccessful() && PathResult.Path.IsValid())
		{
			if (MoveRequest.IsMoveToActorRequest())
			{
				PathResult.Path->SetGoalActorObservation(*MoveRequest.GetGoalActor(), 100.0f);
			}

			PathResult.Path->EnableRecalculationOnInvalidation(true);
			OutPath = PathResult.Path;
		}
	}
	else
	{
		UE_VLOG(this, LogNeonAI, Error, TEXT("Trying to find path to %s resulted in Error")
			, MoveRequest.IsMoveToActorRequest() ? *GetNameSafe(MoveRequest.GetGoalActor()) : *MoveRequest.GetGoalLocation().ToString());
		UE_VLOG_SEGMENT(this, LogNeonAI, Error, GetPawn() ? GetPawn()->GetActorLocation() : FAISystem::InvalidLocation
			, MoveRequest.GetGoalLocation(), FColor::Red, TEXT("Failed move to %s"), *GetNameSafe(MoveRequest.GetGoalActor()));
	}

	if (NeonPathComp && NavData)
	{
		NeonPathComp->StoreCachedPathResult(Query.StartLocation, Query.EndLocation, NavData, FilterClass, PathResult);
	}
}

#pragma endregion

void ANeonAIController::ProcessAIControllerConfig()
{
	NEON_UE_LOG(this, LogNeonAICharacter, Display, TEXT("%s ProcessAIControllerConfig, config: %s"), *GetDebugName(this), *AIControllerConfig.GetDebugString());
	TArray<UNeonAIPrimaryDataAsset*> CombinedDataAssets;
	AIControllerConfig.GetCombinedConfigs(CombinedDataAssets);
	for (auto& DataAsset : CombinedDataAssets)
	{
		DataAsset->ApplyConfig(this);
	}
}

void ANeonAIController::TickHandleGM(float DeltaTime)
{
	if (BrainComponent)
	{
		const bool bBrainRunning = BrainComponent->IsRunning();
		const bool bForceStopLogic = UE::NeonAI::CVars::bForceStopAILogic;
		if (bBrainRunning && bForceStopLogic)
		{
			BrainComponent->StopLogic(TEXT("Command.ForceStopAILogic"));
			bGMForceStopedAILogic = true;
		}
		else if (bGMForceStopedAILogic && !bForceStopLogic && !bBrainRunning)
		{
			// 需要确定使用NeonAIBehaviorTreeComponent，否则未检测Pawn的存活状态
			BrainComponent->StartLogic();
			bGMForceStopedAILogic = false;
		}
	}
}

#pragma region Focus

void ANeonAIController::RegisterFocusActorDelegates(AActor* FocusActor)
{
	if (!FocusActor)
	{
		return;
	}

	FocusActor->OnDestroyed.AddDynamic(this, &ANeonAIController::OnGameplayFocusActorDestroyed);
	if (ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(FocusActor))
	{
		CharacterBase->OnCharacterDeath.AddDynamic(this, &ANeonAIController::OnGameplayFocusCharacterDead);
	}
}

void ANeonAIController::UnregisterFocusActorDelegates(AActor* FocusActor)
{
	if (!FocusActor)
	{
		return;
	}
	FocusActor->OnDestroyed.RemoveDynamic(this, &ANeonAIController::OnGameplayFocusActorDestroyed);
	if (ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(FocusActor))
	{
		CharacterBase->OnCharacterDeath.RemoveDynamic(this, &ANeonAIController::OnGameplayFocusCharacterDead);
	}
}

void ANeonAIController::OnGameplayFocusActorDestroyed(AActor* DestroyedActor)
{
	OnGameplayFocusActorDestroyedOrDead(DestroyedActor);
}

void ANeonAIController::OnGameplayFocusCharacterDead(ACharacter* DeadCharacter)
{
	OnGameplayFocusActorDestroyedOrDead(DeadCharacter);
}

void ANeonAIController::OnGameplayFocusActorDestroyedOrDead(AActor* DestroyedActor)
{
	UnregisterFocusActorDelegates(DestroyedActor);
	
	bool bHasValidGameplayFocusActor = false;
	for (int Priority = EAIFocusPriority::LastFocusPriority; Priority >= EAIFocusPriority::Gameplay; Priority--)
	{
		if (FocusInformation.Priorities.IsValidIndex(Priority))
		{
			if (AActor* FocusActor = FocusInformation.Priorities[Priority].Actor.Get())	
			{
				if (FocusActor == DestroyedActor)
				{
					FocusInformation.Priorities[Priority].Actor.Reset();
				}
				else
				{
					bHasValidGameplayFocusActor = true;
				}
			}
		}
	}
	if (!bHasValidGameplayFocusActor)
	{
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetPawn()))
		{
			AICharacter->SetGameplayFocusActor(nullptr);
		}
	}
}

#pragma endregion 

#pragma region Behavior

void ANeonAIController::SetBehaviorTag(FGameplayTag NewBehaviorTag)
{
	if (NewBehaviorTag.IsValid() && CurrentBehaviorTag != NewBehaviorTag)
	{
		const FGameplayTag LastBehaviorTag = CurrentBehaviorTag;
		CurrentBehaviorTag = NewBehaviorTag;
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("behavior tag changed, last: %s, new: %s"), *LastBehaviorTag.ToString(), *NewBehaviorTag.ToString());
		BehaviorChangeDelegate.Broadcast(this, LastBehaviorTag, CurrentBehaviorTag);
	}
}

#pragma endregion 
