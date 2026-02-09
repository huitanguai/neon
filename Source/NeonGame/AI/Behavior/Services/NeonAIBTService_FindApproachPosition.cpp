#include "NeonAIBTService_FindApproachPosition.h"

#include "AIController.h"
#include "ConvexVolume.h"
#include "NavigationSystem.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/Actor/NeonAIActor.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Curves/CurveFloat.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "Tools/NeonLogSetting.h"
#include "VisualLogger/VisualLogger.h"

namespace
{
	float GetCurveValueOrDefault(const UCurveFloat* Curve, const FRuntimeFloatCurve& RuntimeCurve, float X, float DefaultValue)
	{
		if (Curve)
		{
			return Curve->GetFloatValue(X);
		}

		const FRichCurve* RichCurve = RuntimeCurve.GetRichCurveConst();
		if (RichCurve && RichCurve->GetNumKeys() > 0)
		{
			return RichCurve->Eval(X, DefaultValue);
		}

		return DefaultValue;
	}
}

UNeonAIBTService_FindApproachPosition::UNeonAIBTService_FindApproachPosition()
{
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	bNotifyTick = true;
	//bCreateNodeInstance = true;
	Interval = 0.1f;
	RandomDeviation = 0.f;
	
	TargetToAttack.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_FindApproachPosition, TargetToAttack), AActor::StaticClass());
	//TargetToAttack.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_FindApproachPosition, TargetToAttack));
	OutPosition.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_FindApproachPosition, OutPosition));
	MoveTime = 3.f;
	MoveDistance = 500.f;
	FindApproachPositionType = ENeonAIFindApproachPositionType::Lateral;
	//ZigZagMoveAngle = 30.f;
	TraceCollisionChannel = ECollisionChannel::ECC_Visibility;
	TooCloseDistance = 500.f;
	TooFarDistance = 2000.f;
	ZThreshold = 50.f;
	TrackRange = 100.f;
	AngleDeviation = 10.f;
	TargetFOV = 45.f;
	ForwardAngle = 5.f;
	DebugTime = 3.f;
	bCheckPositionNavigable = true;
	//bUseDefaultPositionWhenOutOfFrustum = false;
	bCheckTooClose = false;
	bCheckTooFar = false;
	bTrackGoal = false;
	bDebug = true;

	bPredictTargetLocation = true;
	MaxPredictTime = 1.f;
}

void UNeonAIBTService_FindApproachPosition::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		TargetToAttack.ResolveSelectedKey(*BBAsset);
		OutPosition.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTService_FindApproachPosition::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	CalcApproachPosition(OwnerComp, NodeMemory);
}

void UNeonAIBTService_FindApproachPosition::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// FNeonAIBTService_FindApproachPositionMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_FindApproachPositionMemory>(NodeMemory);
	// if (MyMemory)
	// {
	// 	MyMemory->Reset();
	// }
}

void UNeonAIBTService_FindApproachPosition::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	const UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent();
	const AActor* TargetActor = MyBlackboard ? Cast<AActor>(MyBlackboard->GetValueAsObject(TargetToAttack.SelectedKeyName)) : nullptr;
	const AAIController* MyController = OwnerComp.GetAIOwner();
	const APawn* MyPawn = MyController ? MyController->GetPawn() : nullptr;
	if (!MyBlackboard || !TargetActor || !MyController || !MyPawn)
	{
		return;
	}
	const float CurrentTimeStamp = GetWorld()->GetTimeSeconds();
	const FVector TargetLocation = TargetActor->GetActorLocation();
	const FVector MyLocation = MyPawn->GetActorLocation();
	const float Distance = FVector::Dist2D(MyLocation, TargetLocation);

	const FNeonAIBTService_FindApproachPositionMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_FindApproachPositionMemory>(NodeMemory);
	bool bCalcPosition = false;

	const float MoveTimeInterval = FMath::Max(GetCurveValueOrDefault(MoveTimeToDistanceCurve, MoveTimeToDistanceRuntimeCurve, Distance, MoveTime), 0.f);

	if (CurrentTimeStamp - MyMemory->StartTimeStamp > MoveTimeInterval)
	{
		bCalcPosition = true;
	}
	
	if (!bCalcPosition && bTrackGoal)
	{
		if (FVector::DistSquared2D(MyMemory->TargetActorLocation, TargetLocation) >= TrackRange * TrackRange)
		{
			bCalcPosition = true;
		}
	}

	if (!bCalcPosition && bFindNewLocationWhenReachedLastPoint)
	{
		const FVector LastLocation = OwnerComp.GetBlackboardComponent()->GetValueAsVector(OutPosition.SelectedKeyName);
		if (FAISystem::IsValidLocation(LastLocation))
		{
			const float CheckRange = AcceptableDistance + MyPawn->GetSimpleCollisionRadius();
			const float DistanceSquareToLastLocation = FVector::DistSquared2D(LastLocation, MyLocation);
			if (DistanceSquareToLastLocation < CheckRange * CheckRange)
			{
				bCalcPosition = true;
			}
		}
	}

#if ENABLE_VISUAL_LOG
	if (bDebug)
	{
		if (CurrentTimeStamp - MyMemory->StartTimeStamp > MoveTimeInterval)
		{
			UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("ApproachPosition Recalc: MoveTimeOver=%.2f"), MoveTimeInterval);
		}
		if (bTrackGoal && FVector::DistSquared2D(MyMemory->TargetActorLocation, TargetLocation) >= TrackRange * TrackRange)
		{
			UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("ApproachPosition Recalc: TargetMoveRange=%.2f"), TrackRange);
		}
		if (bFindNewLocationWhenReachedLastPoint)
		{
			const FVector LastLocation = OwnerComp.GetBlackboardComponent()->GetValueAsVector(OutPosition.SelectedKeyName);
			if (FAISystem::IsValidLocation(LastLocation))
			{
				UE_VLOG_ARROW(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, MyLocation, LastLocation, FColor::Purple, TEXT("CurrentMoveTarget"));
			}
		}
	}
#endif

	if (bCalcPosition)
	{
		CalcApproachPosition(OwnerComp, NodeMemory);
	}
}

uint16 UNeonAIBTService_FindApproachPosition::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTService_FindApproachPositionMemory);
}

void UNeonAIBTService_FindApproachPosition::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	FNeonAIBTService_FindApproachPositionMemory* Memory = InitializeNodeMemory<FNeonAIBTService_FindApproachPositionMemory>(NodeMemory, InitType);
	if (Memory && InitType == EBTMemoryInit::Initialize)
	{
		Memory->Reset();
	}
}

void UNeonAIBTService_FindApproachPosition::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTService_FindApproachPositionMemory>(NodeMemory, CleanupType);
}


FVector CalcLateralLateralDirection(const FVector& CurrentLocation, const FVector& TargetLocation, const FVector& TargetForward, float FOV, float ForwardAngle, const UObject* VisualLogOwner)
{
	FQuat RightQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(FOV));
	FVector RightBoundary = RightQuat.RotateVector(TargetForward).GetSafeNormal2D();
	FQuat LeftQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(-FOV));
	FVector LeftBoundary = LeftQuat.RotateVector(TargetForward).GetSafeNormal2D();

	const FVector ToTarget = CurrentLocation - TargetLocation;
	if (ToTarget.IsNearlyZero())
	{
		return FVector::ZeroVector;
	}

	const FVector ToTargetDir = ToTarget.GetSafeNormal2D();
	if (VisualLogOwner)
	{
		UE_VLOG_SEGMENT(VisualLogOwner, LogNeonAI, VeryVerbose, TargetLocation, TargetLocation + ToTargetDir * 1000.f, FColor::Blue, TEXT("ToTarget"));
		UE_VLOG_SEGMENT(VisualLogOwner, LogNeonAI, VeryVerbose, TargetLocation, TargetLocation + RightBoundary * 1000.f, FColor::Red, TEXT("RightBoundary"));
		UE_VLOG_SEGMENT(VisualLogOwner, LogNeonAI, VeryVerbose, TargetLocation, TargetLocation + LeftBoundary * 1000.f, FColor::Green, TEXT("LeftBoundary"));
	}
	const float CrossLeft = FVector::CrossProduct(ToTargetDir, LeftBoundary).Z;
	const float CrossRight = FVector::CrossProduct(ToTargetDir, RightBoundary).Z;
	if (CrossLeft <= 0 && CrossRight >= 0)
	{
		const FVector NormalLeft(LeftBoundary.Y, -LeftBoundary.X, 0.f);
		const FVector NormalRight(-RightBoundary.Y, RightBoundary.X, 0.f);

		const FVector LateralDir = (-CrossLeft < CrossRight) ? NormalLeft : NormalRight;
		const FVector ForwardDir = (CrossLeft < CrossRight) ? -LeftBoundary : -RightBoundary;
		const FVector Dir = (LateralDir + ForwardDir * FMath::Tan(FMath::DegreesToRadians(ForwardAngle)));
		if (VisualLogOwner)
		{
			UE_VLOG_SEGMENT(VisualLogOwner, LogNeonAI, VeryVerbose, TargetLocation, TargetLocation + NormalLeft * 100.f, FColor::Green, TEXT("NormalLeft"));
			UE_VLOG_SEGMENT(VisualLogOwner, LogNeonAI, VeryVerbose, TargetLocation, TargetLocation + NormalRight * 100.f, FColor::Red, TEXT("NormalRight"));
			UE_VLOG_SEGMENT(VisualLogOwner, LogNeonAI, VeryVerbose, CurrentLocation, CurrentLocation + LateralDir * 1000.f, FColor::Yellow, TEXT("LateralDir"));
			UE_VLOG_SEGMENT(VisualLogOwner, LogNeonAI, VeryVerbose, CurrentLocation, CurrentLocation + ForwardDir * 1000.f, FColor::Orange, TEXT("ForwardDir"));
		}
		return Dir;
	}
	return FVector::ZeroVector;
}

FVector UNeonAIBTService_FindApproachPosition::CalcApproachPosition(UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory) const
{
	FVector Result = FAISystem::InvalidLocation;
	UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent();
	if (!MyBlackboard)
	{
		return Result;
	}

	AAIController* Controller = OwnerComp.GetAIOwner();
	if (!Controller)
	{
		return Result;
	}

	APawn* ControlledPawn = Controller->GetPawn();
	if (!ControlledPawn)
	{
		return Result;
	}

	AActor* TargetActor = Cast<AActor>(MyBlackboard->GetValueAsObject(TargetToAttack.SelectedKeyName));
	if (!TargetActor)
	{
		return FAISystem::InvalidLocation;
	}

	// 如果是INeonAIMoveTargetInterface直接返回MoveTargetLocation
	INeonAIMoveTargetInterface* MoveTargetInterface = Cast<INeonAIMoveTargetInterface>(TargetActor);
	if (MoveTargetInterface)
	{
		return MoveTargetInterface->GetMoveTargetDestinationForActor(ControlledPawn);
	}

	FVector TargetLocation = TargetActor->GetActorLocation();
	const FVector TargetActorLocation = TargetLocation;
	const FVector TargetDirection = TargetActor->GetActorForwardVector().GetSafeNormal2D();
	const FVector CurrentLocation = ControlledPawn->GetActorLocation();
	bool bUseDefaultPosition = FindApproachPositionType == ENeonAIFindApproachPositionType::Default;

	if (bPredictTargetLocation)
	{
		const FVector PredictLocation = UNeonAIBlueprintLibrary::PredictTargetActorLocation(ControlledPawn, TargetActor, MaxPredictTime);
		if (FAISystem::IsValidLocation(PredictLocation))
		{
			// 限制预测位置不能在AI身后
			FVector ToPrediction = PredictLocation - CurrentLocation;
			ToPrediction.Z = 0.f;
			const FVector MyDirection = ControlledPawn->GetActorForwardVector();
			if (FVector::DotProduct(ToPrediction, MyDirection) > 0.f)
			{
				TargetLocation = PredictLocation;
			}
		}
	}
	// else if (TargetToAttack.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
	// {
	// 	TargetLocation = MyBlackboard->GetValue<UBlackboardKeyType_Vector>(TargetToAttack.GetSelectedKeyID());
	// }

	const FVector Delta = TargetLocation - CurrentLocation;
	const float DistanceToTargetActor2D = Delta.Size2D();
	FVector MoveDirection = Delta.GetSafeNormal2D();
	FNeonAIBTService_FindApproachPositionMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_FindApproachPositionMemory>(NodeMemory);
	ENeonAIMoveDirection MoveDirectionType = ENeonAIMoveDirection::Forward;
	FVector MoveTargetLocation = TargetLocation;

	if (FMath::Abs(Delta.Z) > ZThreshold)
	{
		bUseDefaultPosition = true;
	}

	if (ProbabilityToDistanceCurve)
	{
		float Probability = ProbabilityToDistanceCurve->GetFloatValue(DistanceToTargetActor2D);
		Probability = FMath::Clamp(Probability, 0.f, 1.f);
		if (FMath::FRand() > Probability)
		{
			bUseDefaultPosition = true;
		}
	}
	else if (ProbabilityToDistanceRuntimeCurve.GetRichCurveConst() != nullptr && ProbabilityToDistanceRuntimeCurve.GetRichCurveConst()->GetNumKeys() > 0)
	{
		float Probability = ProbabilityToDistanceRuntimeCurve.GetRichCurveConst()->Eval(DistanceToTargetActor2D);
		Probability = FMath::Clamp(Probability, 0.f, 1.f);
		if (FMath::FRand() > Probability)
		{
			bUseDefaultPosition = true;
		}
	}
	else if ((bCheckTooClose && DistanceToTargetActor2D < TooCloseDistance) || (bCheckTooFar && DistanceToTargetActor2D > TooFarDistance))
	{
		bUseDefaultPosition = true;
	}

	if (bUseDefaultPosition)
	{
		MoveTargetLocation = TargetLocation;
	}
	else
	{
		if (FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag)
		{
		const float UsedMoveAngle = FMath::GetMappedRangeValueClamped(FVector2D(MinMoveDistance, MoveDistance),
			FVector2D(NearZigZagMoveAngle, FarZigZagMoveAngle), DistanceToTargetActor2D);
			if (MyMemory->LastDirection == ENeonAIMoveDirection::Left)
			{
				MoveDirectionType = ENeonAIMoveDirection::Right;
				FQuat RightQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(UsedMoveAngle));
				MoveDirection = RightQuat.RotateVector(MoveDirection);
			}
			else
			{
				MoveDirectionType = ENeonAIMoveDirection::Left;
				FQuat LeftQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(-UsedMoveAngle));
				MoveDirection = LeftQuat.RotateVector(MoveDirection);
			}
		}
		else if (FindApproachPositionType == ENeonAIFindApproachPositionType::Lateral)
		{
			float FOV = TargetFOV;
			if (TargetFOVToDistanceCurve)
			{
				FOV = FMath::Clamp(TargetFOVToDistanceCurve->GetFloatValue(Delta.Size2D()), 5.f, 90.f);
			}

#if ENABLE_VISUAL_LOG
			const UObject* LogOwner = bDebug ? OwnerComp.GetOwner() : nullptr;
#else
			const UObject* LogOwner = nullptr;
#endif

			const FVector LateralMoveDirection = CalcLateralLateralDirection(CurrentLocation, TargetLocation, TargetDirection, FOV, ForwardAngle, LogOwner);
			if (!LateralMoveDirection.IsNearlyZero())
			{
				MoveDirection = LateralMoveDirection;
			}
		}
		if (!FMath::IsNearlyZero(AngleDeviation))
		{
			const float RandomAngle = FMath::RandRange(-AngleDeviation, AngleDeviation);
			const FQuat RandomQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(RandomAngle));
			MoveDirection = RandomQuat.RotateVector(MoveDirection);
		}

		const float MaxDistance = FMath::Min(DistanceToTargetActor2D, MoveDistance);
		const float RandomDistance = MaxDistance * FMath::RandRange(DistanceRange.X, DistanceRange.Y);
		const float MinDistance = FMath::Min(MinMoveDistance, MaxDistance);
		const float UsedDist = FMath::Clamp(RandomDistance, MinDistance, MaxDistance);
		MoveTargetLocation = CurrentLocation + MoveDirection * UsedDist;
	}

	if (bCheckPositionNavigable)
	{
		if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Controller))
		{
			FNavLocation NavLocation;
			// 目标点不可到达
			if (!NavSys->ProjectPointToNavigation(MoveTargetLocation, NavLocation, INVALID_NAVEXTENT, &ControlledPawn->GetNavAgentPropertiesRef()))
			{
				MoveTargetLocation = TargetLocation;
			}
			else
			{
				MoveTargetLocation = NavLocation.Location;
			}
		}
	}
	// if (bTraceCollision)
	// {
	// 	if (UWorld* World = GetWorld())
	// 	{
	// 		FHitResult HitResult;
	// 		const bool bHit = World->LineTraceSingleByChannel(HitResult, CurrentLocation, MoveTargetLocation
	// 		, TraceCollisionChannel, FCollisionQueryParams(SCENE_QUERY_STAT(NAME_AIFindAttackPosition), true, ControlledPawn));
	//
	// 		if (bHit)
	// 		{
	// 			MoveTargetLocation = FMath::Lerp(CurrentLocation, MoveTargetLocation, HitResult.Time);
	// 		}
	// 	}
	// }
#if ENABLE_VISUAL_LOG
	if (bDebug)
	{
		const UObject* LogOwner = OwnerComp.GetOwner();
		UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, CurrentLocation, MoveTargetLocation, FColor::Green, TEXT("ApproachDirection"));
		UE_VLOG_BOX(LogOwner, LogNeonAI, Verbose, FBox(MoveTargetLocation - FVector(20.f), MoveTargetLocation + FVector(20.f)), FColor::Green, TEXT("ApproachPosition"));
		UE_VLOG(LogOwner, LogNeonAI, VeryVerbose, TEXT("ApproachPosition Dist=%.2f Type=%d Default=%s Predict=%s"),
			(MoveTargetLocation - CurrentLocation).Size2D(), static_cast<int32>(FindApproachPositionType),
			bUseDefaultPosition ? TEXT("Yes") : TEXT("No"),
			bPredictTargetLocation ? TEXT("On") : TEXT("Off"));
	}
#endif
	MyMemory->LastDirection = MoveDirectionType;
	MyMemory->StartLocation = CurrentLocation;
	MyMemory->TargetLocation = TargetLocation;
	MyMemory->TargetActorLocation = TargetActorLocation;
	MyMemory->StartTimeStamp = GetWorld()->TimeSeconds;
	
	Result = MoveTargetLocation;

	OwnerComp.GetBlackboardComponent()->SetValueAsVector(OutPosition.SelectedKeyName, MoveTargetLocation);

	return Result;
}
