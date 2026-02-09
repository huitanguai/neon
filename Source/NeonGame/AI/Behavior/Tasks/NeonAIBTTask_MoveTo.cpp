#include "NeonAIBTTask_MoveTo.h"

#include "AIController.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIPathFollowingComponent.h"
#include "AI/Navigation/NeonNavigationBlueprintLibrary.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Stats/Stats.h"
#include "Tasks/AITask_MoveTo.h"
#include "Tools/NeonLogSetting.h"
#include "VisualLogger/VisualLogger.h"

namespace
{
	struct FNeonOffNavGoalFailureRecord
	{
		int32 FailureCount = 0;
		double CooldownEndTime = 0.0;
		double LastTouchTime = 0.0;
	};

	static TMap<uint64, FNeonOffNavGoalFailureRecord> GNeonOffNavGoalFailureMap;

	static uint64 MakeOffNavGoalKey(const AAIController* Controller, const FVector& GoalLocation)
	{
		const int32 QuantizedX = FMath::RoundToInt(GoalLocation.X / 100.0f);
		const int32 QuantizedY = FMath::RoundToInt(GoalLocation.Y / 100.0f);
		const int32 QuantizedZ = FMath::RoundToInt(GoalLocation.Z / 100.0f);
		const uint32 ControllerHash = GetTypeHash(reinterpret_cast<UPTRINT>(Controller));
		const uint32 LocationHash = HashCombine(HashCombine(GetTypeHash(QuantizedX), GetTypeHash(QuantizedY)), GetTypeHash(QuantizedZ));
		return (static_cast<uint64>(ControllerHash) << 32) | static_cast<uint64>(LocationHash);
	}

	static void PruneOffNavFailureMap(const double CurrentTime, const double InactiveRetentionSeconds)
	{
		for (auto It = GNeonOffNavGoalFailureMap.CreateIterator(); It; ++It)
		{
			if (It.Value().CooldownEndTime > 0.0 && It.Value().CooldownEndTime < CurrentTime)
			{
				It.RemoveCurrent();
				continue;
			}

			const bool bNoCooldown = It.Value().CooldownEndTime <= 0.0;
			const bool bNeverTouched = It.Value().LastTouchTime <= 0.0;
			const bool bInactiveTimeout = !bNeverTouched && InactiveRetentionSeconds > 0.0
				&& (CurrentTime - It.Value().LastTouchTime) > InactiveRetentionSeconds;
			if (bNoCooldown && (bNeverTouched || bInactiveTimeout))
			{
				It.RemoveCurrent();
			}
		}
	}

	struct FNeonComplexNavPerfStats
	{
		uint64 PerformMoveCalls = 0;
		uint64 ProjectionAttempts = 0;
		uint64 ProjectionSuccess = 0;
		uint64 NearbySearchAttempts = 0;
		uint64 NearbySearchSamples = 0;
		uint64 NearbySearchSuccess = 0;
		uint64 OffNavMoveRequests = 0;
		uint64 NavBlockedDirectFails = 0;
		uint64 NavFailOffNavRetryAttempts = 0;
		uint64 NavFailOffNavRetryStarts = 0;
		uint64 OffNavBlockedSlideAttempts = 0;
		uint64 OffNavBlockedSlideRetryStarts = 0;
		uint64 OffNavBlockedSlideBuildFailed = 0;
		uint64 OffNavBlockedSlideRetrySuccess = 0;
		uint64 OffNavBlockedHardFails = 0;
		uint64 GoalCooldownRejects = 0;
		uint64 DefaultBlockProfileApplyCalls = 0;
		uint64 OffNavBlockProfileApplyCalls = 0;
		double NextFlushTime = 0.0;

		void ResetCounters()
		{
			PerformMoveCalls = 0;
			ProjectionAttempts = 0;
			ProjectionSuccess = 0;
			NearbySearchAttempts = 0;
			NearbySearchSamples = 0;
			NearbySearchSuccess = 0;
			OffNavMoveRequests = 0;
			NavBlockedDirectFails = 0;
			NavFailOffNavRetryAttempts = 0;
			NavFailOffNavRetryStarts = 0;
			OffNavBlockedSlideAttempts = 0;
			OffNavBlockedSlideRetryStarts = 0;
			OffNavBlockedSlideBuildFailed = 0;
			OffNavBlockedSlideRetrySuccess = 0;
			OffNavBlockedHardFails = 0;
			GoalCooldownRejects = 0;
			DefaultBlockProfileApplyCalls = 0;
			OffNavBlockProfileApplyCalls = 0;
		}
	};

	static FNeonComplexNavPerfStats GNeonComplexNavPerfStats;

	static bool IsComplexNavPerfInstrumentationEnabled(const UNeonAIBehaviorSettings* Settings)
	{
		return Settings && Settings->bEnableComplexNavPerfInstrumentation;
	}

	static void FlushComplexNavPerfStatsIfNeeded(const UNeonAIBehaviorSettings* Settings, UWorld* World)
	{
		if (!IsComplexNavPerfInstrumentationEnabled(Settings))
		{
			return;
		}

		const double CurrentTime = World ? World->GetTimeSeconds() : FPlatformTime::Seconds();
		const double FlushInterval = FMath::Max(1.0, static_cast<double>(Settings->ComplexNavPerfInstrumentationLogIntervalSeconds));
		if (GNeonComplexNavPerfStats.NextFlushTime <= 0.0)
		{
			GNeonComplexNavPerfStats.NextFlushTime = CurrentTime + FlushInterval;
			return;
		}

		if (CurrentTime < GNeonComplexNavPerfStats.NextFlushTime)
		{
			return;
		}

		NEON_UE_LOG(nullptr, LogNeonAIBehavior, Log,
			TEXT("MoveToPerf: Calls=%llu, Project=%llu/%llu, NearbyProject=%llu/%llu ScaleTry=%llu, OffNavReq=%llu, NavBlockedFail=%llu, NavFailOffNavRetry(Attempt/Start)=%llu/%llu, OffNavSlide(Attempt/Retry/BuildFail/RetrySuccess)=%llu/%llu/%llu/%llu, OffNavHardFail=%llu, CooldownReject=%llu, BlockProfile(Default/OffNav)=%llu/%llu"),
			GNeonComplexNavPerfStats.PerformMoveCalls,
			GNeonComplexNavPerfStats.ProjectionSuccess,
			GNeonComplexNavPerfStats.ProjectionAttempts,
			GNeonComplexNavPerfStats.NearbySearchSuccess,
			GNeonComplexNavPerfStats.NearbySearchAttempts,
			GNeonComplexNavPerfStats.NearbySearchSamples,
			GNeonComplexNavPerfStats.OffNavMoveRequests,
			GNeonComplexNavPerfStats.NavBlockedDirectFails,
			GNeonComplexNavPerfStats.NavFailOffNavRetryAttempts,
			GNeonComplexNavPerfStats.NavFailOffNavRetryStarts,
			GNeonComplexNavPerfStats.OffNavBlockedSlideAttempts,
			GNeonComplexNavPerfStats.OffNavBlockedSlideRetryStarts,
			GNeonComplexNavPerfStats.OffNavBlockedSlideBuildFailed,
			GNeonComplexNavPerfStats.OffNavBlockedSlideRetrySuccess,
			GNeonComplexNavPerfStats.OffNavBlockedHardFails,
			GNeonComplexNavPerfStats.GoalCooldownRejects,
			GNeonComplexNavPerfStats.DefaultBlockProfileApplyCalls,
			GNeonComplexNavPerfStats.OffNavBlockProfileApplyCalls);

		GNeonComplexNavPerfStats.ResetCounters();
		GNeonComplexNavPerfStats.NextFlushTime = CurrentTime + FlushInterval;
	}

	static bool IsInvalidNavExtent(const FVector& Extent)
	{
		return Extent.Equals(INVALID_NAVEXTENT, KINDA_SMALL_NUMBER);
	}

	static ANavigationData* ResolveProjectionNavData(const AAIController* Controller)
	{
		if (!Controller)
		{
			return nullptr;
		}

		UWorld* World = Controller->GetWorld();
		UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		if (!NavSys)
		{
			return nullptr;
		}
		
		if (ANavigationData* AgentNavData = NavSys->GetNavDataForProps(Controller->GetNavAgentPropertiesRef()))
		{
			return AgentNavData;
		}

		return NavSys->GetDefaultNavDataInstance();
	}
}

UNeonAIBTTask_MoveTo::UNeonAIBTTask_MoveTo()
{
	NodeName = "Neon Move To";
}

uint16 UNeonAIBTTask_MoveTo::GetInstanceMemorySize() const
{
	return sizeof(FNeonBTMoveToTaskMemory);
}

void UNeonAIBTTask_MoveTo::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonBTMoveToTaskMemory>(NodeMemory, InitType);
}

void UNeonAIBTTask_MoveTo::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonBTMoveToTaskMemory>(NodeMemory, CleanupType);
}

const UNeonAIBehaviorSettings* UNeonAIBTTask_MoveTo::GetBehaviorSettings() const
{
	return UNeonAIBehaviorSettings::Get();
}

bool UNeonAIBTTask_MoveTo::TryProjectMoveGoal(AAIController* Controller, const FVector& GoalLocation,
	TSubclassOf<UNavigationQueryFilter> InFilterClass, FVector& OutProjectedLocation) const
{
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIMoveTo_TryProjectMoveGoal);
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonAIBTTask_MoveTo::TryProjectMoveGoal);

	const UNeonAIBehaviorSettings* Settings = GetBehaviorSettings();
	if (!Settings || !Settings->bUseNeonProjectPointToNavigation || !Controller)
	{
		return false;
	}

	const bool bPerfInstrumentationEnabled = IsComplexNavPerfInstrumentationEnabled(Settings);
	ANavigationData* ProjectionNavData = ResolveProjectionNavData(Controller);
	if (bPerfInstrumentationEnabled)
	{
		++GNeonComplexNavPerfStats.ProjectionAttempts;
	}

	const bool bProjectSuccess = UNeonNavigationBlueprintLibrary::K2_ProjectPointToNavigationWithRegionFilter(
		Controller,
		GoalLocation,
		OutProjectedLocation,
		ProjectionNavData,
		InFilterClass,
		INVALID_NAVEXTENT,
		Settings->bProjectPointFilterByMainRegion,
		Settings->bProjectPointAllowTempRegion);

	if (bProjectSuccess && bPerfInstrumentationEnabled)
	{
		++GNeonComplexNavPerfStats.ProjectionSuccess;
	}

	return bProjectSuccess;
}

bool UNeonAIBTTask_MoveTo::TryFindNearbyNavigableGoal(AAIController* Controller, const FVector& GoalLocation,
	TSubclassOf<UNavigationQueryFilter> InFilterClass, FVector& OutGoalLocation) const
{
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIMoveTo_TryFindNearbyNavigableGoal);
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonAIBTTask_MoveTo::TryFindNearbyNavigableGoal);

	const UNeonAIBehaviorSettings* Settings = GetBehaviorSettings();
	if (!Settings || !Controller)
	{
		return false;
	}

	const bool bPerfInstrumentationEnabled = IsComplexNavPerfInstrumentationEnabled(Settings);
	if (bPerfInstrumentationEnabled)
	{
		++GNeonComplexNavPerfStats.NearbySearchAttempts;
	}

	ANavigationData* ProjectionNavData = ResolveProjectionNavData(Controller);
	const FVector BaseExtent = ProjectionNavData ? ProjectionNavData->GetDefaultQueryExtent() : INVALID_NAVEXTENT;
	if (IsInvalidNavExtent(BaseExtent))
	{
		return false;
	}

	for (const float Scale : Settings->ProjectPointQueryExtentScales)
	{
		// TryProjectMoveGoal 已经做过默认 extent 检测，附近点搜索只尝试扩大范围。
		if (Scale <= 1.0f)
		{
			continue;
		}

		if (bPerfInstrumentationEnabled)
		{
			++GNeonComplexNavPerfStats.NearbySearchSamples;
		}

		const FVector ScaledExtent = BaseExtent * Scale;
		FVector ProjectedLocation = FVector::ZeroVector;
		const bool bProjectSuccess = UNeonNavigationBlueprintLibrary::K2_ProjectPointToNavigationWithRegionFilter(
			Controller,
			GoalLocation,
			ProjectedLocation,
			ProjectionNavData,
			InFilterClass,
			ScaledExtent,
			Settings->bProjectPointFilterByMainRegion,
			Settings->bProjectPointAllowTempRegion);
		if (!bProjectSuccess)
		{
			continue;
		}

		OutGoalLocation = ProjectedLocation;
		if (bPerfInstrumentationEnabled)
		{
			++GNeonComplexNavPerfStats.NearbySearchSuccess;
		}
		return true;
	}

	return false;
}

bool UNeonAIBTTask_MoveTo::TryBuildOffNavSlideGoal(AAIController* Controller, const FVector& CurrentGoalLocation,
	TSubclassOf<UNavigationQueryFilter> InFilterClass, const UNeonAIBehaviorSettings* Settings, FVector& OutSlideGoalLocation) const
{
	if (!Controller || !Settings || Settings->OffNavBlockedSlideDistance <= 0.0f)
	{
		return false;
	}

	const APawn* ControlledPawn = Controller->GetPawn();
	if (!ControlledPawn)
	{
		return false;
	}

	const FVector PawnLocation = ControlledPawn->GetActorLocation();
	FVector GoalDirection2D = (CurrentGoalLocation - PawnLocation).GetSafeNormal2D();
	if (GoalDirection2D.IsNearlyZero())
	{
		GoalDirection2D = ControlledPawn->GetActorForwardVector().GetSafeNormal2D();
	}
	if (GoalDirection2D.IsNearlyZero())
	{
		return false;
	}

	const bool bTryLeft = FMath::RandBool();
	const FVector SlideDirection2D = bTryLeft
		? FVector(-GoalDirection2D.Y, GoalDirection2D.X, 0.0f)
		: FVector(GoalDirection2D.Y, -GoalDirection2D.X, 0.0f);
	const FVector SlideCandidate = PawnLocation + SlideDirection2D * Settings->OffNavBlockedSlideDistance;

	FVector ProjectedSlideGoal = FVector::ZeroVector;
	if (!TryProjectMoveGoal(Controller, SlideCandidate, InFilterClass, ProjectedSlideGoal)
		&& !TryFindNearbyNavigableGoal(Controller, SlideCandidate, InFilterClass, ProjectedSlideGoal))
	{
		return false;
	}

	OutSlideGoalLocation = ProjectedSlideGoal;
	return true;
}

void UNeonAIBTTask_MoveTo::ApplyBlockDetectionProfile(AAIController* Controller, bool bUseOffNavProfile) const
{
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIMoveTo_ApplyBlockDetectionProfile);
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonAIBTTask_MoveTo::ApplyBlockDetectionProfile);

	if (!Controller)
	{
		return;
	}

	const UNeonAIBehaviorSettings* Settings = GetBehaviorSettings();
	if (!Settings)
	{
		return;
	}

	if (IsComplexNavPerfInstrumentationEnabled(Settings))
	{
		if (bUseOffNavProfile)
		{
			++GNeonComplexNavPerfStats.OffNavBlockProfileApplyCalls;
		}
		else
		{
			++GNeonComplexNavPerfStats.DefaultBlockProfileApplyCalls;
		}
	}

	const FNeonAIBlockDetectionProfile& Profile = bUseOffNavProfile ? Settings->OffNavBlockDetectionProfile : Settings->DefaultBlockDetectionProfile;

	if (ANeonAIController* NeonAIController = Cast<ANeonAIController>(Controller))
	{
		NeonAIController->SetMoveBlockDetectionParams(Profile.DistanceThreshold, Profile.Interval, Profile.NumSamples);
		return;
	}

	if (UPathFollowingComponent* PathFollowingComponent = Controller->GetPathFollowingComponent())
	{
		PathFollowingComponent->SetBlockDetection(Profile.DistanceThreshold, Profile.Interval, Profile.NumSamples);
	}
}

EBTNodeResult::Type UNeonAIBTTask_MoveTo::PerformMoveTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIMoveTo_PerformMoveTask);
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonAIBTTask_MoveTo::PerformMoveTask);

	const UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent();
	FNeonBTMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FNeonBTMoveToTaskMemory>(NodeMemory);
	AAIController* MyController = OwnerComp.GetAIOwner();
	const UNeonAIBehaviorSettings* BehaviorSettings = GetBehaviorSettings();
	const bool bPerfInstrumentationEnabled = IsComplexNavPerfInstrumentationEnabled(BehaviorSettings);
	if (bPerfInstrumentationEnabled)
	{
		++GNeonComplexNavPerfStats.PerformMoveCalls;
	}

	FlushComplexNavPerfStatsIfNeeded(BehaviorSettings, MyController ? MyController->GetWorld() : OwnerComp.GetWorld());

	EBTNodeResult::Type NodeResult = EBTNodeResult::Failed;
	if (!MyController || !MyBlackboard || !MyMemory)
	{
		return NodeResult;
	}

	TSubclassOf<UNavigationQueryFilter> OverrideFilter = FilterClass.GetValue(*MyBlackboard);
	FAIMoveRequest MoveReq;
	MoveReq.SetNavigationFilter(*OverrideFilter ? OverrideFilter : MyController->GetDefaultNavigationFilterClass());
	MoveReq.SetAllowPartialPath(bAllowPartialPath.GetValue(*MyBlackboard));
	MoveReq.SetAcceptanceRadius(AcceptableRadius.GetValue(*MyBlackboard));
	MoveReq.SetCanStrafe(bAllowStrafe.GetValue(*MyBlackboard));
	MoveReq.SetReachTestIncludesAgentRadius(bReachTestIncludesAgentRadius.GetValue(*MyBlackboard));
	MoveReq.SetReachTestIncludesGoalRadius(bReachTestIncludesGoalRadius.GetValue(*MyBlackboard));
	MoveReq.SetRequireNavigableEndLocation(bRequireNavigableEndLocation.GetValue(*MyBlackboard));
	MoveReq.SetProjectGoalLocation(bProjectGoalLocation.GetValue(*MyBlackboard));
	MoveReq.SetUsePathfinding(bUsePathfinding);
	MoveReq.SetStartFromPreviousPath(bStartFromPreviousPath.GetValue(*MyBlackboard));

	AActor* TargetActor = nullptr;
	FVector GoalLocation = FVector::ZeroVector;
	FVector OriginalGoalLocation = FVector::ZeroVector;
	bool bHasGoalLocation = false;
	bool bUseOffNavMove = MyMemory->bUseOffNavMove;
	bool bCurrentMoveFromOffNavSlide = MyMemory->bCurrentMoveFromOffNavSlide;

	if (BlackboardKey.SelectedKeyType == UBlackboardKeyType_Object::StaticClass())
	{
		UObject* KeyValue = MyBlackboard->GetValue<UBlackboardKeyType_Object>(BlackboardKey.GetSelectedKeyID());
		TargetActor = Cast<AActor>(KeyValue);
		if (TargetActor)
		{
			GoalLocation = TargetActor->GetActorLocation();
			OriginalGoalLocation = GoalLocation;
			bHasGoalLocation = true;
		}
	}
	else if (BlackboardKey.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
	{
		GoalLocation = MyBlackboard->GetValue<UBlackboardKeyType_Vector>(BlackboardKey.GetSelectedKeyID());
		OriginalGoalLocation = GoalLocation;
		bHasGoalLocation = true;
		MyMemory->BaseMemory.PreviousGoalLocation = GoalLocation;
	}

	if (MyController)
	{
		const TCHAR* GoalType = TargetActor ? TEXT("Actor") : (bHasGoalLocation ? TEXT("Vector") : TEXT("None"));
		UE_VLOG_UELOG(MyController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: GoalType=%s Goal=%s OffNav=%s Slide=%s"),
			GoalType,
			bHasGoalLocation ? *GoalLocation.ToString() : TEXT("Invalid"),
			bUseOffNavMove ? TEXT("true") : TEXT("false"),
			bCurrentMoveFromOffNavSlide ? TEXT("true") : TEXT("false"));
	}

	if (bHasGoalLocation)
	{
		MyMemory->GoalFailureKey = MakeOffNavGoalKey(MyController, OriginalGoalLocation);
	}
	else
	{
		MyMemory->GoalFailureKey = 0;
	}

	if (!bUseOffNavMove)
	{
		bCurrentMoveFromOffNavSlide = false;
		MyMemory->bHasOffNavGoalOverride = false;
	}
	else if (MyMemory->bHasOffNavGoalOverride)
	{
		GoalLocation = MyMemory->OffNavGoalOverride;
		bHasGoalLocation = true;
		UE_VLOG_UELOG(MyController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: Apply OffNav goal override -> %s"), *GoalLocation.ToString());
		UE_VLOG_LOCATION(MyController, LogNeonAIBehavior, VeryVerbose, GoalLocation, 16.f, FColor::Cyan, TEXT("MoveTo OffNavSlideGoal"));
	}

	const bool bEnableComplexFallback = BehaviorSettings && BehaviorSettings->bEnableComplexNavFallback;
	bool bHasCachedTargetProjection = false;
	bool bCachedTargetProjectionSuccess = false;
	FVector CachedTargetProjection = FVector::ZeroVector;

	// AI 站在导航面外、目标在导航面内时，先将 AI 拉回最近可达的 Nav 点，避免 MoveTo 卡住。
	if (!bUseOffNavMove && bEnableComplexFallback && bHasGoalLocation)
	{
		const APawn* ControlledPawn = MyController->GetPawn();
		if (!ControlledPawn)
		{
			UE_VLOG_UELOG(MyController, LogNeonAIBehavior, Verbose, TEXT("NeonMoveTo: Missing ControlledPawn, fail move task"));
			return EBTNodeResult::Failed;
		}
		const FVector SelfLocation = ControlledPawn ? ControlledPawn->GetActorLocation() : FVector::ZeroVector;
		FVector SelfProjected = FVector::ZeroVector;
		const bool bSelfOnNav = TryProjectMoveGoal(MyController, SelfLocation, MoveReq.GetNavigationFilter(), SelfProjected);
		if (!bSelfOnNav)
		{
			bHasCachedTargetProjection = true;
			bCachedTargetProjectionSuccess = TryProjectMoveGoal(MyController, GoalLocation, MoveReq.GetNavigationFilter(), CachedTargetProjection);
			if (bCachedTargetProjectionSuccess)
			{
				FVector SelfRecoveryLocation = FVector::ZeroVector;
				if (TryFindNearbyNavigableGoal(MyController, SelfLocation, MoveReq.GetNavigationFilter(), SelfRecoveryLocation))
				{
					GoalLocation = SelfRecoveryLocation;
					bUseOffNavMove = true;
				}
			}
		}
	}

	if (bEnableComplexFallback && bHasGoalLocation && BehaviorSettings->OffNavTargetCooldownSeconds > 0.0f)
	{
		const double CurrentTime = MyController->GetWorld() ? MyController->GetWorld()->GetTimeSeconds() : FPlatformTime::Seconds();
		const double InactiveRetentionSeconds = FMath::Max(
			static_cast<double>(BehaviorSettings->OffNavTargetCooldownSeconds) * 3.0,
			30.0);
		PruneOffNavFailureMap(CurrentTime, InactiveRetentionSeconds);

		if (const FNeonOffNavGoalFailureRecord* FoundRecord = GNeonOffNavGoalFailureMap.Find(MyMemory->GoalFailureKey))
		{
			if (FoundRecord->CooldownEndTime > CurrentTime)
			{
				if (bPerfInstrumentationEnabled)
				{
					++GNeonComplexNavPerfStats.GoalCooldownRejects;
				}
				return EBTNodeResult::Failed;
			}
		}
	}

	if (!bUseOffNavMove && bEnableComplexFallback && bHasGoalLocation)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(UNeonAIBTTask_MoveTo::PerformMoveTask_FallbackResolve);

		FVector ProjectedGoal = FVector::ZeroVector;
		const bool bProjectSuccess = bHasCachedTargetProjection
			? bCachedTargetProjectionSuccess
			: TryProjectMoveGoal(MyController, GoalLocation, MoveReq.GetNavigationFilter(), ProjectedGoal);
		if (bHasCachedTargetProjection)
		{
			ProjectedGoal = CachedTargetProjection;
		}
		if (bProjectSuccess)
		{
			GoalLocation = ProjectedGoal;
			UE_VLOG_UELOG(MyController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: ProjectGoal success -> %s"), *ProjectedGoal.ToString());
			UE_VLOG_LOCATION(MyController, LogNeonAIBehavior, VeryVerbose, ProjectedGoal, 15.f, FColor::Green, TEXT("MoveTo ProjectedGoal"));
		}
		else
		{
			FVector NearbyGoal = FVector::ZeroVector;
			if (TryFindNearbyNavigableGoal(MyController, GoalLocation, MoveReq.GetNavigationFilter(), NearbyGoal))
			{
				GoalLocation = NearbyGoal;
				UE_VLOG_UELOG(MyController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: Nearby projection success -> %s"), *NearbyGoal.ToString());
				UE_VLOG_LOCATION(MyController, LogNeonAIBehavior, VeryVerbose, NearbyGoal, 18.f, FColor::Yellow, TEXT("MoveTo NearbyGoal"));
			}
			else
			{
				bUseOffNavMove = true;
				UE_VLOG_UELOG(MyController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: Fallback -> OffNav"));
			}
		}
	}

	if (bUseOffNavMove)
	{
		if (bPerfInstrumentationEnabled)
		{
			++GNeonComplexNavPerfStats.OffNavMoveRequests;
		}

		MoveReq.SetUsePathfinding(false);
		MoveReq.SetProjectGoalLocation(false);
		MoveReq.SetRequireNavigableEndLocation(false);

		if (!bHasGoalLocation)
		{
			return EBTNodeResult::Failed;
		}

		MoveReq.SetGoalLocation(GoalLocation);
		UE_VLOG_UELOG(MyController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: OffNav Goal=%s"), *GoalLocation.ToString());
	}
	else
	{
		if (TargetActor && bTrackMovingGoal.GetValue(*MyBlackboard))
		{
			MoveReq.SetGoalActor(TargetActor);
		}
		else if (bHasGoalLocation)
		{
			MoveReq.SetGoalLocation(GoalLocation);
			UE_VLOG_UELOG(MyController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: Nav Goal=%s"), *GoalLocation.ToString());
		}
	}

	if (!MoveReq.IsValid())
	{
		return EBTNodeResult::Failed;
	}

	MyMemory->LastMoveGoalLocation = GoalLocation;
	MyMemory->bUseOffNavMove = bUseOffNavMove;
	MyMemory->bCurrentMoveFromOffNavSlide = bCurrentMoveFromOffNavSlide;
	MyMemory->bHasOffNavGoalOverride = false;

	ApplyBlockDetectionProfile(MyController, bUseOffNavMove);

	if (UPathFollowingComponent* PathFollowingComponent = MyController->GetPathFollowingComponent())
	{
		PathFollowingComponent->SetStopMovementOnFinish(bShouldStopOnMovementFinish);
	}

	UAITask_MoveTo* MoveTask = MyMemory->BaseMemory.Task.Get();
	const bool bReuseExistingTask = (MoveTask != nullptr);

	MoveTask = PrepareMoveTask(OwnerComp, MoveTask, MoveReq);
	if (!MoveTask)
	{
		return EBTNodeResult::Failed;
	}

	MyMemory->BaseMemory.bObserverCanFinishTask = false;

	if (bReuseExistingTask)
	{
		if (MoveTask->IsActive())
		{
			MoveTask->ConditionalPerformMove();
		}
	}
	else
	{
		MyMemory->BaseMemory.Task = MoveTask;
		MoveTask->ReadyForActivation();
	}

	MyMemory->BaseMemory.bObserverCanFinishTask = true;
	NodeResult = (MoveTask->GetState() != EGameplayTaskState::Finished) ? EBTNodeResult::InProgress :
		MoveTask->WasMoveSuccessful() ? EBTNodeResult::Succeeded :
		EBTNodeResult::Failed;

	// Nav MoveTo 可能会同步失败（例如路径不可达），此时主动降级一次 OffNav，避免直接结束任务。
	const bool bCanRetryNavFailWithOffNav = NodeResult == EBTNodeResult::Failed
		&& bEnableComplexFallback
		&& bHasGoalLocation
		&& !bUseOffNavMove
		&& !MyMemory->bTriedNavFailOffNavRetry;
	if (bCanRetryNavFailWithOffNav)
	{
		if (bPerfInstrumentationEnabled)
		{
			++GNeonComplexNavPerfStats.NavFailOffNavRetryAttempts;
			++GNeonComplexNavPerfStats.NavFailOffNavRetryStarts;
		}

		const EPathFollowingResult::Type SyncFailResult = MoveTask->GetMoveResult();
		UE_VLOG_UELOG(MyController, LogNeonAIBehavior, VeryVerbose,
			TEXT("NeonMoveTo: Nav SyncFail(%d) -> Retry OffNav"), static_cast<int32>(SyncFailResult));

		MyMemory->bTriedNavFailOffNavRetry = true;
		MyMemory->bUseOffNavMove = true;
		MyMemory->bCurrentMoveFromOffNavSlide = false;
		MyMemory->bHasOffNavGoalOverride = false;
		return PerformMoveTask(OwnerComp, NodeMemory);
	}

	return NodeResult;
}

void UNeonAIBTTask_MoveTo::OnGameplayTaskDeactivated(UGameplayTask& Task)
{
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIMoveTo_OnGameplayTaskDeactivated);
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonAIBTTask_MoveTo::OnGameplayTaskDeactivated);

	UAITask_MoveTo* MoveTask = Cast<UAITask_MoveTo>(&Task);
	if (!MoveTask || !MoveTask->GetAIController() || MoveTask->GetState() == EGameplayTaskState::Paused)
	{
		return;
	}

	UBehaviorTreeComponent* BehaviorComp = GetBTComponentForTask(Task);
	if (!BehaviorComp)
	{
		return;
	}

	uint8* RawMemory = BehaviorComp->GetNodeMemory(this, BehaviorComp->FindInstanceContainingNode(this));
	FNeonBTMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FNeonBTMoveToTaskMemory>(RawMemory);
	if (!MyMemory || !MyMemory->BaseMemory.bObserverCanFinishTask || (MoveTask != MyMemory->BaseMemory.Task))
	{
		return;
	}

	const bool bMoveSuccess = MoveTask->WasMoveSuccessful();
	const EPathFollowingResult::Type MoveResult = MoveTask->GetMoveResult();
	const UNeonAIBehaviorSettings* BehaviorSettings = GetBehaviorSettings();
	const bool bPerfInstrumentationEnabled = IsComplexNavPerfInstrumentationEnabled(BehaviorSettings);
	AAIController* MoveController = MoveTask->GetAIController();
	if (MoveController)
	{
		const TCHAR* MoveResultText = TEXT("Unknown");
		switch (MoveResult)
		{
		case EPathFollowingResult::Success:
			MoveResultText = TEXT("Success");
			break;
		case EPathFollowingResult::Blocked:
			MoveResultText = TEXT("Blocked");
			break;
		case EPathFollowingResult::OffPath:
			MoveResultText = TEXT("OffPath");
			break;
		case EPathFollowingResult::Aborted:
			MoveResultText = TEXT("Aborted");
			break;
		case EPathFollowingResult::Invalid:
			MoveResultText = TEXT("Invalid");
			break;
		default:
			break;
		}

		UE_VLOG_UELOG(MoveController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: Deactivated Result=%s Success=%s OffNav=%s Slide=%s"),
			MoveResultText,
			bMoveSuccess ? TEXT("true") : TEXT("false"),
			MyMemory->bUseOffNavMove ? TEXT("true") : TEXT("false"),
			MyMemory->bCurrentMoveFromOffNavSlide ? TEXT("true") : TEXT("false"));
	}

	if (bMoveSuccess && MyMemory->bCurrentMoveFromOffNavSlide && bPerfInstrumentationEnabled)
	{
		++GNeonComplexNavPerfStats.OffNavBlockedSlideRetrySuccess;
	}

	const bool bBlockedInNavMode = !bMoveSuccess
		&& MoveResult == EPathFollowingResult::Blocked
		&& !MyMemory->bUseOffNavMove;
	if (bBlockedInNavMode)
	{
		const bool bCanRetryFromNavBlocked = BehaviorSettings
			&& BehaviorSettings->bEnableComplexNavFallback
			&& !MyMemory->bTriedNavFailOffNavRetry;
		if (bCanRetryFromNavBlocked)
		{
			if (bPerfInstrumentationEnabled)
			{
				++GNeonComplexNavPerfStats.NavFailOffNavRetryAttempts;
				++GNeonComplexNavPerfStats.NavFailOffNavRetryStarts;
			}
			if (MoveController)
			{
				UE_VLOG_UELOG(MoveController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: Nav Blocked -> Retry OffNav"));
			}

			MyMemory->bTriedNavFailOffNavRetry = true;
			MyMemory->bUseOffNavMove = true;
			MyMemory->bCurrentMoveFromOffNavSlide = false;
			MyMemory->bHasOffNavGoalOverride = false;

			const EBTNodeResult::Type RetryResult = PerformMoveTask(*BehaviorComp, RawMemory);
			if (RetryResult != EBTNodeResult::InProgress)
			{
				FinishLatentTask(*BehaviorComp, RetryResult);
			}
			return;
		}

		if (MoveController)
		{
			UE_VLOG_UELOG(MoveController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: Nav Blocked -> Fail"));
		}
		if (bPerfInstrumentationEnabled)
		{
			++GNeonComplexNavPerfStats.NavBlockedDirectFails;
		}
	}

	const bool bCanRetryBlockedOffNavWithSlide = !bMoveSuccess
		&& BehaviorSettings
		&& MyMemory->bUseOffNavMove
		&& MoveResult == EPathFollowingResult::Blocked
		&& BehaviorSettings->bEnableOffNavBlockedSlideFallback
		&& MyMemory->OffNavBlockedSlideAttemptCount < FMath::Max(0, BehaviorSettings->OffNavBlockedSlideMaxAttempts);
	if (bCanRetryBlockedOffNavWithSlide)
	{
		if (bPerfInstrumentationEnabled)
		{
			++GNeonComplexNavPerfStats.OffNavBlockedSlideAttempts;
		}

		FVector SlideGoalLocation = FVector::ZeroVector;
		const bool bSlideGoalBuilt = TryBuildOffNavSlideGoal(
			MoveController,
			MyMemory->LastMoveGoalLocation,
			MoveController ? MoveController->GetDefaultNavigationFilterClass() : TSubclassOf<UNavigationQueryFilter>(),
			BehaviorSettings,
			SlideGoalLocation);
		if (bSlideGoalBuilt)
		{
			if (MoveController)
			{
				UE_VLOG_UELOG(MoveController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: OffNav Blocked -> SlideRetry Goal=%s"), *SlideGoalLocation.ToString());
				UE_VLOG_LOCATION(MoveController, LogNeonAIBehavior, VeryVerbose, SlideGoalLocation, 20.f, FColor::Orange, TEXT("MoveTo OffNavSlideRetry"));
			}
			if (bPerfInstrumentationEnabled)
			{
				++GNeonComplexNavPerfStats.OffNavBlockedSlideRetryStarts;
			}

			MyMemory->OffNavBlockedSlideAttemptCount++;
			MyMemory->bUseOffNavMove = true;
			MyMemory->bCurrentMoveFromOffNavSlide = true;
			MyMemory->bHasOffNavGoalOverride = true;
			MyMemory->OffNavGoalOverride = SlideGoalLocation;

			const EBTNodeResult::Type RetryResult = PerformMoveTask(*BehaviorComp, RawMemory);
			if (RetryResult != EBTNodeResult::InProgress)
			{
				FinishLatentTask(*BehaviorComp, RetryResult);
			}
			return;
		}

		if (MoveController)
		{
			UE_VLOG_UELOG(MoveController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: OffNav Blocked -> SlideRetryBuildFailed"));
		}
		if (bPerfInstrumentationEnabled)
		{
			++GNeonComplexNavPerfStats.OffNavBlockedSlideBuildFailed;
		}
	}

	if (!bMoveSuccess
		&& BehaviorSettings
		&& MyMemory->bUseOffNavMove
		&& MoveResult == EPathFollowingResult::Blocked
		&& MyMemory->GoalFailureKey != 0
		&& BehaviorSettings->OffNavTargetCooldownSeconds > 0.0f)
	{
		const double CurrentTime = MoveTask->GetWorld() ? MoveTask->GetWorld()->GetTimeSeconds() : FPlatformTime::Seconds();
		FNeonOffNavGoalFailureRecord& Record = GNeonOffNavGoalFailureMap.FindOrAdd(MyMemory->GoalFailureKey);
		Record.FailureCount++;
		Record.LastTouchTime = CurrentTime;

		const int32 MaxRetryPerTarget = FMath::Max(1, BehaviorSettings->OffNavMaxRetryPerTarget);
		if (Record.FailureCount >= MaxRetryPerTarget)
		{
			Record.FailureCount = 0;
			Record.CooldownEndTime = CurrentTime + BehaviorSettings->OffNavTargetCooldownSeconds;
		}
	}

	if (!bMoveSuccess
		&& BehaviorSettings
		&& BehaviorSettings->bTreatBlockedAsOffNavHardFail
		&& MyMemory->bUseOffNavMove
		&& MoveResult == EPathFollowingResult::Blocked)
	{
		if (MoveController)
		{
			UE_VLOG_UELOG(MoveController, LogNeonAIBehavior, VeryVerbose, TEXT("NeonMoveTo: OffNav Blocked -> HardFail"));
		}
		if (bPerfInstrumentationEnabled)
		{
			++GNeonComplexNavPerfStats.OffNavBlockedHardFails;
		}

		FlushComplexNavPerfStatsIfNeeded(BehaviorSettings, MoveTask->GetWorld());
		FinishLatentTask(*BehaviorComp, EBTNodeResult::Failed);
		return;
	}

	if (bMoveSuccess && MyMemory->GoalFailureKey != 0)
	{
		GNeonOffNavGoalFailureMap.Remove(MyMemory->GoalFailureKey);
	}

	MyMemory->bCurrentMoveFromOffNavSlide = false;
	MyMemory->bHasOffNavGoalOverride = false;

	FlushComplexNavPerfStatsIfNeeded(BehaviorSettings, MoveTask->GetWorld());

	FinishLatentTask(*BehaviorComp, bMoveSuccess ? EBTNodeResult::Succeeded : EBTNodeResult::Failed);
}

void UNeonAIBTTask_MoveTo::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTNodeResult::Type TaskResult)
{
	AAIController* MyController = OwnerComp.GetAIOwner();
	ApplyBlockDetectionProfile(MyController, false);

	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);

	if (!MyController)
	{
		return;
	}

	FNeonBTMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FNeonBTMoveToTaskMemory>(NodeMemory);
	if (MyMemory)
	{
		MyMemory->bUseOffNavMove = false;
		MyMemory->bCurrentMoveFromOffNavSlide = false;
		MyMemory->bHasOffNavGoalOverride = false;
		MyMemory->bTriedNavFailOffNavRetry = false;
		MyMemory->OffNavBlockedSlideAttemptCount = 0;
		MyMemory->OffNavGoalOverride = FVector::ZeroVector;
		MyMemory->LastMoveGoalLocation = FVector::ZeroVector;
		MyMemory->GoalFailureKey = 0;
	}

	UNeonAIPathFollowingComponent* PathFollowingComponent = Cast<UNeonAIPathFollowingComponent>(MyController->GetPathFollowingComponent());
	if (!PathFollowingComponent)
	{
		return;
	}

	// 如果不应该在移动完成时停步，设置一个保底延迟停步
	if (!bShouldStopOnMovementFinish)
	{
		PathFollowingComponent->RequestStopMovement(GuaranteedStopDelayFrame);
	}
}
