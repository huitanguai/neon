#include "GameModes/RespawnPipeline/NeonRespawnPipeline.h"

#include "Algo/RandomShuffle.h"
#include "CollisionShape.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NavigationSystem.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"

#include "AbilitySystem/Abilities/Hero/Hero1004/NeonCommandCenter.h"
#include "AI/Volume/NeonAIVolume_BossArea.h"
#include "AI/Volume/NeonRestartSpawnVolume.h"
#include "Base/Character/NeonCharacterBase.h"
#include "GameModes/LyraGameMode.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonRespawnPipeline)

static bool NeonRespawn_LineTraceSingle(
	UWorld* World,
	FHitResult& OutHit,
	const FVector& Start,
	const FVector& End,
	ECollisionChannel Channel)
{
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams TraceParams;
	TraceParams.bTraceComplex = false;
	return World->LineTraceSingleByChannel(OutHit, Start, End, Channel, TraceParams);
}

static bool NeonRespawn_LineTraceMulti(
	UWorld* World,
	TArray<FHitResult>& OutHits,
	const FVector& Start,
	const FVector& End,
	TArray<TEnumAsByte<EObjectTypeQuery> > ObjectTypes)
{
	OutHits.Reset();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams TraceParams;
	TraceParams.bTraceComplex = false;
	// 多重射线检测
	EDrawDebugTrace::Type DrawType = EDrawDebugTrace::ForDuration;
	// EDrawDebugTrace::Type DrawType = EDrawDebugTrace::None;
	// TArray<AActor*> InActorsToIgnore{ Character };
	TArray<AActor*> InActorsToIgnore{};
	return UKismetSystemLibrary::LineTraceMultiForObjects(
		World,
		Start,
		End,
		ObjectTypes,
		true,
		InActorsToIgnore,
		DrawType,
		OutHits,
		true,
		FLinearColor::Red, FLinearColor::Green, 10.f
	);

}

static bool NeonRespawn_SelectBestVerticalGroundHit(
	const FNeonRespawnPipelineContext& Context,
	const TArray<FHitResult>& Hits,
	bool bPreferBelowOrigin,
	FVector2D PreferZTolerance,
	FHitResult& OutHit)
{
	if (Hits.IsEmpty())
	{
		return false;
	}

	if (!bPreferBelowOrigin)
	{
		OutHit = Hits[0];
		return true;
	}

	const float ZTop = Context.OriginPoint.Z + FMath::Max(0.f, PreferZTolerance.X);
	const float ZDown = Context.OriginPoint.Z + FMath::Min(0.f, PreferZTolerance.Y);
for (const FHitResult& Hit : Hits)
	{
		if (ZDown <= Hit.Location.Z && Hit.Location.Z <= ZTop)
		{
			OutHit = Hit;
			return true;
		}
	}

	// 如果全都在 Origin 上方（例如 Origin 在地下/洞里但上方可见屋顶），回退到第一命中
	
	OutHit = Hits[0];
	return true;
}

static bool NeonRespawn_PerformLinearRayTrace(UWorld* World, const FVector& Start, const FVector& Direction, float TraceLength, ECollisionChannel Channel)
{
	FHitResult Hit;
	return NeonRespawn_LineTraceSingle(World, Hit, Start, Start + Direction * TraceLength, Channel);
}

bool UNeonRespawnTypeCondition_OriginInBossArea::IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const
{
	if (!Context.World || !Context.GameMode)
	{
		return false;
	}

	const EObjectTypeQuery ObjType = UEngineTypes::ConvertToObjectType(ECC_WorldDynamic);
	TArray<AActor*> Overlaps;
	UKismetSystemLibrary::CapsuleOverlapActors(Context.GameMode, Context.OriginPoint, Context.CapsuleRadius, Context.CapsuleHalfHeight,
		{ ObjType }, ANeonAIVolume_BossArea::StaticClass(), {}, Overlaps);
	return Overlaps.Num() > 0;
}

bool UNeonRespawnTypeCondition_OriginInRestartSpawnVolume::IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const
{
	if (!Context.World || !Context.GameMode)
	{
		return false;
	}

	const EObjectTypeQuery ObjType = UEngineTypes::ConvertToObjectType(ECC_WorldDynamic);
	TArray<AActor*> Overlaps;
	UKismetSystemLibrary::CapsuleOverlapActors(Context.GameMode, Context.OriginPoint, Context.CapsuleRadius, Context.CapsuleHalfHeight,
		{ ObjType }, ANeonRestartSpawnVolume::StaticClass(), {}, Overlaps);
	return Overlaps.Num() > 0;
}

bool UNeonRespawnTypeCondition_StartSpotIsTeammate::IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const
{
	return IsValid(Context.StartSpot) && Context.StartSpot->IsA<ANeonCharacterBase>();
}

bool UNeonRespawnTypeCondition_StartSpotIsCommandCenter::IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const
{
	return IsValid(Context.StartSpot) && Context.StartSpot->IsA<ANeonCommandCenter>();
}

bool UNeonRespawnTypeCondition_StartSpotCharacterHasASCWithAnyTags::IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const
{
	if (!IsValid(Context.StartSpot))
	{
		return false;
	}

	ACharacter* Character = Cast<ACharacter>(Context.StartSpot);
	if (!IsValid(Character))
	{
		return false;
	}

	UAbilitySystemComponent* ASC = nullptr;
	if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Character))
	{
		ASC = AbilityInterface->GetAbilitySystemComponent();
	}
	if (!ASC)
	{
		ASC = Character->FindComponentByClass<UAbilitySystemComponent>();
	}
	if (!ASC)
	{
		return false;
	}

	if (MatchAnyTags.IsEmpty())
	{
		return false;
	}

	return ASC->HasAnyMatchingGameplayTags(MatchAnyTags);
}

bool UNeonRespawnTypeCondition_DeathReason::IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const
{
	if (!Context.PlayerRespawnComponent)
	{
		return false;
	}

	const FNeonRespawnRuntimeParams RuntimeParams = Context.PlayerRespawnComponent->GetRespawnRuntimeParams();
	if (AllowedReasons.Num() <= 0)
	{
		return RuntimeParams.DeathReason != EDeathReason::None;
	}
	return AllowedReasons.Contains(RuntimeParams.DeathReason);
}

bool UNeonRespawnTypeCondition_OriginInBox::IsMatch_Implementation(const FNeonRespawnPipelineContext& Context) const
{
	const FVector Ext = BoxExtent.GetAbs();
	const FVector Min = BoxCenter - Ext;
	const FVector Max = BoxCenter + Ext;
	return Context.OriginPoint.X >= Min.X && Context.OriginPoint.X <= Max.X
		&& Context.OriginPoint.Y >= Min.Y && Context.OriginPoint.Y <= Max.Y
		&& Context.OriginPoint.Z >= Min.Z && Context.OriginPoint.Z <= Max.Z;
}

void UNeonRespawnPointFinder_BossAreaRandomPoint::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	if (!Context.World || !Context.GameMode)
	{
		return;
	}

	const EObjectTypeQuery ObjType = UEngineTypes::ConvertToObjectType(ECC_WorldDynamic);
	TArray<AActor*> Overlaps;
	UKismetSystemLibrary::CapsuleOverlapActors(Context.GameMode, Context.OriginPoint, Context.CapsuleRadius, Context.CapsuleHalfHeight,
		{ ObjType }, ANeonAIVolume_BossArea::StaticClass(), {}, Overlaps);

	int32 Generated = 0;
	for (AActor* A : Overlaps)
	{
		if (Generated >= FMath::Max(1, MaxPointsToGenerate))
		{
			break;
		}
		ANeonAIVolume_BossArea* BossArea = Cast<ANeonAIVolume_BossArea>(A);
		if (!BossArea)
		{
			continue;
		}

		FVector RandPoint;
		if (BossArea->GetRandomPointInVolumeByLocation(RandPoint, Context.OriginPoint, Context.CapsuleRadius, Context.CapsuleHalfHeight))
		{
			FHitResult HR;
			HR.Location = RandPoint;
			HR.Normal = FVector::UpVector;
			OutCandidates.Add(HR);
			++Generated;
		}
	}
}

void UNeonRespawnPointFinder_RestartSpawnVolumePoint::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	if (!Context.World || !Context.GameMode)
	{
		return;
	}

	const EObjectTypeQuery ObjType = UEngineTypes::ConvertToObjectType(ECC_WorldDynamic);
	TArray<AActor*> Overlaps;
	UKismetSystemLibrary::CapsuleOverlapActors(Context.GameMode, Context.OriginPoint, Context.CapsuleRadius, Context.CapsuleHalfHeight,
		{ ObjType }, ANeonRestartSpawnVolume::StaticClass(), {}, Overlaps);

	for (AActor* A : Overlaps)
	{
		ANeonRestartSpawnVolume* Vol = Cast<ANeonRestartSpawnVolume>(A);
		if (!Vol)
		{
			continue;
		}

		FTransform SpawnTransform;
		if (Vol->GetSpawnLocation(SpawnTransform))
		{
			FHitResult HR;
			HR.Location = SpawnTransform.GetLocation();
			HR.Normal = FVector::UpVector;
			OutCandidates.Add(HR);
			return;
		}
	}
}

void UNeonRespawnPointFinder_RuntimeBoundaryLocation::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	if (!Context.PlayerRespawnComponent)
	{
		return;
	}

	const FNeonRespawnRuntimeParams RuntimeParams = Context.PlayerRespawnComponent->GetRespawnRuntimeParams();
	if (bIgnoreIfNearlyZero && RuntimeParams.BoundaryLocation.IsNearlyZero())
	{
		return;
	}

	FHitResult HR;
	HR.Location = RuntimeParams.BoundaryLocation;
	HR.Normal = FVector::UpVector;
	OutCandidates.Add(HR);
}

void UNeonRespawnPointFinder_RandomGroundNearPoint::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	if (!Context.World)
	{
		return;
	}

	FVector GroundLocation = FVector::ZeroVector;
	if (UNeonBlueprintFunctionLibrary::FindRandomGroundLocationNearPoint(Context.World, Context.StartSpot, Context.OriginPoint, SearchRadius, SearchAttempts, GroundLocation))
	{
		FHitResult HR;
		HR.Location = GroundLocation;
		HR.Normal = FVector::UpVector;
		OutCandidates.Add(HR);
	}
}

void UNeonRespawnPointFinder_DirectionalStepSearch::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	if (!Context.World)
	{
		return;
	}

	const int32 Directions = FMath::Max(1, Context.Params.Directions);
	TArray<float> DirAngles;
	DirAngles.Reserve(Directions);
	for (int32 Index = 0; Index < Directions; ++Index)
	{
		DirAngles.Add(Index * (360.0f / Directions));
	}

	for (int32 DirIndex = 0; DirIndex < Directions; ++DirIndex)
	{
		FVector LastValidPoint = Context.OriginPoint;
		const FVector DirectionVec = FRotator(0, DirAngles[DirIndex], 0).Vector();
		for (int32 Step = 0; Step < Context.Params.MaxSteps; ++Step)
		{
			const float CurrentRadius = Context.Params.InitialStep + Step * Context.Params.FurtherSteps;
			const FVector TraceEnd = Context.OriginPoint + DirectionVec * CurrentRadius;

			FHitResult GroundHit;
			const FVector Offset(0, 0, Context.Params.MaxHeightDelta);
			if (NeonRespawn_LineTraceSingle(Context.World, GroundHit, TraceEnd + Offset, TraceEnd - Offset, GroundTraceChannel))
			{
				if (Step >= 1 && FMath::Abs(GroundHit.Location.Z - LastValidPoint.Z) > Context.Params.MaxStepHeightDelta)
				{
					break;
				}
				OutCandidates.Add(GroundHit);
				LastValidPoint = GroundHit.Location;
			}
			else
			{
				break;
			}
		}
	}

	if (bShuffleCandidates)
	{
		Algo::RandomShuffle(OutCandidates);
	}
}

void UNeonRespawnPointFinder_RandomGroundInBox::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	if (!Context.World)
	{
		return;
	}

	const FVector Ext = BoxExtent.GetAbs();
	const FVector Min = BoxCenter - Ext;
	const FVector Max = BoxCenter + Ext;

	for (int32 i = 0; i < FMath::Max(1, Attempts); ++i)
	{
		const float X = FMath::FRandRange(Min.X, Max.X);
		const float Y = FMath::FRandRange(Min.Y, Max.Y);
		const float ZTop = Max.Z;
		const float ZBottom = Min.Z;

		const FVector Start(X, Y, ZTop);
		const FVector End(X, Y, ZBottom);

		FHitResult Hit;
		if (NeonRespawn_LineTraceSingle(Context.World, Hit, Start, End, GroundTraceChannel))
		{
			OutCandidates.Add(Hit);
		}
	}
}

void UNeonRespawnPointFinder_NavReachableRandomInRadius::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	if (!Context.World)
	{
		return;
	}

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(Context.World);
	if (!NavSys)
	{
		return;
	}

	FVector QueryOrigin = Context.OriginPoint;
	if (bProjectOriginToNav)
	{
		FNavLocation Projected;
		if (NavSys->ProjectPointToNavigation(Context.OriginPoint, Projected, NavProjectExtent))
		{
			QueryOrigin = Projected.Location;
		}
	}

	const float Radius = FMath::Max(0.f, SearchRadius);
	const int32 TryCount = FMath::Max(1, Attempts);
	const int32 MaxOut = FMath::Max(1, MaxCandidates);

	for (int32 i = 0; i < TryCount && OutCandidates.Num() < MaxOut; ++i)
	{
		FNavLocation NavLoc;
		if (!NavSys->GetRandomReachablePointInRadius(QueryOrigin, Radius, NavLoc))
		{
			continue;
		}
		
		FHitResult HR;
		HR.Location = NavLoc.Location;
		HR.Normal = FVector::UpVector;
		OutCandidates.Add(HR);
	}
	// sort by distance to origin
	OutCandidates.Sort([&Context](const FHitResult& A, const FHitResult& B)
	{
		const float DistA = (A.Location - Context.OriginPoint).SizeSquared();
		const float DistB = (B.Location - Context.OriginPoint).SizeSquared();
		return DistA < DistB;
	});
}

void UNeonRespawnPointFinder_VerticalGroundAtOriginXY::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	if (!Context.World)
	{
		return;
	}

	const FVector BaseXY(Context.OriginPoint.X, Context.OriginPoint.Y, Context.OriginPoint.Z);
	const FVector Start = BaseXY + FVector(0, 0, FMath::Max(0.f, TraceUp));
	const FVector End = BaseXY - FVector(0, 0, FMath::Max(0.f, TraceDown));

	TArray<FHitResult> Hits;
	if (!NeonRespawn_LineTraceMulti(Context.World, Hits, Start, End, TraceObjectTypes))
	{
		return;
	}

	FHitResult Best;
	if (NeonRespawn_SelectBestVerticalGroundHit(Context, Hits, bPreferInTolerance, PreferZTolerance, Best))
	{
		OutCandidates.Add(Best);
	}
	// sort by distance to origin
	OutCandidates.Sort([&Context](const FHitResult& A, const FHitResult& B)
	{
		const float DistA = (A.Location - Context.OriginPoint).SizeSquared();
		const float DistB = (B.Location - Context.OriginPoint).SizeSquared();
		return DistA < DistB;
	});
}

void UNeonRespawnPointFinder_SpiralGroundSearchAroundOrigin::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	if (!Context.World)
	{
		return;
	}

	const float Radius = FMath::Max(0.f, SearchRadius);
	const int32 TryCount = FMath::Max(1, Attempts);
	const int32 MaxOut = FMath::Max(1, MaxCandidates);

	// Golden angle: ~137.5 deg
	constexpr float GoldenAngleRad = 2.39996322972865332f;

	for (int32 i = 0; i < TryCount && OutCandidates.Num() < MaxOut; ++i)
	{
		const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(TryCount);
		const float r = Radius * FMath::Sqrt(t);
		const float a = static_cast<float>(i) * GoldenAngleRad;

		const FVector Offset(FMath::Cos(a) * r, FMath::Sin(a) * r, 0.f);
		const FVector SampleXY = FVector(Context.OriginPoint.X, Context.OriginPoint.Y, Context.OriginPoint.Z) + Offset;

		const FVector Start = SampleXY + FVector(0, 0, FMath::Max(0.f, TraceUp));
		const FVector End = SampleXY - FVector(0, 0, FMath::Max(0.f, TraceDown));

		TArray<FHitResult> Hits;
		if (!NeonRespawn_LineTraceMulti(Context.World, Hits, Start, End, TraceObjectTypes))
		{
			continue;
		}  

		FHitResult Best;
		if (NeonRespawn_SelectBestVerticalGroundHit(Context, Hits, bPreferInTolerance, PreferZTolerance, Best))
		{
			OutCandidates.Add(Best);
		}
	}
	// sort by distance to origin
	OutCandidates.Sort([&Context](const FHitResult& A, const FHitResult& B)
	{
		const float DistA = (A.Location - Context.OriginPoint).SizeSquared();
		const float DistB = (B.Location - Context.OriginPoint).SizeSquared();
		return DistA < DistB;
	});
}

void UNeonRespawnPointFinder_UseOriginPoint::GetCandidates_Implementation(const FNeonRespawnPipelineContext& Context, TArray<FHitResult>& OutCandidates) const
{
	FHitResult HR;
	HR.Location = Context.OriginPoint;
	HR.Normal = FVector::UpVector;
	OutCandidates.Add(HR);
}

bool UNeonRespawnPointValidator_NonZero::IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const
{
	return !Candidate.Location.IsNearlyZero(NearlyZeroTolerance);
}

bool UNeonRespawnPointValidator_CapsuleSpaceAvailable::IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const
{
	if (!Context.GameMode)
	{
		return false;
	}

	const float CapsuleZOffset = bUseParamsCapsuleZOffset ? Context.Params.CapsuleZOffset : CapsuleZOffsetOverride;
	const FVector OverlapPoint = Candidate.Location + FVector(0, 0, Context.CapsuleHalfHeight + CapsuleZOffset);
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Context.CapsuleRadius, Context.CapsuleHalfHeight);
	const bool bOverlap = UNeonBlueprintFunctionLibrary::NeonOverlapAnyByWeaponTraceChannel(Context.GameMode, OverlapPoint, Shape, TArray<TWeakObjectPtr<const AActor>>());
	return !bOverlap;
}

bool UNeonRespawnPointValidator_GroundSlope::IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const
{
	if (Candidate.Normal.IsNormalized())
	{
		return Candidate.Normal.Z > MinNormalZ;
	}
	return true;
}

bool UNeonRespawnPointValidator_EnemyProximity::IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const
{
	if (!Context.GameMode)
	{
		return false;
	}

	if (bRespectParamsSwitch && !Context.Params.bDetectEnemy)
	{
		return true;
	}
	if (!Context.Params.bDetectEnemy)
	{
		return true;
	}

	TArray<FOverlapResult> OverlapResults;
	UNeonBlueprintFunctionLibrary::NeonOverlapMultiByObjectType(Context.GameMode, OverlapResults,
		Candidate.Location,
		FCollisionShape::MakeSphere(Context.Params.DetectRadius),
		TArray<TWeakObjectPtr<const AActor>>(),
		Context.Params.ObjectType);

	return OverlapResults.Num() <= Context.Params.MaxAllowEnemyNumbers;
}


bool UNeonRespawnPointValidator_LineOfSightToReference::IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const
{
	if (!Context.World)
	{
		return false;
	}

	FVector ReferencePoint = Context.OriginPoint;
	const bool bUseStartSpot = bUseStartSpotIfValid && IsValid(Context.StartSpot);
	if (bUseStartSpot)
	{
		ReferencePoint = Context.StartSpot->GetActorLocation();
	}

	if (bLimitDistance)
	{
		const float MaxDist = FMath::Max(0.f, MaxCheckDistance);
		if ((Candidate.Location - ReferencePoint).SizeSquared() > FMath::Square(MaxDist))
		{
			return true;
		}
	}

	const float CapsuleHalfHeight = FMath::Max(0.f, Context.CapsuleHalfHeight);
	const float CapsuleZOffset = Context.Params.CapsuleZOffset;

	// 若未配置高度比例，则默认用胶囊中点高度。
	TArray<float> DefaultRatios;
	const TArray<float>* RatiosPtr = &TraceHeightRatios;
	if (TraceHeightRatios.Num() <= 0)
	{
		DefaultRatios.Add(1.0f);
		RatiosPtr = &DefaultRatios;
	}

	for (float Ratio : *RatiosPtr)
	{
		Ratio = FMath::Clamp(Ratio, 0.f, 2.f);
		const float ProbeZ = Candidate.Location.Z + CapsuleZOffset + CapsuleHalfHeight * Ratio;

		FVector Start = Candidate.Location;
		Start.Z = ProbeZ;

		FVector End = ReferencePoint;
		// StartSpot 多为 ActorLocation（角色胶囊中心/建筑基点等），不强制对齐 Z；OriginPoint 则可对齐以提升鲁棒性。
		if (!bUseStartSpot && bFlattenOriginZToCandidateProbe)
		{
			End.Z = ProbeZ;
		}
		else
		{
			End.Z = End.Z + CapsuleZOffset;
		}

		FCollisionQueryParams TraceParams;
		TraceParams.bTraceComplex = false;
		if (IsValid(Context.StartSpot))
		{
			TraceParams.AddIgnoredActor(Context.StartSpot);
		}

		FHitResult Hit;
		const bool bBlocked = Context.World->LineTraceSingleByChannel(Hit, Start, End, TraceChannel, TraceParams);
		if (bBlocked)
		{
			return false;
		}
	}

	return true;
}

bool UNeonRespawnPointValidator_EnclosedSpace::IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const
{
	if (!Context.World)
	{
		return false;
	}

	if (bRespectParamsSwitch && !Context.Params.bCheckInEnclosedSpace)
	{
		return true;
	}
	if (!Context.Params.bCheckInEnclosedSpace)
	{
		return true;
	}
	if (Context.Params.VerticalTraceNumber <= 1)
	{
		return true;
	}

	const FVector NewRespawnLocation = Candidate.Location + FVector(0, 0, Context.Params.CapsuleZOffset);
	for (int32 i = 0; i < Context.Params.HorizontalTraceNumber; i++)
	{
		const float HorizontalAngle = 360.0f * i / Context.Params.HorizontalTraceNumber;
		for (int32 v = 0; v < Context.Params.VerticalTraceNumber; v++)
		{
			const float CurrentVerticalAngle = FMath::Lerp(Context.Params.MinVerticalAngle, Context.Params.MaxVerticalAngle,
				static_cast<float>(v) / (Context.Params.VerticalTraceNumber - 1));
			const FVector Direction = UKismetMathLibrary::GetForwardVector(FRotator(CurrentVerticalAngle, HorizontalAngle, 0));
			if (!NeonRespawn_PerformLinearRayTrace(Context.World, NewRespawnLocation, Direction, Context.Params.LineTraceLength, TraceChannel))
			{
				return false;
			}
		}
	}

	return true;
}

bool UNeonRespawnPointValidator_VerticalLineTrace::IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const
{
	if (!Context.World)
	{
		return false;
	}

	if (bRespectParamsSwitch && !Context.Params.bTraceVertical)
	{
		return true;
	}
	if (!Context.Params.bTraceVertical)
	{
		return true;
	}

	const FVector Base = Candidate.Location + FVector(0, 0, Context.Params.CapsuleZOffset);
	const bool bHitPositive = NeonRespawn_PerformLinearRayTrace(Context.World, Base, FVector(0, 0, 1), Context.Params.VerticalLineTraceLength, TraceChannel);

	if (Context.Params.bVerticalBidirectionalTrace)
	{
		const FVector Top = Candidate.Location + FVector(0, 0, Context.Params.VerticalLineTraceLength);
		const bool bHitNegative = NeonRespawn_PerformLinearRayTrace(Context.World, Top, FVector(0, 0, -1), Context.Params.VerticalLineTraceLength, TraceChannel);
		return !(bHitPositive || bHitNegative);
	}

	return !bHitPositive;
}

bool UNeonRespawnPointValidator_LineTraceForbiddenClass::IsValidCandidate_Implementation(const FNeonRespawnPipelineContext& Context, const FHitResult& Candidate) const
{
	if (!Context.World)
	{
		return false;
	}

	if (TraceObjectTypes.Num() <= 0)
	{
		return true;
	}

	const UObject* WorldContextObject = Context.GameMode ? static_cast<const UObject*>(Context.GameMode.Get()) : static_cast<const UObject*>(Context.World.Get());
	if (!WorldContextObject)
	{
		return false;
	}

	const FVector TraceStart = Candidate.Location + TraceStartOffset;
	const FVector TraceEnd = Candidate.Location + TraceEndOffset;

	TArray<AActor*> ActorsToIgnore;
	FHitResult Hit;
	const bool bHit = UKismetSystemLibrary::LineTraceSingleForObjects(
		WorldContextObject,
		TraceStart,
		TraceEnd,
		TraceObjectTypes,
		false,
		ActorsToIgnore,
		DrawDebugType,
		Hit,
		true,
		FLinearColor::Red,
		FLinearColor::Green,
		DrawTime);

	if (!bHit)
	{
		return true;
	}

	AActor* HitActor = Hit.GetActor();
	if (!HitActor && Hit.GetComponent())
	{
		HitActor = Hit.GetComponent()->GetOwner();
	}

	if (!IsValid(HitActor))
	{
		return false;
	}

	if (!ForbiddenClass)
	{
		return false;
	}

	return !HitActor->IsA(ForbiddenClass);
}