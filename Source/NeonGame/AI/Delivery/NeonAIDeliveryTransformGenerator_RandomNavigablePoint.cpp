#include "NeonAIDeliveryTransformGenerator_RandomNavigablePoint.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "AI/Navigation/NeonRecastNavMesh.h"
#include "StructUtils/InstancedStruct.h"
#include "AI/NeonAILog.h"
#include "HAL/IConsoleManager.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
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

void UNeonAIDeliveryTransformGenerator_RandomNavigablePoint::GenerateTransform(UWorld* World,
                                                                               const FNeonAITransformGeneratorParam& Param, const FNeonAIDeliveryTransformPayloadProcessDelegate& ResultFunc) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.Delivery.PointGen.Random.GenerateTransform"));
	QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIDelivery_PointGen_Random_GenerateTransform);
	const double StartSeconds = FPlatformTime::Seconds();
	const int32 PointGenLogLevel = UE::NeonAI::Delivery::GetPointGenLogLevel();

	const FVector Origin = Param.Center;
	if (!ensure(FAISystem::IsValidLocation(Origin)) || !World)
	{
		return;
	}
	
	// 获取导航系统
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);
	if (!NavSys)
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT("UNeonAIDeliveryTransformGenerator_RandomNavigablePoint: Navigation system not found"));
		return;
	}

	ANavigationData* DefaultNavData = NavSys->GetDefaultNavDataInstance();
	if (!DefaultNavData)
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT("UNeonAIDeliveryTransformGenerator_RandomNavigablePoint: Main navigation data not found"));
		return;
	}

	const int32 RequestPointNum = FMath::Max(0, Param.GetAgentsNum());
	const int32 LegacyRequestPointNum = FMath::Min(RequestPointNum, MaxGenerationAttempts);
	if (RequestPointNum <= 0)
	{
		if (PointGenLogLevel >= 1)
		{
			const double DurationMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
			NEON_UE_LOG(this, LogNeonAIDelivery, Log,
				TEXT("RandomPointGen Summary: Center(%s) Requested(0) Generated(0) DurationMs(%.2f) UsedBatch(false)"),
				*Param.Center.ToCompactString(), DurationMs);
		}
		return;
	}

	const double MinRadiusSq = FMath::Square(Param.MinRadius);  
	const double MaxRadiusSq = FMath::Square(Param.MaxRadius);
	
	// 存储已生成的位置，用于检查最小间距
	TArray<FVector> GeneratedLocations;
	int32 SuccessfulGenerations = 0;
	int32 AgentIndex = 0;
	int32 AgentAlreadyGenerated = 0;
	FNeonNavPointSamplingStats BatchStats;
	int32 DelegateRejectCount = 0;
	bool bAttemptedBatchPath = false;

	const auto TryConsumeCandidate = [this, &Param, &ResultFunc, &GeneratedLocations, &SuccessfulGenerations, Origin, PointGenLogLevel, &DelegateRejectCount]
		(const FVector& CandidateLocation, ANavigationData* NavData, const FGameplayTag& AgentType, const bool bNeedReachabilityCheck) -> bool
	{
		if (!FAISystem::IsValidLocation(CandidateLocation))
		{
			return false;
		}

		const float DistToCenter = FVector::Dist2D(CandidateLocation, Origin);
		if (DistToCenter < Param.MinRadius || DistToCenter > Param.MaxRadius)
		{
			if (PointGenLogLevel >= 2)
			{
				NEON_UE_LOG(this, LogNeonAIDelivery, Verbose, TEXT("Candidate location %s is out of radius range. Radius: %.2f Range: %.2f - %.2f"),
					*CandidateLocation.ToCompactString(), DistToCenter, Param.MinRadius, Param.MaxRadius);
			}
			return false;
		}

		if (bCheckPointSpace && MinPointSpacing > 0.f)
		{
			for (const FVector& ExistingLocation : GeneratedLocations)
			{
				if (FVector::Dist(CandidateLocation, ExistingLocation) < MinPointSpacing)
				{
					if (PointGenLogLevel >= 2)
					{
						NEON_UE_LOG(this, LogNeonAIDelivery, Verbose, TEXT("Candidate location %s is too close to existing location. Spacing: %.2f"),
							*CandidateLocation.ToCompactString(), MinPointSpacing);
					}
					return false;
				}
			}
		}

		if (bNeedReachabilityCheck && bCheckPointReachability)
		{
			FVector HitLocation;
			if (NavData && NavData->Raycast(Param.Center, CandidateLocation, HitLocation, nullptr))
			{
				if (PointGenLogLevel >= 2)
				{
					NEON_UE_LOG(this, LogNeonAIDelivery, Verbose, TEXT("Candidate location %s is not reachable. Hit Location: %s"),
						*CandidateLocation.ToCompactString(), *HitLocation.ToCompactString());
				}
				return false;
			}
		}

		const FTransform GeneratedTransform(FRotator::ZeroRotator, CandidateLocation);
		FInstancedStruct PayloadStruct(FNeonAIDeliveryRandomNavigablePointTransformPayLoad::StaticStruct());
		bool bShouldProcess = true;
		if (Param.PreTransformProcessDelegate.IsBound())
		{
			bShouldProcess = Param.PreTransformProcessDelegate.Execute(PayloadStruct);
		}
		if (!bShouldProcess)
		{
			++DelegateRejectCount;
			return false;
		}

		FNeonAIDeliveryRandomNavigablePointTransformPayLoad& Payload = PayloadStruct.GetMutable<FNeonAIDeliveryRandomNavigablePointTransformPayLoad>();
		Payload.SetTransform(GeneratedTransform);
		Payload.SetType(AgentType);

		if (Param.PostTransformProcessDelegate.IsBound())
		{
			bShouldProcess = Param.PostTransformProcessDelegate.Execute(PayloadStruct);
		}
		if (!bShouldProcess)
		{
			++DelegateRejectCount;
			return false;
		}

		ResultFunc(PayloadStruct);
		GeneratedLocations.Add(CandidateLocation);
		SuccessfulGenerations++;
		return true;
	};

	// ---------------- Poly Sampling Path ----------------
	if (bUseBatchPolySampling)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.Delivery.PointGen.Random.BatchPath"));
		QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIDelivery_PointGen_Random_BatchPath);
		bAttemptedBatchPath = true;

		TArray<FVector> PendingGeneratedLocations = GeneratedLocations;
		TArray<FInstancedStruct> PendingPayloads;
		PendingPayloads.Reserve(RequestPointNum);

		const auto TryCollectBatchCandidate = [this, &Param, Origin, &DelegateRejectCount]
			(const FVector& CandidateLocation, const FGameplayTag& AgentType, TArray<FVector>& InOutPendingLocations, TArray<FInstancedStruct>& OutPendingPayloads) -> bool
		{
			if (!FAISystem::IsValidLocation(CandidateLocation))
			{
				return false;
			}

			const float DistToCenter = FVector::Dist2D(CandidateLocation, Origin);
			if (DistToCenter < Param.MinRadius || DistToCenter > Param.MaxRadius)
			{
				return false;
			}

			if (bCheckPointSpace && BatchMinPointSpacing > 0.f)
			{
				for (const FVector& ExistingLocation : InOutPendingLocations)
				{
					if (FVector::Dist(CandidateLocation, ExistingLocation) < BatchMinPointSpacing)
					{
						return false;
					}
				}
			}

			const FTransform GeneratedTransform(FRotator::ZeroRotator, CandidateLocation);
			FInstancedStruct PayloadStruct(FNeonAIDeliveryRandomNavigablePointTransformPayLoad::StaticStruct());
			bool bShouldProcess = true;
			if (Param.PreTransformProcessDelegate.IsBound())
			{
				bShouldProcess = Param.PreTransformProcessDelegate.Execute(PayloadStruct);
			}
			if (!bShouldProcess)
			{
				++DelegateRejectCount;
				return false;
			}

			FNeonAIDeliveryRandomNavigablePointTransformPayLoad& Payload = PayloadStruct.GetMutable<FNeonAIDeliveryRandomNavigablePointTransformPayLoad>();
			Payload.SetTransform(GeneratedTransform);
			Payload.SetType(AgentType);
			if (Param.PostTransformProcessDelegate.IsBound())
			{
				bShouldProcess = Param.PostTransformProcessDelegate.Execute(PayloadStruct);
			}
			if (!bShouldProcess)
			{
				++DelegateRejectCount;
				return false;
			}

			InOutPendingLocations.Add(CandidateLocation);
			OutPendingPayloads.Add(PayloadStruct);
			return true;
		};

		bool bBatchFailed = false;
		int32 RemainingRequest = RequestPointNum;
		for (int32 SlotAgentIndex = 0; SlotAgentIndex < Param.AgentParams.Num() && RemainingRequest > 0; ++SlotAgentIndex)
		{
			const auto& AgentParam = Param.AgentParams[SlotAgentIndex];
			if (AgentParam.RequestNum <= 0)
			{
				NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT(" Agent type %s request num is %d, skip"),
					*AgentParam.Type.ToString(), AgentParam.RequestNum);
				continue;
			}

			const int32 CurrentAgentRequest = FMath::Min(RemainingRequest, AgentParam.RequestNum);
			ANavigationData* NavData = AgentParam.GetNavData(World);
			if (!NavData)
			{
				NavData = DefaultNavData;
			}

			const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NavData);
			if (!NeonNavMesh)
			{
				bBatchFailed = true;
				break;
			}

			FNeonNavPointSamplingParams SamplingParams;
			SamplingParams.Origin = Origin;
			SamplingParams.MinRadius = Param.MinRadius;
			SamplingParams.MaxRadius = Param.MaxRadius;
			SamplingParams.TargetCount = CurrentAgentRequest + FMath::Min(CurrentAgentRequest, 4);
			SamplingParams.MinSpacing = (bCheckPointSpace && BatchMinPointSpacing > 0.f) ? BatchMinPointSpacing : 0.f;
			SamplingParams.MaxSampleAttempts = UE::NeonAI::Delivery::ResolveBatchSampleAttempts(
				BatchMaxSampleAttempts, SamplingParams.TargetCount);
			SamplingParams.MaxPolyCandidateCount = BatchMaxPolyCandidateCount;
			SamplingParams.bRequireReachableFromOrigin = bCheckPointReachability;
			SamplingParams.Filter = nullptr;
			SamplingParams.Querier = this;
			SamplingParams.bFilterByMainRegion = bFilterByMainRegion;
			SamplingParams.bAllowTempRegion = bAllowTempRegion;

			TArray<FNavLocation> SampledLocations;
			FNeonNavPointSamplingStats GroupStats;
			NeonNavMesh->SamplePoints(SamplingParams, SampledLocations, &PendingGeneratedLocations, nullptr, &GroupStats);
			BatchStats.Append(GroupStats);

			int32 AcceptedInGroup = 0;
			for (const FNavLocation& SampledLocation : SampledLocations)
			{
				if (AcceptedInGroup >= CurrentAgentRequest)
				{
					break;
				}

				if (TryCollectBatchCandidate(SampledLocation.Location, AgentParam.Type, PendingGeneratedLocations, PendingPayloads))
				{
					++AcceptedInGroup;
				}
			}

			if (AcceptedInGroup < CurrentAgentRequest)
			{
				bBatchFailed = true;
				break;
			}

			RemainingRequest -= AcceptedInGroup;
		}

		if (PendingPayloads.Num() > 0)
		{
			for (const FInstancedStruct& PendingPayload : PendingPayloads)
			{
				ResultFunc(PendingPayload);
			}
			GeneratedLocations = MoveTemp(PendingGeneratedLocations);
			SuccessfulGenerations = GeneratedLocations.Num();
		}

		if (PointGenLogLevel >= 1)
		{
			const double DurationMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
			NEON_UE_LOG(this, LogNeonAIDelivery, Log,
				TEXT("RandomPointGen Summary: Center(%s) Requested(%d) Generated(%d) DurationMs(%.2f) UsedBatch(true) FullyGenerated(%s) BatchPolyCandidates(%d) BatchAttempts(%d) BatchAccepted(%d)"),
				*Param.Center.ToCompactString(), RequestPointNum, SuccessfulGenerations, DurationMs,
				(SuccessfulGenerations >= RequestPointNum && !bBatchFailed) ? TEXT("true") : TEXT("false"),
				BatchStats.PolyCandidates, BatchStats.Attempts, BatchStats.Accepted);
			if (PointGenLogLevel >= 2)
			{
				NEON_UE_LOG(this, LogNeonAIDelivery, Verbose,
					TEXT("RandomPointGen RejectStats: Region(%d) Radius(%d) Spacing(%d) Reachability(%d) Predicate(%d) DelegateReject(%d)"),
					BatchStats.RejectByRegion, BatchStats.RejectByRadius, BatchStats.RejectBySpacing, BatchStats.RejectByReachability, BatchStats.RejectByPredicate, DelegateRejectCount);
			}
		}
		return;
	}

	// ---------------- Legacy Sampling Path ----------------
	// 使用混合策略：放射状采样 + 随机采样（Legacy）
	if (LegacyRequestPointNum < RequestPointNum && PointGenLogLevel >= 1)
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Warning,
			TEXT("RandomPointGen Legacy cap active: Requested(%d) LegacyMaxGenerationAttempts(%d) EffectiveRequest(%d)"),
			RequestPointNum, MaxGenerationAttempts, LegacyRequestPointNum);
	}
	for (int32 AttemptIndex = 0; AttemptIndex < MaxGenerationAttempts; ++AttemptIndex)
	{
		QUICK_SCOPE_CYCLE_COUNTER(STAT_NeonAIDelivery_PointGen_Random_LegacyAttempt);
		if (SuccessfulGenerations >= LegacyRequestPointNum)
		{
			break;
		}

		const bool bIsLastAttempt = (AttemptIndex == MaxGenerationAttempts - 1);
		if (AgentIndex >= Param.AgentParams.Num())
		{
			break;
		}

		if (Param.AgentParams[AgentIndex].RequestNum <= 0)
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT(" Agent type %s request num is %d, skip"),
				*Param.AgentParams[AgentIndex].Type.ToString(), Param.AgentParams[AgentIndex].RequestNum);
			AgentIndex++;
			continue;
		}

		ANavigationData* NavData = Param.AgentParams[AgentIndex].GetNavData(World);
		if (NavData == nullptr)
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT("UNeonAIDeliveryTransformGenerator_RandomNavigablePoint: No navigation data found for agent type %s"),
				*Param.AgentParams[AgentIndex].Type.ToString());
			NavData = DefaultNavData;
		}

		FVector CandidateLocation = FAISystem::InvalidLocation;
		bool bNeedManualReachabilityCheck = false;

		if (!bUseManualSample)
		{
			FNavLocation NavLocation;
			if (bCheckPointReachability)
			{
				bool bSuccess = false;
				if (bFilterByMainRegion)
				{
					const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NavData);
					if (NeonNavMesh)
					{
						bSuccess = NeonNavMesh->GetRandomReachablePointInRadiusWithRegionFilter(
							Origin, Param.MaxRadius, NavLocation, nullptr, nullptr, bFilterByMainRegion, bAllowTempRegion);
					}
				}
				if (!bSuccess)
				{
					if (!bFilterByMainRegion || (bFallbackToDefaultProjectionOnLastAttempt && bIsLastAttempt))
					{
						bSuccess = NavSys->GetRandomReachablePointInRadius(Origin, Param.MaxRadius, NavLocation, NavData, nullptr);
					}
				}
				if (bSuccess)
				{
					CandidateLocation = NavLocation.Location;
				}
			}
			else
			{
				bool bSuccess = false;
				if (bFilterByMainRegion)
				{
					const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NavData);
					if (NeonNavMesh)
					{
						bSuccess = NeonNavMesh->GetRandomPointInNavigableRadiusWithRegionFilter(
							Origin, Param.MaxRadius, NavLocation, nullptr, nullptr, bFilterByMainRegion, bAllowTempRegion);
					}
				}
				if (!bSuccess)
				{
					if (!bFilterByMainRegion || (bFallbackToDefaultProjectionOnLastAttempt && bIsLastAttempt))
					{
						bSuccess = NavSys->GetRandomPointInNavigableRadius(Origin, Param.MaxRadius, NavLocation, NavData, nullptr);
					}
				}
				if (bSuccess)
				{
					CandidateLocation = NavLocation.Location;
				}
			}
		}
		else
		{
			if (AttemptIndex < MaxGenerationAttempts / 2)
			{
				const int32 RadialIndex = AttemptIndex % RadialSampleCount;
				const int32 RingIndex = AttemptIndex / RadialSampleCount;
				const float AngleStep = 360.0f / RadialSampleCount;
				const float Angle = FMath::DegreesToRadians(RadialIndex * AngleStep + FMath::RandRange(-15.0f, 15.0f));
				const float RingProgress = (RingIndex + 1) / FMath::Max(1.0f, FMath::CeilToFloat(MaxGenerationAttempts * 0.5f / RadialSampleCount));
				const float Radius = FMath::Lerp(Param.MinRadius, Param.MaxRadius, RingProgress);
				const FVector2D CirclePoint(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius);
				CandidateLocation = Origin + FVector(CirclePoint.X, CirclePoint.Y, 0.0f);
			}
			else
			{
				const float RandomAngle = FMath::RandRange(0.0f, 2.0f * PI);
				const float RandomRadius = FMath::Sqrt(FMath::RandRange(MinRadiusSq, MaxRadiusSq));
				const FVector2D RandomCirclePoint(FMath::Cos(RandomAngle) * RandomRadius, FMath::Sin(RandomAngle) * RandomRadius);
				CandidateLocation = Origin + FVector(RandomCirclePoint.X, RandomCirclePoint.Y, 0.0f);
			}

			FNavLocation NavLocation;
			const FVector NavExtent = NavData->GetDefaultQueryExtent();
			bool bProjected = false;
			if (bFilterByMainRegion)
			{
				const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NavData);
				if (NeonNavMesh)
				{
					bProjected = NeonNavMesh->ProjectPointToNavMeshWithRegionFilter(
						CandidateLocation, NavLocation, NavExtent, nullptr, nullptr, bFilterByMainRegion, bAllowTempRegion);
				}
			}
			if (!bProjected)
			{
				if (!bFilterByMainRegion || (bFallbackToDefaultProjectionOnLastAttempt && bIsLastAttempt))
				{
					bProjected = NavData->ProjectPoint(CandidateLocation, NavLocation, NavExtent);
				}
			}
			if (bProjected)
			{
				CandidateLocation = NavLocation.Location;
				bNeedManualReachabilityCheck = true;
			}
			else
			{
				CandidateLocation = FAISystem::InvalidLocation;
			}
		}

		if (TryConsumeCandidate(CandidateLocation, NavData, Param.AgentParams[AgentIndex].Type, bNeedManualReachabilityCheck))
		{
			AgentAlreadyGenerated++;
			if (AgentAlreadyGenerated >= Param.AgentParams[AgentIndex].RequestNum)
			{
				AgentIndex++;
				AgentAlreadyGenerated = 0;
			}
		}
	}

	if (PointGenLogLevel >= 1)
	{
		const double DurationMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
		NEON_UE_LOG(this, LogNeonAIDelivery, Log,
			TEXT("RandomPointGen Summary: Center(%s) Requested(%d) LegacyEffectiveRequest(%d) Generated(%d) DurationMs(%.2f) UsedBatch(%s) BatchPolyCandidates(%d) BatchAttempts(%d) BatchAccepted(%d)"),
			*Param.Center.ToCompactString(), RequestPointNum, LegacyRequestPointNum, SuccessfulGenerations, DurationMs,
			bAttemptedBatchPath ? TEXT("true") : TEXT("false"),
			BatchStats.PolyCandidates, BatchStats.Attempts, BatchStats.Accepted);
		if (PointGenLogLevel >= 2)
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Verbose,
				TEXT("RandomPointGen RejectStats: Region(%d) Radius(%d) Spacing(%d) Reachability(%d) Predicate(%d) DelegateReject(%d)"),
				BatchStats.RejectByRegion, BatchStats.RejectByRadius, BatchStats.RejectBySpacing, BatchStats.RejectByReachability, BatchStats.RejectByPredicate, DelegateRejectCount);
		}
	}
}

void UNeonAIDeliveryTransformGenerator_RandomNavigablePoint::Reset()
{
	Super::Reset();
}
