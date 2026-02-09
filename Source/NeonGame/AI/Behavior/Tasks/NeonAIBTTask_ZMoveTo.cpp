#include "NeonAIBTTask_ZMoveTo.h"

#include "AIController.h"
#include "AI/Component/NeonAIPathFollowingComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "ConvexVolume.h"
#include "NavigationSystem.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Curves/CurveFloat.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "VisualLogger/VisualLogger.h"
#include "Tasks/AITask_MoveTo.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationPath.h"
#include "MotionWarpingComponent.h"
#include "RootMotionModifier_SkewWarp.h"
#include "Tools/NeonLogSetting.h"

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

UNeonAIBTTask_ZMoveTo::UNeonAIBTTask_ZMoveTo()
{
	NodeName = "Neon ZMove To";

	ZigZagDistanceCurve.GetRichCurve()->AddKey(0, 200.f);

	ControlPoint1VerticalDistCurve.GetRichCurve()->AddKey(0,100.f);
	ControlPoint1HorizonalDistCurve.GetRichCurve()->AddKey(0, 100.f);
	ControlPoint2VerticalDistCurve.GetRichCurve()->AddKey(0, 100.f);
	ControlPoint2HorizonalDistCurve.GetRichCurve()->AddKey(0, 100.f);
	bNotifyTick = true;
}

EBTNodeResult::Type UNeonAIBTTask_ZMoveTo::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	EBTNodeResult::Type NodeResult = EBTNodeResult::InProgress;

	FBTZMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FBTZMoveToTaskMemory>(NodeMemory);
	MyMemory->PreviousGoalLocation = FAISystem::InvalidLocation;
	MyMemory->MoveRequestID = FAIRequestID::InvalidRequest;

	AAIController* MyController = OwnerComp.GetAIOwner();
	const ACharacter* MyPawn = MyController ? Cast<ACharacter>(MyController->GetPawn()) : nullptr;
	if (MyController == nullptr || !MyPawn->GetMovementComponent()->IsMovingOnGround())
	{
		UE_VLOG(OwnerComp.GetOwner(), LogBehaviorTree, Error, TEXT("UBTTask_MoveTo::ExecuteTask failed since AIController is missing."));
		NodeResult = EBTNodeResult::Failed;
	}
	else
	{
		NodeResult = PerformMoveTask(OwnerComp, NodeMemory);
	}

	/*if (NodeResult == EBTNodeResult::InProgress && bObserveBlackboardValue)
	{
		UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
		if (ensure(BlackboardComp))
		{
			if (MyMemory->BBObserverDelegateHandle.IsValid())
			{
				UE_VLOG(MyController, LogBehaviorTree, Warning, TEXT("UBTTask_MoveTo::ExecuteTask \'%s\' Old BBObserverDelegateHandle is still valid! Removing old Observer."), *GetNodeName());
				BlackboardComp->UnregisterObserver(BlackboardKey.GetSelectedKeyID(), MyMemory->BBObserverDelegateHandle);
			}
			MyMemory->BBObserverDelegateHandle = BlackboardComp->RegisterObserver(BlackboardKey.GetSelectedKeyID(), this, FOnBlackboardChangeNotification::CreateUObject(this, &UBTTask_MoveTo::OnBlackboardValueChange));
		}
	}*/

	return NodeResult;
}

EBTNodeResult::Type UNeonAIBTTask_ZMoveTo::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FBTZMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FBTZMoveToTaskMemory>(NodeMemory);
	if (MyMemory->MoveRequestID.IsValid())
	{
		AAIController* MyController = OwnerComp.GetAIOwner();
		if (MyController && MyController->GetPathFollowingComponent())
		{
			MyController->GetPathFollowingComponent()->AbortMove(*this, FPathFollowingResultFlags::OwnerFinished, MyMemory->MoveRequestID);
		}
	}
	else
	{
		MyMemory->bObserverCanFinishTask = false;
		UAITask_MoveTo* MoveTask = MyMemory->Task.Get();
		if (MoveTask)
		{
			MoveTask->ExternalCancel();
		}
	}

	return Super::AbortTask(OwnerComp, NodeMemory);
}

EBTNodeResult::Type UNeonAIBTTask_ZMoveTo::PerformMoveTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent();
	FBTZMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FBTZMoveToTaskMemory>(NodeMemory);
	AAIController* MyController = OwnerComp.GetAIOwner();

	EBTNodeResult::Type NodeResult = EBTNodeResult::Failed;
	if (MyController && MyBlackboard)
	{
		TSubclassOf<UNavigationQueryFilter> OverrideFiler = FilterClass.GetValue(*MyBlackboard);
		FAIMoveRequest MoveReq;
		MoveReq.SetNavigationFilter(*OverrideFiler ? OverrideFiler : MyController->GetDefaultNavigationFilterClass());
		MoveReq.SetAllowPartialPath(bAllowPartialPath.GetValue(*MyBlackboard));
		MoveReq.SetAcceptanceRadius(AcceptableRadius.GetValue(*MyBlackboard));
		MoveReq.SetCanStrafe(bAllowStrafe.GetValue(*MyBlackboard));
		MoveReq.SetReachTestIncludesAgentRadius(bReachTestIncludesAgentRadius.GetValue(*MyBlackboard));
		MoveReq.SetReachTestIncludesGoalRadius(bReachTestIncludesGoalRadius.GetValue(*MyBlackboard));
		MoveReq.SetRequireNavigableEndLocation(bRequireNavigableEndLocation.GetValue(*MyBlackboard));
		MoveReq.SetProjectGoalLocation(bProjectGoalLocation.GetValue(*MyBlackboard));
		MoveReq.SetUsePathfinding(bUsePathfinding);
		MoveReq.SetStartFromPreviousPath(bStartFromPreviousPath.GetValue(*MyBlackboard));
		
		{
			const FVector TargetLocation = CalcApproachPosition(OwnerComp, NodeMemory);
			MoveReq.SetGoalLocation(TargetLocation);

			MyMemory->PreviousGoalLocation = TargetLocation;
		}

		if (MoveReq.IsValid())
		{
			UAITask_MoveTo* MoveTask = MyMemory->Task.Get();
			const bool bReuseExistingTask = (MoveTask != nullptr);

			MoveTask = PrepareMoveTask(OwnerComp, MoveTask, MoveReq);
			if (MoveTask)
			{
				MyMemory->bObserverCanFinishTask = false;

				if (bReuseExistingTask)
				{
					if (MoveTask->IsActive())
					{
						UE_VLOG(MyController, LogBehaviorTree, Verbose, TEXT("\'%s\' reusing AITask %s"), *GetNodeName(), *MoveTask->GetName());
						MoveTask->ConditionalPerformMove();
					}
					else
					{
						UE_VLOG(MyController, LogBehaviorTree, Verbose, TEXT("\'%s\' reusing AITask %s, but task is not active - handing over move performing to task mechanics"), *GetNodeName(), *MoveTask->GetName());
					}
				}
				else
				{
					MyMemory->Task = MoveTask;
					UE_VLOG(MyController, LogBehaviorTree, Verbose, TEXT("\'%s\' task implementing move with task %s"), *GetNodeName(), *MoveTask->GetName());
					MoveTask->ReadyForActivation();
				}

				MyMemory->bObserverCanFinishTask = true;
				NodeResult = (MoveTask->GetState() != EGameplayTaskState::Finished) ? EBTNodeResult::InProgress :
					MoveTask->WasMoveSuccessful() ? EBTNodeResult::Succeeded :
					EBTNodeResult::Failed;
			}
		}
	}

	return NodeResult;
}

void UNeonAIBTTask_ZMoveTo::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);
	const UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent();
	//const AActor* TargetActor = MyBlackboard ? Cast<AActor>(MyBlackboard->GetValueAsObject(TargetToAttack.SelectedKeyName)) : nullptr;
	const AAIController* MyController = OwnerComp.GetAIOwner();
	const ACharacter* MyPawn = MyController ? Cast<ACharacter>(MyController->GetPawn()) : nullptr;
	if (!MyBlackboard  || !MyController || !MyPawn)
	{
		return;
	}
	FBTZMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FBTZMoveToTaskMemory>(NodeMemory);
	if (!MyPawn->GetCharacterMovement()->IsMovingOnGround())
	{
		//如果跳起来了，就在落地的时候重新计算
		MyMemory->bNeedReExecuteMoveTask = true;
		return;
	}
	if (MyMemory->bNeedReExecuteMoveTask)
	{
		ReExectueMoveTask(OwnerComp, MyMemory);
		MyMemory->bNeedReExecuteMoveTask = false;
		return;
	}
	const float CurrentTimeStamp = GetWorld()->GetTimeSeconds();
	//const FVector TargetLocation = TargetActor->GetActorLocation();
	const FVector MyLocation = MyPawn->GetActorLocation();
	//const float Distance = FVector::Dist2D(MyLocation, TargetLocation);

	
	bool bCalcPosition = false;
	//float MoveTimeInterval = MoveTime;
	//MoveTimeInterval = FMath::Max(GetCurveValueOrDefault(MoveTimeToDistanceCurve, MoveTimeToDistanceRuntimeCurve, Distance, MoveTime), 0.f);


	/*if (!bCalcPosition && bTrackGoal)
	{
		if (FVector::DistSquared2D(MyMemory->PreviousGoalLocation, TargetLocation) >= TrackRange * TrackRange)
		{
#if ENABLE_VISUAL_LOG
			UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("ApproachPositionNextCalc TargetMoveRange: %.2f"), TrackRange);
#endif
			bCalcPosition = true;
		}
	}*/

	if (!bCalcPosition )
	{
		FVector LastLocation = MyMemory->PreviousGoalLocation;
		if (FAISystem::IsValidLocation(LastLocation))
		{
			const float CheckRange = ReclacNextPointRadius;
			const float DistanceSquareToLastLocation = FVector::DistSquared2D(LastLocation, MyLocation);
			if (DistanceSquareToLastLocation < CheckRange * CheckRange)
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("ApproachPositionNextCalc ReachedLastLocation: %.2f"), CheckRange);
#endif
				bCalcPosition = true;
			}
#if ENABLE_VISUAL_LOG
			UE_VLOG_ARROW(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, MyLocation, LastLocation, FColor::Purple, TEXT("MoveToCurrentLoc:Dist:%f"), FMath::Sqrt(DistanceSquareToLastLocation));
#endif

		}
	}

	if (bCalcPosition)
	{
		ReExectueMoveTask(OwnerComp, MyMemory);
	}
}

void UNeonAIBTTask_ZMoveTo::ReExectueMoveTask(UBehaviorTreeComponent& OwnerComp, FBTZMoveToTaskMemory* MyMemory)
{
	uint8* RawMemory = OwnerComp.GetNodeMemory(this, OwnerComp.FindInstanceContainingNode(this));
	const AAIController* MyController = OwnerComp.GetAIOwner();
	if (MyMemory->MoveRequestID.IsValid())
	{
		UE_VLOG(MyController, LogBehaviorTree, Log, TEXT("Blackboard value for goal has changed, aborting current move request"));
		StopWaitingForMessages(OwnerComp);
		OwnerComp.GetAIOwner()->GetPathFollowingComponent()->AbortMove(*this, FPathFollowingResultFlags::NewRequest, MyMemory->MoveRequestID, EPathFollowingVelocityMode::Keep);
	}

	const EBTNodeResult::Type NodeResult = PerformMoveTask(OwnerComp, RawMemory);
	if (NodeResult != EBTNodeResult::InProgress)
	{
		FinishLatentTask(OwnerComp, NodeResult);
	}
}

FVector UNeonAIBTTask_ZMoveTo::CalcApproachPosition(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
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
	FBTZMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FBTZMoveToTaskMemory>(NodeMemory);
	if (!MyMemory)
	{
		return Result;
	}
	FVector StartLocation = ControlledPawn->GetActorLocation();
	FVector LastTargetLocation = MyMemory->LastDestLocation;
	FVector TargetLocation = FVector::ZeroVector;
	AActor* TargetActor = nullptr;
	if (BlackboardKey.SelectedKeyType == UBlackboardKeyType_Object::StaticClass())
	{
		UObject* KeyValue = MyBlackboard->GetValue<UBlackboardKeyType_Object>(BlackboardKey.GetSelectedKeyID());
		TargetActor = Cast<AActor>(KeyValue);
		if (TargetActor)
		{
			TargetLocation = TargetActor->GetActorLocation();
		}
	}
	else if (BlackboardKey.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
	{
		TargetLocation = MyBlackboard->GetValue<UBlackboardKeyType_Vector>(BlackboardKey.GetSelectedKeyID());
	}


	FVector MoveTargetLocation = TargetLocation;

	const FVector Delta = TargetLocation - StartLocation;
	if (FindApproachPositionType == ENeonAIFindApproachPositionType::Bezier)
	{
		//贝塞尔曲线计算 ControlPoints	Array of 4 FVectors (vert1, controlpoint1, controlpoint2, vert2).
		float DestMoveDistance = FVector::Dist2D(LastTargetLocation, TargetLocation);
		//const bool bIsReCalc1 = DestMoveDistance > ReCalcDistance1;
		const bool bIsReCalc2 = DestMoveDistance > ReCalcDistance2;
		if (/*bIsReCalc1 ||*/ bIsReCalc2)
		{
			/*if (!bIsReCalc2)
			{
				StartLocation = MyMemory->LastStartLocation;
			}*/
			const FVector ToTarget = TargetLocation - StartLocation;
			const FVector DirToTarget = ToTarget.GetSafeNormal2D();
			FVector MoveDirection = ControlledPawn->GetVelocity().GetSafeNormal2D();
			float DistToTarget = FVector::Dist2D(StartLocation, TargetLocation);
			FVector ControlPoints[4];
			float CP1_V = ControlPoint1VerticalDistCurve.GetRichCurveConst()->Eval(DistToTarget);
			float CP1_H = ControlPoint1HorizonalDistCurve.GetRichCurveConst()->Eval(DistToTarget);
			float CP2_V = ControlPoint2VerticalDistCurve.GetRichCurveConst()->Eval(DistToTarget);
			float CP2_H = ControlPoint2HorizonalDistCurve.GetRichCurveConst()->Eval(DistToTarget);

			FVector LeftDirection = FVector::CrossProduct(DirToTarget, FVector::UpVector);
			float RandomDir1 = FMath::RandBool() ? -1 : 1.f;
			FVector ControlPoint1 = (StartLocation + DirToTarget * CP1_V) + (CP1_H * LeftDirection * RandomDir1);
			float RandomDir2 = FMath::RandBool() ? -1 : 1.f;
			FVector ControlPoint2 = bIsNeedSecondPoint ? (StartLocation + DirToTarget * CP2_V) + (CP2_H * LeftDirection * RandomDir2) : ControlPoint1;

			TArray<FVector> OutPoints;
			ControlPoints[0] = StartLocation;
			ControlPoints[1] = ControlPoint1;
			ControlPoints[2] = ControlPoint2;
			ControlPoints[3] = TargetLocation;
			int32 ControlPointNum = FMath::Clamp(DistToTarget / PerCurveNumDist, 3, POINTS_MAX_NUM);
			FVector::EvaluateBezier(ControlPoints, ControlPointNum, OutPoints);
			//第一个点一般就是起始点，所以不用
			MoveTargetLocation = OutPoints[1];
			FMemory::Memzero(MyMemory->LastCalcPoints, sizeof(FVector) * POINTS_MAX_NUM);
			for (int32 i = 0; i < OutPoints.Num() - 1; i++)
			{
				MyMemory->LastCalcPoints[i] = OutPoints[i];
				if (bDebug)
				{
#if ENABLE_VISUAL_LOG
					UE_VLOG_SEGMENT(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, OutPoints[i], OutPoints[i + 1], FColor::Red, TEXT("Line_%d"), i);
#endif
				}
			}
			if (bDebug)
			{
#if ENABLE_VISUAL_LOG
				UE_VLOG_SEGMENT(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, StartLocation + DirToTarget * CP1_V, ControlPoint1, FColor::Green, TEXT("CotrolPoint1"));
				if (bIsNeedSecondPoint)
					UE_VLOG_SEGMENT(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, (StartLocation + DirToTarget * CP2_V), ControlPoint2, FColor::Green, TEXT("CotrolPoint2"));
				UE_VLOG_SEGMENT(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, StartLocation, MoveTargetLocation, FColor::Green, TEXT("StartToDest"));
				UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("RandomDir1: %f,RandomDir2:%f,ControlPointNum:%d"), RandomDir1, RandomDir2, ControlPointNum);
#endif
			}
		}
		else
		{
			TArray<FVector> PathPoints;
			for (int32 i = 0; i < POINTS_MAX_NUM; i++)
			{
				if (!MyMemory->LastCalcPoints[i].IsNearlyZero())
				{
					bool IsFoward = FVector::DotProduct(MyMemory->LastCalcPoints[i] - StartLocation, TargetLocation - StartLocation) > 0.f;
					if (IsFoward)
					{
						PathPoints.Add(MyMemory->LastCalcPoints[i]);
						if (bDebug)
						{
							if (PathPoints.Num() > 1)
							{
#if ENABLE_VISUAL_LOG
								UE_VLOG_SEGMENT(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, PathPoints.Last(1), PathPoints.Last(), FColor::Red, TEXT("Line_%d"), i);
#endif
							}
						}
					}
					else
					{
						//过一个少一个
						MyMemory->LastCalcPoints[i] = FVector::ZeroVector;
					}
				}
			}

			if (PathPoints.Num())
			{
				PathPoints.Sort(
					[StartLocation](const FVector& A, const FVector& B)
				{
					return FVector::Dist2D(StartLocation, A) < FVector::Dist2D(StartLocation, B);
				}
				);

				//跳过当前点
				const float CheckRange = 50.f + ControlledPawn->GetSimpleCollisionRadius();
				if (StartLocation.Equals(PathPoints[0], CheckRange))
				{
					MoveTargetLocation = PathPoints.Num() > 1 ? PathPoints[1] : TargetLocation;
				}
				else
				{
					MoveTargetLocation = PathPoints[0];
				}

			}
			else
			{
				MoveTargetLocation = TargetLocation;
			}


		}
	}
	else if (FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag)
	{
		float DestMoveDistance = FVector::Dist2D(LastTargetLocation, TargetLocation);
		float PassedTime = GetWorld()->GetTimeSeconds() - MyMemory->LastCalcDirTime;
		if (DestMoveDistance>ReCalcAroundDistance ||
			PassedTime > ReCalcDirectionCoolDown)
		{
			MyMemory->bHasCalcAroundState = false;
		}
		const float DistToTarget = Delta.Size2D();
		FVector MoveDirection = Delta.GetSafeNormal2D();
		//bool bIsRight = FMath::RandBool();
		float UsedMoveAngle = 0.f;
		/*if (GetWorld()->GetTimeSeconds() - MyMemory->LastLateralTime > LateralCoolDown)
		{
			bool bIsLateral = FMath::RandBool();
			UsedMoveAngle = bIsLateral ? 90.f: FMath::RandRange(ZigZagMoveAngle.X, ZigZagMoveAngle.Y);
			MyMemory->LastLateralTime = GetWorld()->GetTimeSeconds();
		}
		else*/
		float RandomDir;
		if (MyMemory->bNeedReExecuteMoveTask)
		{
			//如果是跳跃之后接的，不改变移动方向。
			RandomDir = FVector::DotProduct(ControlledPawn->GetVelocity(), ControlledPawn->GetActorRightVector()) > 0.f ? 90.f:-90.f;
		}
		else
		{
			RandomDir = FMath::RandRange(-90.f, 90.f);

		}
		float Bias = DistToTarget > RandomDirectionAngleDistance ? 1.5 : 1.f;
		int32 Res = FMath::FRandRange(-1.f, 1.f) * Bias;
		ENeonAIMoveDirection ThisDirection = ENeonAIMoveDirection::Forward;
		if (MyMemory->bHasCalcAroundState)
		{
			ThisDirection = MyMemory->CachedDirection;
		}
		else
		{
			//每只怪物随机出一定策略就不再执行其他策略，除非过了一段时间
			switch (Res)
			{
			case -1:
 				ThisDirection = ENeonAIMoveDirection::Left;
				break;
			case 0:
				ThisDirection = ENeonAIMoveDirection::Forward;
				break;
			case 1:
				ThisDirection = ENeonAIMoveDirection::Right;
				break;
			default:
				break;
			}
			MyMemory->LastStartLocation = StartLocation;
			MyMemory->CachedDirection = ThisDirection;
			MyMemory->LastCalcDirTime = GetWorld()->GetTimeSeconds();
			MyMemory->bHasCalcAroundState = true;
		}

		if (DistToTarget > MaxRandomDirectionAngleDistance)
		{
			ThisDirection = ENeonAIMoveDirection::Forward;
		//	MyMemory->bHasCalcAroundState = false;
		}else
		if (DistToTarget > RandomDirectionAngleDistance)
		{
			//if (!MyMemory->bHasCalcAroundState)
			//{
			//	{
			//		//是否有绕行策略，如果已经计算过，就不再计算
			//		MyMemory->LastStartLocation = StartLocation;
			//		MyMemory->bHasCalcAroundState = true;
			//		if (RandomDir < -30.f)
			//		{
			//			ThisDirection = ENeonAIMoveDirection::Left;
			//		}
			//		else if (RandomDir > 30.f)
			//		{
			//			ThisDirection = ENeonAIMoveDirection::Right;
			//		}
			//		MyMemory->CachedDirection = ThisDirection;
			//	}
			//}
			//else 
			
		}
		else if(DistToTarget < RandomDirectionAngleDistance*0.8f)
		{
			//MyMemory->bHasCalcAroundState = false;
			ThisDirection = ENeonAIMoveDirection::Forward;
		}
		else
		{
			/*float DotValue = FVector::DotProduct(MyMemory->LastStartLocation - TargetLocation, StartLocation - TargetLocation);
			if (DotValue > EndAroundCosAngle)
			{
				ThisDirection = ENeonAIMoveDirection::Forward;
			}*/
		}
		if (ThisDirection != ENeonAIMoveDirection::Forward)
		{
			//左右绕的差不多就应该开始直线走了
			float DotValue = FVector::DotProduct((MyMemory->LastStartLocation - TargetLocation).GetSafeNormal2D(), (StartLocation - TargetLocation).GetSafeNormal2D());
			if (DotValue < EndAroundCosAngle)
			{
				ThisDirection = ENeonAIMoveDirection::Forward;
			}
		}
		
		if (ThisDirection == ENeonAIMoveDirection::Forward)
		{
			//折线走
			float UsedAngleX = FMath::GetMappedRangeValueClamped(NearFarZigZagDistance, FVector2D(NearZigZagMoveAngle.X, FarZigZagMoveAngle.X), DistToTarget);
			float UsedAngleY = FMath::GetMappedRangeValueClamped(NearFarZigZagDistance, FVector2D(NearZigZagMoveAngle.Y, FarZigZagMoveAngle.Y), DistToTarget);
			UsedMoveAngle = FMath::RandRange(UsedAngleX, UsedAngleY);
			//根据过往的随机出的策略，如果已经是往左，就不再往右
			switch (MyMemory->CachedDirection)
			{
			case ENeonAIMoveDirection::Left:
				UsedMoveAngle *= -1.f;
				break;
			case ENeonAIMoveDirection::Forward:
				if (RandomDir < 0.f)
				{
					UsedMoveAngle *= -1.f;
				}
				break;
			case ENeonAIMoveDirection::Right:
				break;
			default:
				break;
			}
			
		}
		else 
		{
			UsedMoveAngle = ThisDirection == ENeonAIMoveDirection::Left?FMath::RandRange(-45.f,-90.f) : FMath::RandRange(45.f, 90.f);
		}

		FQuat RotateQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(UsedMoveAngle));
		MoveDirection = RotateQuat.RotateVector(MoveDirection);

		float UsedDist = ZigZagDistanceCurve.GetRichCurveConst()->Eval(DistToTarget);
		if (DistToTarget <= UsedDist)
		{
			MoveTargetLocation = TargetLocation;
		}
		else
		{
			MoveTargetLocation = StartLocation + MoveDirection * UsedDist;
		}
#if ENABLE_VISUAL_LOG
		UE_VLOG(OwnerComp.GetOwner(), LogNeonAI, VeryVerbose, TEXT("ThisDir:%s,CachedDir:%s, DistToTarget: %f,UsedMoveAngle:%f,UsedDist:%f"), 
			*UEnum::GetDisplayValueAsText(ThisDirection).ToString(),
			*UEnum::GetDisplayValueAsText(MyMemory->CachedDirection).ToString(),
			DistToTarget, UsedMoveAngle, UsedDist);
#endif
	}


	//if (bCheckPositionNavigable)
	{
		if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Controller))
		{
			FNavLocation NavLocation;
			// 目标点没有nav mesh点
			if (!NavSys->ProjectPointToNavigation(MoveTargetLocation, NavLocation, INVALID_NAVEXTENT, &ControlledPawn->GetNavAgentPropertiesRef()))
			{
				MoveTargetLocation = TargetLocation;
			}
			else
			{
				//点不可到达，就不取
				UNavigationPath* Path = NavSys->FindPathToLocationSynchronously(GetWorld(), StartLocation, NavLocation.Location);
				{
					MoveTargetLocation = Path->IsValid()? NavLocation.Location : TargetLocation;
				}
			}
			
		}
	}

	if (JumpChance > 0.f)
	{
		ANeonAICharacter* MyPawn = Cast<ANeonAICharacter>(OwnerComp.GetAIOwner()->GetPawn());
		if (MyPawn)
		{
			if (UMotionWarpingComponent* WarpingComponent = MyPawn->MotionWarpingComponent)
			{
				WarpingComponent->RemoveWarpTarget(TEXT("Jump"));
			}

			float DistToMoveDest = FVector::Dist2D(StartLocation, MoveTargetLocation);
			if (FMath::IsWithin(DistToMoveDest, AllowJumpDistanceRange.X, AllowJumpDistanceRange.Y))
			{
				if (FMath::FRand() < JumpChance)
				{
					{
						MyPawn->Jump();

						if (UMotionWarpingComponent* WarpingComponent = MyPawn->MotionWarpingComponent)
						{
							FRotator TargetRotation = Delta.Rotation();
							FMotionWarpingTarget WarpingTarget;
							WarpingTarget.Name = TEXT("Jump");
							WarpingTarget.Location = MoveTargetLocation;
							WarpingTarget.Rotation = FRotator(0.f, TargetRotation.Yaw, 0.f);
							WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
						}
					}
				}

			}
		}

	}


#if ENABLE_VISUAL_LOG
	UE_VLOG_SEGMENT(OwnerComp.GetOwner(), LogNeonAI, Verbose, StartLocation, MoveTargetLocation, FColor::Blue, TEXT("MoveToTarget"));
#endif
	MyMemory->LastDestLocation = TargetLocation;
	//MyMemory->TargetActorLocation = TargetActorLocation;
	//MyMemory->StartTimeStamp = GetWorld()->TimeSeconds;
	MyMemory->PreviousGoalLocation = MoveTargetLocation;
	Result = MoveTargetLocation;

	return Result;
}

void UNeonAIBTTask_ZMoveTo::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTNodeResult::Type TaskResult)
{
	FBTZMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FBTZMoveToTaskMemory>(NodeMemory);
	MyMemory->Task.Reset();

	ANeonAICharacter* MyPawn = Cast<ANeonAICharacter>(OwnerComp.GetAIOwner()->GetPawn());
	if (MyPawn)
	{
		if (UMotionWarpingComponent* WarpingComponent = MyPawn->MotionWarpingComponent)
		{
			WarpingComponent->RemoveWarpTarget(TEXT("Jump"));
		}
	}

	UBTTask_BlackboardBase::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
}

uint16 UNeonAIBTTask_ZMoveTo::GetInstanceMemorySize() const
{
	return sizeof(FBTZMoveToTaskMemory);
}

void UNeonAIBTTask_ZMoveTo::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FBTZMoveToTaskMemory>(NodeMemory, InitType);
}

void UNeonAIBTTask_ZMoveTo::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FBTZMoveToTaskMemory>(NodeMemory, CleanupType);
}

void UNeonAIBTTask_ZMoveTo::OnGameplayTaskDeactivated(UGameplayTask& Task)
{
	// AI move task finished
	UAITask_MoveTo* MoveTask = Cast<UAITask_MoveTo>(&Task);
	if (MoveTask && MoveTask->GetAIController() && MoveTask->GetState() != EGameplayTaskState::Paused)
	{
		UBehaviorTreeComponent* BehaviorComp = GetBTComponentForTask(Task);
		if (BehaviorComp)
		{
			uint8* RawMemory = BehaviorComp->GetNodeMemory(this, BehaviorComp->FindInstanceContainingNode(this));
			const FBTZMoveToTaskMemory* MyMemory = CastInstanceNodeMemory<FBTZMoveToTaskMemory>(RawMemory);

			if (MyMemory && MyMemory->bObserverCanFinishTask && (MoveTask == MyMemory->Task))
			{
				const bool bSuccess = MoveTask->WasMoveSuccessful();
				FinishLatentTask(*BehaviorComp, bSuccess ? EBTNodeResult::Succeeded : EBTNodeResult::Failed);
			}
		}
	}
}
