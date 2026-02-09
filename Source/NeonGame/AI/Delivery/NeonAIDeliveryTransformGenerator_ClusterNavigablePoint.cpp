#include "NeonAIDeliveryTransformGenerator_ClusterNavigablePoint.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "AI/Navigation/NeonRecastNavMesh.h"
#include "StructUtils/InstancedStruct.h"
#include "AI/NeonAILog.h"
#include "Components/PrimitiveComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "DrawDebugHelpers.h"
#include "HAL/IConsoleManager.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"

namespace UE::NeonAI::Delivery
{
	static int32 GetPointGenLogLevel()
	{
		const IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("NeonAI.Delivery.PointGenLogLevel"));
		return CVar ? CVar->GetInt() : 0;
	}

	static int32 ResolveBatchSampleAttempts(const int32 ConfiguredAttempts, const int32 RequestedCount)
	{
		if (ConfiguredAttempts > 0)
		{
			return ConfiguredAttempts;
		}
		return FMath::Clamp(RequestedCount * 8, 32, 4096);
	}
}

void UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::GenerateTransform(UWorld* World,
	const FNeonAITransformGeneratorParam& Param, const FNeonAIDeliveryTransformPayloadProcessDelegate& ResultFunc) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.Delivery.PointGen.Cluster.GenerateTransform"));
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIDelivery_PointGen_Cluster_GenerateTransform);
	const double GenerateStartSeconds = FPlatformTime::Seconds();
	const int32 PointGenLogLevel = UE::NeonAI::Delivery::GetPointGenLogLevel();

	const FVector OriginLocation = Param.Center;
	if (!ensure(FAISystem::IsValidLocation(OriginLocation)) || !World)
	{
		return;
	}

	// 绘制圆环边界
	if (bEnableDebugDraw && bDrawRingBoundaries)
	{
		DrawDebugRingBoundaries(World, OriginLocation, Param.MinRadius, Param.MaxRadius);
	}

	if (bEnableVisualLog)
	{
		UE_VLOG_LOCATION(this, LogNeonAIDelivery, Log, OriginLocation, 50.0f, FColor::White, TEXT("Generation Origin"));
	}

	UWorld* MutableWorld = const_cast<UWorld*>(World);
	// 获取导航系统
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(MutableWorld);
	if (!NavSys)
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT("UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint: Navigation system not found"));
		return;
	}

	ANavigationData* DefaultNavData = NavSys->GetDefaultNavDataInstance();
	if (!DefaultNavData)
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT("UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint: Main navigation data not found"));
		return;
	}

	const FVector DefaultNavExtent = DefaultNavData->GetDefaultQueryExtent();
	
	// 第一阶段：生成中心点
	TArray<FVector> ClusterCenters;
	if (!GenerateClusterCenters(World, Param, DefaultNavData, bUseCustomClusterCenterProjectNavExtent ? ClusterCenterProjectNavExtent : DefaultNavExtent, ClusterCenters))
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT("UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint: Failed to generate cluster centers. Location(%s), Radius(%.2f, %.2f), ClusterNum(%d)"), *Param.Center.ToCompactString(), Param.MinRadius, Param.MaxRadius, ClusterCenters.Num());
		return;
	}

	// 第二阶段：围绕每个中心点生成导航点
	int32 TotalGeneratedClusters = 0;
	for (int32 ClusterIndex = 0; ClusterIndex < ClusterCenters.Num(); ++ClusterIndex)
	{
		const FVector& CenterPoint = ClusterCenters[ClusterIndex];
		
		// 绘制集群边界
		if (bEnableDebugDraw && bDrawClusterBoundaries)
		{
			DrawDebugClusterBoundary(World, CenterPoint);
		}

		const bool bSuccess = GeneratePointsAroundCenter(World, Param, DefaultNavData, DefaultNavExtent, CenterPoint, ClusterIndex, ResultFunc);
		if (bSuccess)
		{
			TotalGeneratedClusters++;
			CachedClusterCenters.Add(CenterPoint);
		}
	}

	if (PointGenLogLevel >= 1)
	{
		const double DurationMs = (FPlatformTime::Seconds() - GenerateStartSeconds) * 1000.0;
		NEON_UE_LOG(this, LogNeonAIDelivery, Log,
			TEXT("ClusterPointGen Summary: Center(%s) RequestedAgents(%d) GeneratedClusters(%d/%d) DurationMs(%.2f) BatchEnabled(%s)"),
			*Param.Center.ToCompactString(), Param.GetAgentsNum(), TotalGeneratedClusters, ClusterCenters.Num(), DurationMs,
			bUseBatchPolySampling ? TEXT("true") : TEXT("false"));
	}

	if (bEnableVisualLog)
	{
		UE_VLOG(this, LogNeonAIDelivery, Log, TEXT("Generated %d/%d successful clusters"), TotalGeneratedClusters, ClusterCenters.Num());
	}
}

bool UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::GenerateClusterCenters(UWorld* World,
	const FNeonAITransformGeneratorParam& Param, ANavigationData* NavData, const FVector& NavExtent,
	TArray<FVector>& OutCenterPoints) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.Delivery.PointGen.Cluster.GenerateCenters"));
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIDelivery_PointGen_Cluster_GenerateCenters);
	const double StartSeconds = FPlatformTime::Seconds();
	const int32 PointGenLogLevel = UE::NeonAI::Delivery::GetPointGenLogLevel();

	const FVector OriginLocation = Param.Center;
	const double MinRadiusSq = FMath::Square(Param.MinRadius);
	const double MaxRadiusSq = FMath::Square(Param.MaxRadius);

	OutCenterPoints.Empty();
	const int32 RequestCenterPointNum = 1;
	bool bUsedBatchPath = false;
	FNeonNavPointSamplingStats BatchStats;
	int32 LegacyAttempts = 0;

	const auto LogSummary = [this, &Param, PointGenLogLevel, StartSeconds, &OutCenterPoints, RequestCenterPointNum,
		&bUsedBatchPath, &BatchStats, &LegacyAttempts]()
	{
		if (PointGenLogLevel <= 0)
		{
			return;
		}

		const double DurationMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
		NEON_UE_LOG(this, LogNeonAIDelivery, Log,
			TEXT("ClusterCenterGen Summary: Center(%s) Result(%d/%d) DurationMs(%.2f) UsedBatch(%s) LegacyAttempts(%d) BatchPolyCandidates(%d) BatchAttempts(%d) BatchAccepted(%d)"),
			*Param.Center.ToCompactString(), OutCenterPoints.Num(), RequestCenterPointNum, DurationMs,
			bUsedBatchPath ? TEXT("true") : TEXT("false"),
			LegacyAttempts,
			BatchStats.PolyCandidates, BatchStats.Attempts, BatchStats.Accepted);

		if (PointGenLogLevel >= 2)
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Verbose,
				TEXT("ClusterCenterGen RejectStats: Region(%d) Radius(%d) Spacing(%d) Reachability(%d) Predicate(%d)"),
				BatchStats.RejectByRegion, BatchStats.RejectByRadius, BatchStats.RejectBySpacing, BatchStats.RejectByReachability, BatchStats.RejectByPredicate);
		}
	};

	// ---------------- Poly Sampling Path ----------------
	if (bUseBatchPolySampling)
	{
		bUsedBatchPath = true;

		const bool bUseDirectCenterProjection =
			FMath::IsNearlyZero(Param.MinRadius, KINDA_SMALL_NUMBER) &&
			FMath::IsNearlyZero(Param.MaxRadius, KINDA_SMALL_NUMBER);
		if (bUseDirectCenterProjection)
		{
			FNavLocation ProjectedCenterLocation;
			bool bProjected = false;

			const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NavData);
			if (bFilterByMainRegion && NeonNavMesh)
			{
				bProjected = NeonNavMesh->ProjectPointToNavMeshWithRegionFilter(
					OriginLocation, ProjectedCenterLocation, NavExtent, nullptr, nullptr, bFilterByMainRegion, bAllowTempRegion);
			}

			if (!bProjected)
			{
				bProjected = NavData->ProjectPoint(OriginLocation, ProjectedCenterLocation, NavExtent);
			}

			if (bProjected)
			{
				const FVector FinalCenterLocation = ProjectedCenterLocation.Location;

				if (bEnableGroundMaterialFiltering)
				{
					const bool bMaterialValid = IsGroundMaterialValid(World, FinalCenterLocation);

					if (bEnableDebugDraw && bDrawGroundTraces)
					{
						const FVector TraceStart = FinalCenterLocation + FVector(0.0f, 0.0f, 50.0f);
						const FVector TraceEnd = FinalCenterLocation - FVector(0.0f, 0.0f, GroundTraceDistance);
						DrawDebugGroundTrace(World, TraceStart, TraceEnd, bMaterialValid, FinalCenterLocation);
					}

					if (!bMaterialValid && bEnableVisualLog && bVLogFailedAttempts)
					{
						UE_VLOG_LOCATION(this, LogNeonAIDelivery, Warning, FinalCenterLocation, 15.0f, FColor::Orange,
							TEXT("Center Ground Material Invalid"));
					}

					if (!bMaterialValid)
					{
						BatchStats.Attempts = 1;
						BatchStats.RejectByPredicate = 1;
						LogSummary();
						return false;
					}
				}

				OutCenterPoints.Add(FinalCenterLocation);
				BatchStats.Attempts = 1;
				BatchStats.Accepted = 1;

				if (bEnableDebugDraw && bDrawSuccessfulCenterPoints)
				{
					DrawDebugCenterPointCandidate(World, FinalCenterLocation, true);
				}

				if (bEnableVisualLog && bVLogCenterPoints)
				{
					UE_VLOG_LOCATION(this, LogNeonAIDelivery, Log, FinalCenterLocation, 30.0f, FColor::Yellow,
						TEXT("Cluster Center DirectProjection"));
				}

				NEON_UE_LOG(this, LogNeonAIDelivery, Verbose,
					TEXT("ClusterCenterGen: Direct center projection succeeded. Input(%s) Projected(%s)"),
					*OriginLocation.ToCompactString(), *FinalCenterLocation.ToCompactString());
			}

			LogSummary();
			return OutCenterPoints.Num() >= RequestCenterPointNum;
		}

		const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NavData);
		if (!NeonNavMesh)
		{
			LogSummary();
			return false;
		}

		FNeonNavPointSamplingParams SamplingParams;
		SamplingParams.Origin = OriginLocation;
		SamplingParams.MinRadius = Param.MinRadius;
		SamplingParams.MaxRadius = Param.MaxRadius;
		SamplingParams.TargetCount = RequestCenterPointNum;
		SamplingParams.MinSpacing = MinCenterPointSpacing;
		SamplingParams.MaxSampleAttempts = UE::NeonAI::Delivery::ResolveBatchSampleAttempts(
			BatchMaxSampleAttempts, RequestCenterPointNum);
		SamplingParams.MaxPolyCandidateCount = BatchMaxPolyCandidateCount;
		SamplingParams.bRequireReachableFromOrigin = bCheckNavigationConnectivity;
		SamplingParams.Filter = nullptr;
		SamplingParams.Querier = this;
		SamplingParams.bFilterByMainRegion = bFilterByMainRegion;
		SamplingParams.bAllowTempRegion = bAllowTempRegion;

		TArray<FVector> ExistingCenters;
		ExistingCenters.Reserve(CachedClusterCenters.Num() + OutCenterPoints.Num());
		ExistingCenters.Append(CachedClusterCenters);
		ExistingCenters.Append(OutCenterPoints);

		FNeonNavSamplePredicate Predicate;
		FNeonNavSamplePredicate* PredicatePtr = nullptr;
		if (bEnableGroundMaterialFiltering)
		{
			Predicate.BindLambda([this, World](const FNavLocation& Candidate)
			{
				return IsGroundMaterialValid(World, Candidate.Location);
			});
			PredicatePtr = &Predicate;
		}

		TArray<FNavLocation> SampledCenters;
		const bool bBatchSuccess = NeonNavMesh->SamplePoints(
			SamplingParams, SampledCenters, &ExistingCenters, PredicatePtr, &BatchStats);

		if (bBatchSuccess)
		{
			for (const FNavLocation& NavLocation : SampledCenters)
			{
				const FVector ProjectedLocation = NavLocation.Location;
				OutCenterPoints.Add(ProjectedLocation);

				if (bEnableDebugDraw && bDrawSuccessfulCenterPoints)
				{
					DrawDebugCenterPointCandidate(World, ProjectedLocation, true);
				}
				
				if (bEnableVisualLog && bVLogCenterPoints)
				{
					UE_VLOG_LOCATION(this, LogNeonAIDelivery, Log, ProjectedLocation, 30.0f, FColor::Yellow,
						TEXT("Cluster Center %d"), OutCenterPoints.Num());
				}
				NEON_UE_LOG(this, LogNeonAIDelivery, Verbose, TEXT("Generated cluster center %d at %s"),
					OutCenterPoints.Num(), *ProjectedLocation.ToString());
			}
		}
		LogSummary();
		return OutCenterPoints.Num() >= RequestCenterPointNum;
	}

	// ---------------- Legacy Sampling Path ----------------
	for (int32 AttemptIndex = 0; AttemptIndex < MaxCenterPointAttempts; ++AttemptIndex)
	{
		++LegacyAttempts;
		// 在圆环内随机生成候选中心点
		const float RandomAngle = FMath::RandRange(0.0f, 2.0f * PI);
		const float RandomRadius = FMath::Sqrt(FMath::RandRange(MinRadiusSq, MaxRadiusSq));

		const FVector2D RandomCirclePoint(FMath::Cos(RandomAngle) * RandomRadius, FMath::Sin(RandomAngle) * RandomRadius);
		FVector CandidateLocation = OriginLocation + FVector(RandomCirclePoint.X, RandomCirclePoint.Y, 0.0f);

		// 将候选位置投影到导航网格上
		FNavLocation NavLocation;
		bool bProjected = false;
		// NOTE: 使用基于 poly 的 Region 过滤，避免“先投射后过滤”导致主导航面遗漏。
		if (bFilterByMainRegion)
		{
			const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NavData);
			if (NeonNavMesh)
			{
				bProjected = NeonNavMesh->ProjectPointToNavMeshWithRegionFilter(
					CandidateLocation, NavLocation, NavExtent, nullptr, nullptr, bFilterByMainRegion, bAllowTempRegion);
			}
		}
		const bool bIsLastAttempt = (AttemptIndex == MaxCenterPointAttempts - 1);
		if (!bProjected)
		{
			// NOTE: 仅在最后一次尝试时可选回退到引擎原生投射逻辑。
			if (!bFilterByMainRegion || (bFallbackToDefaultProjectionOnLastAttempt && bIsLastAttempt))
			{
				bProjected = NavData->ProjectPoint(CandidateLocation, NavLocation, NavExtent);
			}
		}
		if (bProjected)
		{
			const FVector ProjectedLocation = NavLocation.Location;

			// 验证投影后的位置仍在有效范围内
			const float DistToOrigin = FVector::Dist2D(ProjectedLocation, OriginLocation);
			if (DistToOrigin >= Param.MinRadius && DistToOrigin <= Param.MaxRadius)
			{
				bool bTooClose = false;
				// 检查与缓存的中心点的最小间距
				for (const FVector& CachedClusterCenter : CachedClusterCenters)
				{
					if (FVector::DistSquared(ProjectedLocation, CachedClusterCenter) < FMath::Square(MinCenterPointSpacing))
					{
						bTooClose = true;
						break;
					}
				}
				if (!bTooClose)
				{
					// 检查与已生成中心点的最小间距
					for (const FVector& ExistingCenter : OutCenterPoints)
					{
						if (FVector::DistSquared(ProjectedLocation, ExistingCenter) < FMath::Square(MinCenterPointSpacing))
						{
							bTooClose = true;
							break;
						}
					}
				}

				if (!bTooClose)
				{
					// 检查地面物理材质（如果启用）
					bool bMaterialValid = true;
					if (bEnableGroundMaterialFiltering)
					{
						bMaterialValid = IsGroundMaterialValid(World, ProjectedLocation);

						// Debug绘制地面射线检测
						if (bEnableDebugDraw && bDrawGroundTraces)
						{
							const FVector TraceStart = ProjectedLocation + FVector(0.0f, 0.0f, 50.0f);
							const FVector TraceEnd = ProjectedLocation - FVector(0.0f, 0.0f, GroundTraceDistance);
							DrawDebugGroundTrace(World, TraceStart, TraceEnd, bMaterialValid, ProjectedLocation);
						}

						if (!bMaterialValid)
						{
							continue;
						}
					}

					// 检查到原点的导航连通性（如果启用）
					bool bConnected = true;
					if (bCheckNavigationConnectivity)
					{
						bConnected = IsNavigationConnected(World, NavData, ProjectedLocation, OriginLocation);

						// Debug绘制连通性检测
						if (bEnableDebugDraw && bDrawConnectivityTests)
						{
							DrawDebugConnectivityTest(World, ProjectedLocation, OriginLocation, bConnected);
						}

						if (bEnableVisualLog && bVLogConnectivityTests)
						{
							UE_VLOG_SEGMENT(this, LogNeonAIDelivery, Log, ProjectedLocation, OriginLocation,
								bConnected ? FColor::Green : FColor::Red, TEXT("Connectivity Test"));
						}

						if (!bConnected)
						{
							continue;
						}
					}

					OutCenterPoints.Add(ProjectedLocation);

					// Debug绘制成功的中心点
					if (bEnableDebugDraw && bDrawSuccessfulCenterPoints)
					{
						DrawDebugCenterPointCandidate(World, ProjectedLocation, true);
					}

					if (bEnableVisualLog && bVLogCenterPoints)
					{
						UE_VLOG_LOCATION(this, LogNeonAIDelivery, Log, ProjectedLocation, 30.0f, FColor::Yellow,
							TEXT("Cluster Center %d"), OutCenterPoints.Num());
					}

					NEON_UE_LOG(this, LogNeonAIDelivery, Verbose, TEXT("Generated cluster center %d at %s"),
						OutCenterPoints.Num(), *ProjectedLocation.ToString());

					if (OutCenterPoints.Num() >= RequestCenterPointNum)
					{
						break;
					}
				}
				else
				{
					// Debug绘制失败的中心点候选（间距过近）
					if (bEnableDebugDraw && bDrawCenterPointCandidates)
					{
						DrawDebugCenterPointCandidate(World, ProjectedLocation, false);
					}

					if (bEnableVisualLog && bVLogFailedAttempts)
					{
						UE_VLOG_LOCATION(this, LogNeonAIDelivery, Warning, ProjectedLocation, 15.0f, FColor::Orange,
							TEXT("Center Too Close"));
					}
				}
			}
			else
			{
				// Debug绘制范围外的候选点
				if (bEnableDebugDraw && bDrawCenterPointCandidates)
				{
					DrawDebugCenterPointCandidate(World, ProjectedLocation, false);
				}

				if (bEnableVisualLog && bVLogFailedAttempts)
				{
					UE_VLOG_LOCATION(this, LogNeonAIDelivery, Warning, ProjectedLocation, 10.0f, FColor::Red,
						TEXT("Center Out of Range"));
				}
			}
		}
		else
		{
			// Debug绘制导航投影失败的候选点
			if (bEnableDebugDraw && bDrawCenterPointCandidates)
			{
				DrawDebugCenterPointCandidate(World, CandidateLocation, false);
			}

			if (bEnableVisualLog && bVLogFailedAttempts)
			{
				UE_VLOG_LOCATION(this, LogNeonAIDelivery, Error, CandidateLocation, 8.0f, FColor::Purple,
					TEXT("Center Nav Projection Failed"));
			}
		}
	}

	LogSummary();
	return OutCenterPoints.Num() >= RequestCenterPointNum;
}

bool UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::GeneratePointsAroundCenter(UWorld* World,
	const FNeonAITransformGeneratorParam& Param, ANavigationData* DefaultNavData, const FVector& DefaultNavExtent,
	const FVector& CenterPoint, int32 ClusterIndex, const FNeonAIDeliveryTransformPayloadProcessDelegate& ResultFunc) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.Delivery.PointGen.Cluster.GeneratePointsAroundCenter"));
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIDelivery_PointGen_Cluster_GeneratePointsAroundCenter);
	const double StartSeconds = FPlatformTime::Seconds();
	const int32 PointGenLogLevel = UE::NeonAI::Delivery::GetPointGenLogLevel();

	//const int32 RequestPointNum = FMath::Min(Param.GetAgentsNum(), PointsPerCluster);
	const int32 RequestPointNum = FMath::Max(Param.GetAgentsNum(), 0);
	FNeonNavPointSamplingStats BatchStats;
	int32 DelegateRejectCount = 0;
	int32 BatchFallbackCenterCount = 0;
	bool bAttemptedBatchPath = false;

	if (RequestPointNum <= 0)
	{
		if (PointGenLogLevel >= 1)
		{
			const double DurationMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
			NEON_UE_LOG(this, LogNeonAIDelivery, Log,
				TEXT("ClusterPointGen Summary: Cluster(%d) Requested(0) Generated(0) DurationMs(%.2f) UsedBatch(false)"),
				ClusterIndex, DurationMs);
		}
		return true;
	}

	// ---------------- Poly Sampling Path ----------------
	if (bUseBatchPolySampling)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.Delivery.PointGen.Cluster.BatchPath"));
		QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIDelivery_PointGen_Cluster_BatchPath);
		bAttemptedBatchPath = true;

		struct FBatchPointSlot
		{
			int32 AgentIndex = INDEX_NONE;
			FGameplayTag Type;
			ANavigationData* NavData = nullptr;
		};

		TArray<FBatchPointSlot> Slots;
		Slots.Reserve(RequestPointNum);
		for (int32 SlotAgentIndex = 0; SlotAgentIndex < Param.AgentParams.Num() && Slots.Num() < RequestPointNum; ++SlotAgentIndex)
		{
			const auto& AgentParam = Param.AgentParams[SlotAgentIndex];
			if (AgentParam.RequestNum <= 0)
			{
				NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT(" Agent type %s request num is %d, skip"), *AgentParam.Type.ToString(), AgentParam.RequestNum);
				continue;
			}

			ANavigationData* AgentNavData = AgentParam.GetNavData(World);
			if (!AgentNavData)
			{
				AgentNavData = DefaultNavData;
			}

			for (int32 SlotCount = 0; SlotCount < AgentParam.RequestNum && Slots.Num() < RequestPointNum; ++SlotCount)
			{
				FBatchPointSlot& NewSlot = Slots.AddDefaulted_GetRef();
				NewSlot.AgentIndex = SlotAgentIndex;
				NewSlot.Type = AgentParam.Type;
				NewSlot.NavData = AgentNavData;
			}
		}

		bool bBatchFailed = Slots.Num() < RequestPointNum;
		TArray<FInstancedStruct> PendingPayloads;
		TArray<FVector> PendingGeneratedPoints;
		PendingPayloads.Reserve(RequestPointNum);
		PendingGeneratedPoints.Reserve(RequestPointNum);

		int32 SlotCursor = 0;
		while (!bBatchFailed && SlotCursor < Slots.Num())
		{
			const int32 GroupAgentIndex = Slots[SlotCursor].AgentIndex;
			ANavigationData* GroupNavData = Slots[SlotCursor].NavData;
			const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(GroupNavData);
			if (!NeonNavMesh)
			{
				bBatchFailed = true;
				break;
			}

			const int32 GroupStart = SlotCursor;
			while (SlotCursor < Slots.Num() && Slots[SlotCursor].AgentIndex == GroupAgentIndex)
			{
				++SlotCursor;
			}
			const int32 GroupEnd = SlotCursor;
			const int32 GroupSlotCount = GroupEnd - GroupStart;
			const int32 OversampleCount = GroupSlotCount + FMath::Min(GroupSlotCount, 4);

			FNeonNavPointSamplingParams SamplingParams;
			SamplingParams.Origin = CenterPoint;
			SamplingParams.MinRadius = 0.f;
			SamplingParams.MaxRadius = ClusterRadius;
			SamplingParams.TargetCount = OversampleCount;
			SamplingParams.MinSpacing = PointSpacing;
			SamplingParams.MaxSampleAttempts = UE::NeonAI::Delivery::ResolveBatchSampleAttempts(
				BatchMaxSampleAttempts, OversampleCount);
			SamplingParams.MaxPolyCandidateCount = BatchMaxPolyCandidateCount;
			SamplingParams.bRequireReachableFromOrigin = bCheckNavigationConnectivity && bRequireConnectivityToCenter;
			SamplingParams.Filter = nullptr;
			SamplingParams.Querier = this;
			SamplingParams.bFilterByMainRegion = bFilterByMainRegion;
			SamplingParams.bAllowTempRegion = bAllowTempRegion;

			FNeonNavSamplePredicate Predicate;
			FNeonNavSamplePredicate* PredicatePtr = nullptr;
			if (bEnableGroundMaterialFiltering)
			{
				Predicate.BindLambda([this, World](const FNavLocation& Candidate)
				{
					return IsGroundMaterialValid(World, Candidate.Location);
				});
				PredicatePtr = &Predicate;
			}

			TArray<FNavLocation> SampledLocations;
			FNeonNavPointSamplingStats GroupStats;
			NeonNavMesh->SamplePoints(SamplingParams, SampledLocations, &PendingGeneratedPoints, PredicatePtr, &GroupStats);
			BatchStats.Append(GroupStats);

			int32 CandidateCursor = 0;
			for (int32 SlotIndex = GroupStart; SlotIndex < GroupEnd; ++SlotIndex)
			{
				const FBatchPointSlot& Slot = Slots[SlotIndex];
				bool bSlotGenerated = false;

				while (CandidateCursor < SampledLocations.Num())
				{
					const FVector ProjectedLocation = SampledLocations[CandidateCursor++].Location;
					const FTransform GeneratedTransform(FRotator::ZeroRotator, ProjectedLocation);

					FInstancedStruct PayloadStruct(FNeonAIDeliveryClusterNavigablePointTransformPayLoad::StaticStruct());
					bool bShouldProcess = true;
					if (Param.PreTransformProcessDelegate.IsBound())
					{
						bShouldProcess = Param.PreTransformProcessDelegate.Execute(PayloadStruct);
					}
					if (!bShouldProcess)
					{
						++DelegateRejectCount;
						continue;
					}

					FNeonAIDeliveryClusterNavigablePointTransformPayLoad& Payload = PayloadStruct.GetMutable<FNeonAIDeliveryClusterNavigablePointTransformPayLoad>();
					Payload.SetTransform(GeneratedTransform);
					Payload.ClusterIndex = ClusterIndex;
					Payload.ClusterCenter = CenterPoint;
					Payload.SetType(Slot.Type);

					if (Param.PostTransformProcessDelegate.IsBound())
					{
						bShouldProcess = Param.PostTransformProcessDelegate.Execute(PayloadStruct);
					}
					if (!bShouldProcess)
					{
						++DelegateRejectCount;
						continue;
					}

					PendingPayloads.Add(PayloadStruct);
					PendingGeneratedPoints.Add(ProjectedLocation);
					bSlotGenerated = true;
					break;
				}

				if (!bSlotGenerated)
				{
					if (bAddCenterPointToClusterWhenPointGenerateFail)
					{
						FInstancedStruct PayloadStruct(FNeonAIDeliveryClusterNavigablePointTransformPayLoad::StaticStruct());
						FNeonAIDeliveryClusterNavigablePointTransformPayLoad& Payload = PayloadStruct.GetMutable<FNeonAIDeliveryClusterNavigablePointTransformPayLoad>();
						Payload.SetTransform(FTransform(CenterPoint));
						Payload.ClusterIndex = ClusterIndex;
						Payload.ClusterCenter = CenterPoint;
						Payload.SetType(Slot.Type);
						PendingPayloads.Add(PayloadStruct);
						PendingGeneratedPoints.Add(CenterPoint);
						++BatchFallbackCenterCount;
					}
					else
					{
						bBatchFailed = true;
						break;
					}
				}
			}
		}

		int32 SuccessfulGenerations = 0;
		if (PendingPayloads.Num() > 0)
		{
			for (const FInstancedStruct& PayloadStruct : PendingPayloads)
			{
				ResultFunc(PayloadStruct);
				++SuccessfulGenerations;

				const FNeonAIDeliveryClusterNavigablePointTransformPayLoad& Payload = PayloadStruct.Get<FNeonAIDeliveryClusterNavigablePointTransformPayLoad>();
				const FVector GeneratedLocation = Payload.GetLocation();
				if (bEnableDebugDraw && bDrawSuccessfulClusterPoints)
				{
					DrawDebugClusterPointCandidate(World, GeneratedLocation, true, ClusterIndex);
				}
				if (bEnableVisualLog && bVLogClusterPoints)
				{
					UE_VLOG_LOCATION(this, LogNeonAIDelivery, Log, GeneratedLocation, 15.0f, FColor::Green,
						TEXT("Cluster %d Point %d"), ClusterIndex, SuccessfulGenerations);
				}
			}
		}

		if (PointGenLogLevel >= 1)
		{
			const double DurationMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
			NEON_UE_LOG(this, LogNeonAIDelivery, Log,
				TEXT("ClusterPointGen Summary: Cluster(%d) Requested(%d) Generated(%d) DurationMs(%.2f) UsedBatch(true) FullyGenerated(%s) BatchPolyCandidates(%d) BatchAttempts(%d) BatchAccepted(%d)"),
				ClusterIndex, RequestPointNum, SuccessfulGenerations, DurationMs,
				(SuccessfulGenerations >= RequestPointNum && !bBatchFailed) ? TEXT("true") : TEXT("false"),
				BatchStats.PolyCandidates, BatchStats.Attempts, BatchStats.Accepted);
			if (PointGenLogLevel >= 2)
			{
				NEON_UE_LOG(this, LogNeonAIDelivery, Verbose,
					TEXT("ClusterPointGen RejectStats: Region(%d) Radius(%d) Spacing(%d) Reachability(%d) Predicate(%d) DelegateReject(%d) CenterFallback(%d)"),
					BatchStats.RejectByRegion, BatchStats.RejectByRadius, BatchStats.RejectBySpacing, BatchStats.RejectByReachability, BatchStats.RejectByPredicate,
					DelegateRejectCount, BatchFallbackCenterCount);
			}
		}

		return SuccessfulGenerations > 0;
	}

	// ---------------- Legacy Sampling Path ----------------
	TArray<FVector> GeneratedPoints;
	const float ClusterRadiusSq = FMath::Square(ClusterRadius);
	int32 SuccessfulGenerations = 0;

	int32 AgentIndex = 0;
	int32 AgentAlreadyGenerated = 0;
	
	for (int32 PointIndex = 0; PointIndex < RequestPointNum; ++PointIndex)
	{
		if (AgentIndex >= Param.AgentParams.Num())
		{
			break;
		}

		bool bPointGenerated = false;
		const auto& AgentParam = Param.AgentParams[AgentIndex];

		if (AgentParam.RequestNum <= 0)
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT(" Agent type %s request num is %d, skip"), *AgentParam.Type.ToString(), AgentParam.RequestNum);
			AgentIndex++;
			continue;
		}
		
		ANavigationData* AgentNavData = AgentParam.GetNavData(World);
		if (!AgentNavData) AgentNavData = DefaultNavData;
		const FVector AgentNavExtent = AgentNavData ? AgentNavData->GetDefaultQueryExtent() : DefaultNavExtent;
		
		for (int32 AttemptIndex = 0; AttemptIndex < MaxPointGenerationAttempts; ++AttemptIndex)
		{
			// 在中心点周围的圆形区域内生成候选点
			const float RandomAngle = FMath::RandRange(0.0f, 2.0f * PI);
			const float RandomRadius = FMath::Sqrt(FMath::RandRange(0.0f, ClusterRadiusSq)); // 使用平方根保证均匀分布
			
			const FVector2D RandomCirclePoint(FMath::Cos(RandomAngle) * RandomRadius, FMath::Sin(RandomAngle) * RandomRadius);
			FVector CandidateLocation = CenterPoint + FVector(RandomCirclePoint.X, RandomCirclePoint.Y, 0.0f);
			
			// 将候选位置投影到导航网格上
			FNavLocation NavLocation;
			bool bProjected = false;
			// NOTE: 使用基于 poly 的 Region 过滤，避免“先投射后过滤”导致主导航面遗漏。
			if (bFilterByMainRegion)
			{
				const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(AgentNavData);
				if (NeonNavMesh)
				{
					bProjected = NeonNavMesh->ProjectPointToNavMeshWithRegionFilter(
						CandidateLocation, NavLocation, AgentNavExtent, nullptr, nullptr, bFilterByMainRegion, bAllowTempRegion);
				}
			}
			const bool bIsLastAttempt = (AttemptIndex == MaxPointGenerationAttempts - 1);
			if (!bProjected && AgentNavData)
			{
				// NOTE: 仅在最后一次尝试时可选回退到引擎原生投射逻辑。
				if (!bFilterByMainRegion || (bFallbackToDefaultProjectionOnLastAttempt && bIsLastAttempt))
				{
					bProjected = AgentNavData->ProjectPoint(CandidateLocation, NavLocation, AgentNavExtent);
				}
			}
			if (bProjected)
			{
				const FVector ProjectedLocation = NavLocation.Location;
				
				// 验证投影后的位置仍在中心点周围的圆形区域内
				const float DistToCenter = FVector::Dist2D(ProjectedLocation, CenterPoint);
				if (DistToCenter <= ClusterRadius)
				{
					// 检查与已生成点的最小间距
					bool bTooClose = false;
					for (const FVector& ExistingPoint : GeneratedPoints)
					{
						if (FVector::Dist(ProjectedLocation, ExistingPoint) < PointSpacing)
						{
							bTooClose = true;
							break;
						}
					}
					
					if (!bTooClose)
					{
						// 检查地面物理材质（如果启用）
						bool bMaterialValid = true;
						if (bEnableGroundMaterialFiltering)
						{
							bMaterialValid = IsGroundMaterialValid(World, ProjectedLocation);
							
							// Debug绘制地面射线检测
							if (bEnableDebugDraw && bDrawGroundTraces)
							{
								const FVector TraceStart = ProjectedLocation + FVector(0.0f, 0.0f, 50.0f);
								const FVector TraceEnd = ProjectedLocation - FVector(0.0f, 0.0f, GroundTraceDistance);
								DrawDebugGroundTrace(World, TraceStart, TraceEnd, bMaterialValid, ProjectedLocation);
							}
							
							if (!bMaterialValid)
							{
								continue;
							}
						}
						
						// 检查导航连通性（如果启用）
						bool bConnected = true;
						if (bCheckNavigationConnectivity && bRequireConnectivityToCenter)
						{
							bConnected = IsNavigationConnected(World, AgentNavData, ProjectedLocation, CenterPoint);
							
							// Debug绘制连通性检测
							if (bEnableDebugDraw && bDrawConnectivityTests)
							{
								DrawDebugConnectivityTest(World, ProjectedLocation, CenterPoint, bConnected);
							}

							if (bEnableVisualLog && bVLogConnectivityTests)
							{
								UE_VLOG_SEGMENT(this, LogNeonAIDelivery, Log, ProjectedLocation, CenterPoint,
									bConnected ? FColor::Cyan : FColor::Magenta, TEXT("Cluster Point Connectivity"));
							}
							
							if (!bConnected)
							{
								continue;
							}
						}
						
						// 创建变换数据
						const FTransform GeneratedTransform(FRotator::ZeroRotator, ProjectedLocation);
						
						// 应用预处理委托（如果有）
						FInstancedStruct PayloadStruct(FNeonAIDeliveryClusterNavigablePointTransformPayLoad::StaticStruct());
						bool bShouldProcess = true;
						
						if (Param.PreTransformProcessDelegate.IsBound())
						{
							bShouldProcess = Param.PreTransformProcessDelegate.Execute(PayloadStruct);
						}
						
						if (bShouldProcess)
						{
							// 设置payload数据
							FNeonAIDeliveryClusterNavigablePointTransformPayLoad& Payload = PayloadStruct.GetMutable<FNeonAIDeliveryClusterNavigablePointTransformPayLoad>();
							Payload.SetTransform(GeneratedTransform);
							Payload.ClusterIndex = ClusterIndex;
							Payload.ClusterCenter = CenterPoint;
							Payload.SetType(Param.AgentParams[AgentIndex].Type);
							
							// 应用后处理委托（如果有）
							if (Param.PostTransformProcessDelegate.IsBound())
							{
								bShouldProcess = Param.PostTransformProcessDelegate.Execute(PayloadStruct);
							}
							
							if (bShouldProcess)
							{
								// 调用结果回调函数
								ResultFunc(PayloadStruct);
								
								// 记录生成的位置
								GeneratedPoints.Add(ProjectedLocation);
								SuccessfulGenerations++;
								bPointGenerated = true;
								
								GetNextAgentTypeAndAdvance(Param, AgentIndex, AgentAlreadyGenerated, Payload.Type);
								
								// Debug绘制成功的集群点
								if (bEnableDebugDraw && bDrawSuccessfulClusterPoints)
								{
									DrawDebugClusterPointCandidate(World, ProjectedLocation, true, ClusterIndex);
								}

								if (bEnableVisualLog && bVLogClusterPoints)
								{
									UE_VLOG_LOCATION(this, LogNeonAIDelivery, Log, ProjectedLocation, 15.0f, FColor::Green,
										TEXT("Cluster %d Point %d"), ClusterIndex, SuccessfulGenerations);
								}
								break;
							}
						}
					}
					else
					{
						// Debug绘制间距过近的候选点
						if (bEnableDebugDraw && bDrawClusterPointCandidates)
						{
							DrawDebugClusterPointCandidate(World, ProjectedLocation, false, ClusterIndex);
						}

						if (bEnableVisualLog && bVLogFailedAttempts)
						{
							UE_VLOG_LOCATION(this, LogNeonAIDelivery, Warning, ProjectedLocation, 8.0f, FColor::Orange,
								TEXT("Cluster Point Too Close"));
						}
					}
				}
				else
				{
					// Debug绘制超出集群范围的候选点
					if (bEnableDebugDraw && bDrawClusterPointCandidates)
					{
						DrawDebugClusterPointCandidate(World, ProjectedLocation, false, ClusterIndex);
					}

					if (bEnableVisualLog && bVLogFailedAttempts)
					{
						UE_VLOG_LOCATION(this, LogNeonAIDelivery, Warning, ProjectedLocation, 6.0f, FColor::Red,
							TEXT("Cluster Point Out of Range"));
					}
				}
			}
			else
			{
				// Debug绘制导航投影失败的候选点
				if (bEnableDebugDraw && bDrawClusterPointCandidates)
				{
					DrawDebugClusterPointCandidate(World, CandidateLocation, false, ClusterIndex);
				}

				if (bEnableVisualLog && bVLogFailedAttempts)
				{
					UE_VLOG_LOCATION(this, LogNeonAIDelivery, Error, CandidateLocation, 5.0f, FColor::Purple,
						TEXT("Cluster Point Nav Projection Failed"));
				}
			}
		}
		
		// 如果这个点位生成失败，继续尝试下一个点位
		if (!bPointGenerated)
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Verbose, TEXT("Failed to generate point %d for cluster %d at %s"), 
				PointIndex, ClusterIndex, *CenterPoint.ToString());
			if (bAddCenterPointToClusterWhenPointGenerateFail)
			{
				// 设置payload数据
				FInstancedStruct PayloadStruct(FNeonAIDeliveryClusterNavigablePointTransformPayLoad::StaticStruct());
				FNeonAIDeliveryClusterNavigablePointTransformPayLoad& Payload = PayloadStruct.GetMutable<FNeonAIDeliveryClusterNavigablePointTransformPayLoad>();
				Payload.SetTransform(FTransform(CenterPoint));
				Payload.ClusterIndex = ClusterIndex;
				Payload.ClusterCenter = CenterPoint;
				Payload.SetType(Param.AgentParams[AgentIndex].Type);
				ResultFunc(PayloadStruct);
				GeneratedPoints.Add(CenterPoint);
				SuccessfulGenerations++;

				GetNextAgentTypeAndAdvance(Param, AgentIndex, AgentAlreadyGenerated, Payload.Type);

				// Debug绘制成功的集群点
				if (bEnableDebugDraw && bDrawSuccessfulClusterPoints)
				{
					DrawDebugClusterPointCandidate(World, CenterPoint, true, ClusterIndex);
				}

				if (bEnableVisualLog && bVLogClusterPoints)
				{
					UE_VLOG_LOCATION(this, LogNeonAIDelivery, Warning, CenterPoint, 15.0f, FColor::Green,
						TEXT("Cluster %d Point %d, Generated Failed Fallback to CenterPoint"), ClusterIndex, SuccessfulGenerations);
				}
			}
		}
	}
	
	if (PointGenLogLevel >= 1)
	{
		const double DurationMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
		NEON_UE_LOG(this, LogNeonAIDelivery, Log,
			TEXT("ClusterPointGen Summary: Cluster(%d) Requested(%d) Generated(%d) DurationMs(%.2f) UsedBatch(%s) BatchPolyCandidates(%d) BatchAttempts(%d) BatchAccepted(%d)"),
			ClusterIndex, RequestPointNum, SuccessfulGenerations, DurationMs,
			bAttemptedBatchPath ? TEXT("true") : TEXT("false"),
			BatchStats.PolyCandidates, BatchStats.Attempts, BatchStats.Accepted);
		if (PointGenLogLevel >= 2)
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Verbose,
				TEXT("ClusterPointGen RejectStats: Region(%d) Radius(%d) Spacing(%d) Reachability(%d) Predicate(%d) DelegateReject(%d) CenterFallback(%d)"),
				BatchStats.RejectByRegion, BatchStats.RejectByRadius, BatchStats.RejectBySpacing, BatchStats.RejectByReachability, BatchStats.RejectByPredicate,
				DelegateRejectCount, BatchFallbackCenterCount);
		}
	}
	
	return SuccessfulGenerations >= RequestPointNum;
}

bool UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::GetNextAgentTypeAndAdvance(
	const FNeonAITransformGeneratorParam& Param, int32& InOutAgentIndex, int32& InOutAgentGenerated,
	FGameplayTag& OutType)
{
	if (InOutAgentIndex >= Param.AgentParams.Num()) return false;
    
	OutType = Param.AgentParams[InOutAgentIndex].Type;
    
	if (++InOutAgentGenerated >= Param.AgentParams[InOutAgentIndex].RequestNum)
	{
		InOutAgentIndex++;
		InOutAgentGenerated = 0;
	}
    
	return true;
}

void UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::HandleGenerationFallback(const FVector& CenterPoint,
	int32 ClusterIndex, const FNeonAITransformGeneratorParam& Param, int32& AgentIndex, int32& AgentAlreadyGenerated,
	const FNeonAIDeliveryTransformPayloadProcessDelegate& ResultFunc)
{
	// TODO
}

bool UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::IsGroundMaterialValid(const UWorld* World, const FVector& Location) const
{
	if (!bEnableGroundMaterialFiltering || AllowedGroundMaterials.IsEmpty())
	{
		return true;
	}
	
	// 执行向下的射线检测
	const FVector TraceStart = Location + FVector(0.0f, 0.0f, 50.0f);
	const FVector TraceEnd = Location - FVector(0.0f, 0.0f, GroundTraceDistance);
	
	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.bTraceComplex = false;
	QueryParams.bReturnPhysicalMaterial = true;
	
	const bool bHit = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, GroundTraceChannel, QueryParams);
	
	if (bHit && HitResult.PhysMaterial.IsValid())
	{
		UPhysicalMaterial* HitMaterial = HitResult.PhysMaterial.Get();
		for (const TObjectPtr<UPhysicalMaterial>& AllowedMaterial : AllowedGroundMaterials)
		{
			if (AllowedMaterial.Get() == HitMaterial)
			{
				return true;
			}
		}
		return false; // 检测到地面材质但不在允许列表中
	}
	
	// 没有检测到地面或没有物理材质，根据配置决定是否允许
	return false;
}

bool UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::IsNavigationConnected(UWorld* World,
	ANavigationData* NavData, const FVector& StartLocation, const FVector& TargetLocation) const
{
	if (!bCheckNavigationConnectivity)
	{
		return true;
	}
	
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);
	if (!NavSys || !NavData)
	{
		return false;
	}
	
	// 查找从起始位置到目标位置的导航路径
	FVector HitLocation = FAISystem::InvalidLocation;
	bool bHit = NavData->Raycast(StartLocation, TargetLocation, HitLocation, nullptr);
	
	return !bHit;
}

// Debug绘制函数实现
void UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::DrawDebugRingBoundaries(const UWorld* World, const FVector& Center, const float MinRadius, const float MaxRadius) const
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!World) return;
	
	// 绘制内圆环边界 (蓝色)
	DrawDebugCircle(World, Center, MinRadius, 32, FColor::Blue, false, DebugDrawDuration, 0, 3.0f, FVector(1,0,0), FVector(0,1,0));
	
	// 绘制外圆环边界 (青色)
	DrawDebugCircle(World, Center, MaxRadius, 64, FColor::Cyan, false, DebugDrawDuration, 0, 3.0f, FVector(1,0,0), FVector(0,1,0));
#endif
}

void UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::DrawDebugClusterBoundary(const UWorld* World, const FVector& ClusterCenter) const
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!World) return;
	
	// 绘制集群边界圆 (黄色)
	DrawDebugCircle(World, ClusterCenter, ClusterRadius, 16, FColor::Yellow, false, DebugDrawDuration, 0, 2.0f, FVector(1,0,0), FVector(0,1,0));
#endif
}

void UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::DrawDebugCenterPointCandidate(const UWorld* World, const FVector& Location, bool bSuccessful) const
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!World) return;
	
	if (bSuccessful)
	{
		// 成功的中心点 (绿色大胶囊)
		DrawDebugCapsule(World, Location, 90.0f, 30.0f, FQuat::Identity, FColor::Green, false, DebugDrawDuration, 0, 3.0f);
	}
	else
	{
		// 失败的中心点候选 (红色小胶囊)
		DrawDebugCapsule(World, Location, 60.0f, 15.0f, FQuat::Identity, FColor::Red, false, DebugDrawDuration * 0.5f, 0, 1.5f);
	}
#endif
}

void UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::DrawDebugClusterPointCandidate(const UWorld* World, const FVector& Location, bool bSuccessful, int32 ClusterIndex) const
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!World) return;
	
	if (bSuccessful)
	{
		// 成功的集群点 (绿色小胶囊)
		DrawDebugCapsule(World, Location, 50.0f, 20.0f, FQuat::Identity, FColor::Green, false, DebugDrawDuration, 0, 2.0f);
		
		// 显示集群索引
		DrawDebugString(World, Location + FVector(0, 0, 100), FString::Printf(TEXT("C%d"), ClusterIndex), 
			nullptr, FColor::White, DebugDrawDuration, false, 1.2f);
	}
	else
	{
		// 失败的集群点候选 (橙色小球)
		DrawDebugSphere(World, Location, 25.0f, 8, FColor::Orange, false, DebugDrawDuration * 0.3f, 0, 1.0f);
	}
#endif
}

void UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::DrawDebugGroundTrace(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation, bool bHit, const FVector& HitLocation) const
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!World) return;
	
	if (bHit)
	{
		// 成功的地面检测 (绿色线条)
		DrawDebugLine(World, StartLocation, HitLocation, FColor::Green, false, DebugDrawDuration * 0.5f, 0, 2.0f);
		DrawDebugSphere(World, HitLocation, 15.0f, 8, FColor::Green, false, DebugDrawDuration * 0.5f, 0, 1.0f);
	}
	else
	{
		// 失败的地面检测 (红色线条)
		DrawDebugLine(World, StartLocation, EndLocation, FColor::Red, false, DebugDrawDuration * 0.5f, 0, 2.0f);
	}
#endif
}

void UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::DrawDebugConnectivityTest(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation, bool bConnected) const
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!World) return;
	
	if (bConnected)
	{
		// 连通的路径 (绿色箭头)
		DrawDebugDirectionalArrow(World, StartLocation, EndLocation, 50.0f, FColor::Green, false, DebugDrawDuration * 0.7f, 0, 3.0f);
	}
	else
	{
		// 不连通的路径 (红色虚线)
		const int32 NumSegments = 10;
		const FVector Direction = (EndLocation - StartLocation) / NumSegments;
		for (int32 i = 0; i < NumSegments; i += 2)
		{
			const FVector SegmentStart = StartLocation + Direction * i;
			const FVector SegmentEnd = StartLocation + Direction * (i + 1);
			DrawDebugLine(World, SegmentStart, SegmentEnd, FColor::Red, false, DebugDrawDuration * 0.7f, 0, 2.0f);
		}
	}
#endif
}

void UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint::Reset()
{
	Super::Reset();
	CachedClusterCenters.Reset();
} 
