#include "NeonAIPathFollowingComponent.h"

#include "AIController.h"
#include "DrawDebugHelpers.h"
#include "NavLinkCustomInterface.h"
#include "AI/NeonAILog.h"
#include "AI/NeonAISettings.h"
#include "AI/Actor/NeonAIMoveTargetInterface.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Character/NeonAIController.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/Character.h"
#include "Navigation/MetaNavMeshPath.h"
#include "NavigationSystem.h"
#include "RootMotion/VMM_Character.h"
#include "RootMotion/VMM_CharacterMovementComponent.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"
#include "Components/SplineComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "Components/SkeletalMeshComponent.h"
namespace UE::NeonAI::PathCacheCVars
{
	bool bEnablePathCache = true;
	static FAutoConsoleVariableRef CVarEnablePathCache(
		TEXT("Neon.AI.PathCache.Enable"), bEnablePathCache,
		TEXT("Enable Neon AI path cache reuse."), ECVF_Default);

	float PathCacheLifetimeSeconds = 3.0f;
	static FAutoConsoleVariableRef CVarPathCacheLifetimeSeconds(
		TEXT("Neon.AI.PathCache.LifetimeSeconds"), PathCacheLifetimeSeconds,
		TEXT("Lifetime in seconds for cached path queries."), ECVF_Default);

	float PathCacheLocationTolerance = 5.0f;
	static FAutoConsoleVariableRef CVarPathCacheLocationTolerance(
		TEXT("Neon.AI.PathCache.LocationTolerance"), PathCacheLocationTolerance,
		TEXT("Location tolerance used to match cached paths (units)."), ECVF_Default);

	int32 PathCacheMaxEntries = 4;
	static FAutoConsoleVariableRef CVarPathCacheMaxEntries(
		TEXT("Neon.AI.PathCache.MaxEntries"), PathCacheMaxEntries,
		TEXT("Maximum cached path entries per component."), ECVF_Default);

	int32 PathCacheMaxFailureRetry = 3;
	static FAutoConsoleVariableRef CVarPathCacheMaxFailureRetry(
		TEXT("Neon.AI.PathCache.MaxFailureRetry"), PathCacheMaxFailureRetry,
		TEXT("Allow this many re-queries before honoring a cached failure."), ECVF_Default);
}

UNeonAIPathFollowingComponent::UNeonAIPathFollowingComponent()
{
	LastPathDestination = FAISystem::InvalidLocation;

	RotationRateToSpeedRatio.GetRichCurve()->AddKey(0,1.f);
	RotationRateToSpeedRatio.GetRichCurve()->AddKey(90.f,0.f);
	RotationRateCurve.GetRichCurve()->AddKey(0.f,90.f);
	RotationRateMulitiplyCurve.GetRichCurve()->AddKey(500.f, 2.f);
	RotationRateMulitiplyCurve.GetRichCurve()->AddKey(1000.f, 1.f);
	//RotationTimeCurve.GetRichCurve()->AddKey(0.f, 0.f);
	//RotationTimeCurve.GetRichCurve()->AddKey(0.f, 90.f);
}

void UNeonAIPathFollowingComponent::RegisterComponentTickFunctions(bool bRegister)
{
	Super::RegisterComponentTickFunctions(bRegister);
}

void UNeonAIPathFollowingComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TickRequestStopMovement(DeltaTime);
}

void UNeonAIPathFollowingComponent::UpdatePathSegment()
{
	Super::UpdatePathSegment();
}

void UNeonAIPathFollowingComponent::FollowPathSegment(float DeltaTime)
{
	if (IsUsingVMMMovement())
	{
		FollowPathSegment_VMM(DeltaTime);
	}
	else
	{
		Super::FollowPathSegment(DeltaTime);
	}
}

void UNeonAIPathFollowingComponent::OnPathFinished(const FPathFollowingResult& Result)
{
	Super::OnPathFinished(Result);
	
	if (UNeonCharacterMovementComponentBase* VMMMovementComponent = GetVMMMovementComponent())
	{
		// 只有需要停止的时候停止
		if (bStopMovementOnFinish && VMMMovementComponent->bUseVirtualRootMotion)
		{
			UE_VLOG_UELOG(this, LogNeonAI, VeryVerbose, TEXT("OnPathFinished, RequestStopMovement"));
			// 打上触发停步的Flag
			bRequestStopMovement = true;
		}
		
	}

	if (IsAIUseSplineMoveTo())
	{
		CurrentTrajectoryCurvatureReduction = 1.0f;
	}
}

bool UNeonAIPathFollowingComponent::HasReachedCurrentTarget(const FVector& CurrentLocation) const
{
	if (NavMovementInterface == NULL)
	{
		return false;
	}

	// If the next segment is a link with a custom reach condition, we need to call the HasReachedLinkStart on the link interface.
	if (bMoveSegmentIsUsingCustomLinkReachCondition)
	{
		if (const INavLinkCustomInterface* MoveSegmentCustomLink = Cast<const INavLinkCustomInterface>(MoveSegmentCustomLinkOb.Get()))
		{
			if (ensureMsgf(Path.IsValid(), TEXT("%hs: Path should be valid when we get here. Owner [%s]."), __FUNCTION__, *GetNameSafe(GetOwner())))
			{
				const FNavPathPoint& LinkStart = Path->GetPathPoints()[MoveSegmentEndIndex];
				if (Path->GetPathPoints().IsValidIndex(MoveSegmentEndIndex + 1))
				{
					const FNavPathPoint& LinkEnd = Path->GetPathPoints()[MoveSegmentEndIndex + 1];
					return MoveSegmentCustomLink->HasReachedLinkStart(this, CurrentLocation, LinkStart, LinkEnd);
				}
				else
				{
					NEON_UE_LOG(this, LogNeonAIPathFollow, Error, TEXT("%hs: NavLink has a start, but no end. Custom reach condition won't be called. NavLinkID [%llu] - LinkStartPos [%s] - Owner [%s]"), __FUNCTION__, LinkStart.CustomNavLinkId.GetId(), *LinkStart.Location.ToString(), *GetNameSafe(GetOwner()));
				}
			}
		}
	}

	const FVector CurrentTarget = GetCurrentTargetLocation();
	const FVector CurrentDirection = GetCurrentDirection();

	// check if moved too far
	const FVector ToTarget = (CurrentTarget - NavMovementInterface->GetFeetLocation());
	const FVector::FReal SegmentDot = FVector::DotProduct(ToTarget, CurrentDirection);
	if (SegmentDot < 0.)
	{
		return true;
	}

	// or standing at target position
	// don't use acceptance radius here, it has to be exact for moving near corners (2D test < 5% of agent radius)

	// 为了解决部分导航路径在碰撞体下方，无法到达目标的问题
	// xucongwei begin: UE Original
	// const float GoalRadius = 0.0f;
	// const float GoalHalfHeight = 0.0f;
	float GoalRadius = 0.0f;
	float GoalHalfHeight = 0.0f;
	const auto& MonsterExtraAcceptanceRadiusMap = UNeonAISettings::Get().MonsterExtraAcceptanceRadiusAndHeightMap;
	if (ANeonAIController* AIController = Cast<ANeonAIController>(GetOwner()))
	{
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(AIController->GetPawn()))
		{
			const ENeonMonsterSizeType MonsterSize = AICharacter->GetMonsterSizeType();
			if (MonsterExtraAcceptanceRadiusMap.Contains(MonsterSize))
			{
				GoalRadius = FMath::Max(MonsterExtraAcceptanceRadiusMap[MonsterSize].X, GoalRadius);
				GoalHalfHeight = FMath::Max(MonsterExtraAcceptanceRadiusMap[MonsterSize].Y, GoalHalfHeight);
			}
		}
	}
	// xucongwei end
	return HasReachedInternal(CurrentTarget, GoalRadius, GoalHalfHeight, CurrentLocation, FMath::Max(CurrentAcceptanceRadius, OverrideAcceptCurrentTargetRadius), 0.05f);
}

bool UNeonAIPathFollowingComponent::HasReachedDestination(const FVector& CurrentLocation) const
{
	// get cylinder at goal location
	FVector GoalLocation = *Path->GetPathPointLocation(Path->GetPathPoints().Num() - 1);
	float GoalRadius = 0.0f;
	float GoalHalfHeight = 0.0f;
	
	// take goal's current location, unless path is partial or last segment doesn't reach goal actor (used by tethered AI)
	if (!Path->IsPartial() && bMoveToGoalOnLastSegment)
	{
		GoalLocation = *CurrentDestination;

		// Testing IsNearlyZero is not optimal as (0,0,0) could be a valid world position. Tracking the initialization state inside FBasedPosition would be better.
		if (GoalLocation.IsNearlyZero() && DestinationActor.IsValid() && !bMoveToGoalClampedToNavigation)
		{
			// In case CurrentDestination is not set because we didn't update MoveSegment yet, let's use the goal Actor's location directly
			if (DestinationAgent)
			{
				const AActor* OwnerActor = GetOwner();
				FVector GoalOffset;
				DestinationAgent->GetMoveGoalReachTest(OwnerActor, MoveOffset, GoalOffset, GoalRadius, GoalHalfHeight);

				GoalLocation = FQuatRotationTranslationMatrix(DestinationActor->GetActorQuat(), DestinationAgent->GetNavAgentLocation()).TransformPosition(GoalOffset);
			}
			else
			{
				GoalLocation = DestinationActor->GetActorLocation();
			}
		}
	}

	// xucongwei begin
	float AcceptanceRangeToUse = GetFinalAcceptanceRadius(*Path, OriginalMoveRequestGoalLocation);
	// 检测是否实现了MoveTargetInterface
	if (INeonAIMoveTargetInterface* MoveTargetInterface = Cast<INeonAIMoveTargetInterface>(DestinationActor))
	{
		// 检测是否开启了方向敏感的接受半径
		if (MoveTargetInterface->IsDirectionalAcceptanceEnabled())
		{
			// 叠加方向敏感的接受半径
			AcceptanceRangeToUse += MoveTargetInterface->GetMoveTargetAcceptanceRadiusForActor(GetOwner());
		}
	}
	// xucongwei end
	return HasReachedInternal(GoalLocation, bReachTestIncludesGoalRadius ? GoalRadius : 0.0f, GoalHalfHeight, CurrentLocation
		, AcceptanceRangeToUse, bReachTestIncludesAgentRadius ? MinAgentRadiusPct : 0.0f);
}

void UNeonAIPathFollowingComponent::UpdateDecelerationData()
{
	if (IsUsingVMMMovement())
	{
		if (auto VMMMovementComponent = GetVMMMovementComponent())
		{
			// no point in updating if we don't have a MovementComp
			if (NavMovementInterface == nullptr)
			{
				return;
			}

			if (!bStopMovementOnFinish)
			{
				return;
			}
			bool IsNearOneFrame = GFrameNumber - LastCachedBrakingDistanceTime < 2;
			if (IsNearOneFrame)
			{
				return;
			}
			if (!Path->IsValid())
			{
				return;
			}
			//FVector LastSecondPoint;
			int32 PathNum = Path->GetPathPoints().Num();
			//if (PathNum > 1)
			//{
			//	LastSecondPoint = Path->GetPathPointLocation(PathNum - 2).Position;
			//	for (int32 i = 0; i < PathNum -1 ; i++)
			//	{
			//		UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Log, Path->GetPathPointLocation(i).Position, Path->GetPathPointLocation(i+1).Position, FColor::Yellow, TEXT("Path"));

			//	}
			//	/*if (LastSecondPoint.Equals(GetPathDestination(), 1.f))
			//	{
			//		LastSecondPoint = Path->GetPathFindingStartLocation();
			//	}*/
			//	UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Log, GetPathDestination(), LastSecondPoint, FColor::Green, TEXT("Path to last second"));
			//}
			//else
			//{
			//	LastSecondPoint = Path->GetPathFindingStartLocation();
			//}
			FVector DirectionToLast = Path->GetSegmentDirection(PathNum - 1);
			float AcceptanceRangeToUse = GetFinalAcceptanceRadius(*Path, OriginalMoveRequestGoalLocation);
			// 检测是否实现了MoveTargetInterface
			if (INeonAIMoveTargetInterface* MoveTargetInterface = Cast<INeonAIMoveTargetInterface>(DestinationActor))
			{
				// 检测是否开启了方向敏感的接受半径
				if (MoveTargetInterface->IsDirectionalAcceptanceEnabled())
				{
					// 叠加方向敏感的接受半径
					AcceptanceRangeToUse += MoveTargetInterface->GetMoveTargetAcceptanceRadiusForActor(GetOwner());
				}
			}
			LastPathDestination = GetPathDestination() - AcceptanceRangeToUse* DirectionToLast;
			UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Log, GetPathDestination(), LastPathDestination, FColor::Green, TEXT("VMMPathFollowing Update StopDestination"));
			const float CurrentMaxSpeed = NavMovementInterface->GetMaxSpeedForNavMovement();
			bool bUpdatePathSegment = (DecelerationSegmentIndex == INDEX_NONE);
			// if (CurrentMaxSpeed != CachedBrakingMaxSpeed)
			// {
			// }
			//const float PrevBrakingDistance = CachedBrakingDistance;
			// VMM速度变化太快，缓存刹车距离为最大刹车距离，检测刹车时再手动获取一次刹车距离进行二次判断
			// CachedBrakingDistance = VMMMovementComponent->GetAcceptableRadius();
			CachedBrakingDistance = VMMMovementComponent->GetAcceptableRadius(true);
			LastCachedBrakingDistanceTime = GFrameNumber;
			CachedBrakingMaxSpeed = CurrentMaxSpeed;
			//bUpdatePathSegment = bUpdatePathSegment || (PrevBrakingDistance != CachedBrakingDistance);

			if (bUpdatePathSegment && Path.IsValid())
			{
				DecelerationSegmentIndex = 0;

				const TArray<FNavPathPoint>& PathPoints = Path->GetPathPoints();
				FVector::FReal PathLengthFromEnd = 0.;

				for (int32 Idx = PathPoints.Num() - 1; Idx > 0; Idx--)
				{
					const FVector::FReal PathSegmentLength = FVector::Dist(PathPoints[Idx].Location, PathPoints[Idx - 1].Location);
					PathLengthFromEnd += PathSegmentLength;

					if (PathLengthFromEnd > CachedBrakingDistance)
					{
						DecelerationSegmentIndex = Idx - 1;
						break;
					}
				}

				UE_VLOG(GetOwner(), LogPathFollowing, Log, TEXT("Updated deceleration segment: %d (MaxSpeed:%.2f, BrakingDistance:%.2f"), DecelerationSegmentIndex, CachedBrakingMaxSpeed, CachedBrakingDistance);
			}
		}
		else
		{
			check(false);
		}
	}
	else
	{
		Super::UpdateDecelerationData();
	}
}

bool UNeonAIPathFollowingComponent::ShouldStopMovementOnPathFinished() const
{
	if (UNeonCharacterMovementComponentBase* VMMMovementComponent = GetVMMMovementComponent())
	{
		if (VMMMovementComponent->bUseVirtualRootMotion)
		{
			return false;
		}
	}
	return Super::ShouldStopMovementOnPathFinished();
}

void UNeonAIPathFollowingComponent::Reset()
{
	Super::Reset();
	bIsDecelerating = false;
	DecelerationStopTime = 0.f;
	ClearRequestStopMovement();
}

void UNeonAIPathFollowingComponent::FollowPathSegment_VMM(float DeltaTime)
{
	if (!Path.IsValid() || NavMovementInterface == nullptr)
	{
		return;
	}

	// 寻路时停止行为是否要完整执行
	const bool bShouldStopCompletely = GET_NEON_AI_SETTINGS_VAR(bPathFollowingShouldStopCompletely);
	if (bShouldStopCompletely && IsDecelerating())
	{
		if (NavMovementInterface->GetVelocityForNavMovement().IsNearlyZero(1.f))
		{
			DecelerationStopTime += DeltaTime;
		}
		if (DecelerationStopTime <= GET_NEON_AI_SETTINGS_VAR(PathFollowingStopTime))
		{
			if (auto VMMMovementComponent = GetVMMMovementComponent())
			{
				const auto Dir = VMMMovementComponent->LastInputDirection;
				UE_VLOG_UELOG(GetOwner(), LogNeonAI, Log, TEXT("VMMPathFollowing Decelerate, LastInputDirection %d"), Dir);
			}
			UE_VLOG_UELOG(GetOwner(), LogNeonAI, Log, TEXT("VMMPathFollowing Decelerate, DecelerationStopTime %.2f"), DecelerationStopTime);
			return;
		}
		// 停步动画完成后，退出当前MoveTask
		else
		{
			OnSegmentFinished();
			FPathFollowingResult Result;
			Result.Code = EPathFollowingResult::Success;
			Result.Flags = FPathFollowingResultFlags::None;
			OnPathFinished(Result);
			return;
		}
	}
	
	// set to false by default, we will set set this back to true if appropriate
	bIsDecelerating = false;
	

	if (auto VMMMovementComponent = GetVMMMovementComponent())
	{
		const FVector CurrentLocation = NavMovementInterface->GetFeetLocation();
		const FVector CurrentTarget = GetCurrentTargetLocation();
		FVector MoveDirection;// = (SplineTargetPositionNoZ - CurrentLocation).GetSafeNormal2D();
		//允许splinemove并且成功生成了曲线才进行spline move to
		if (IsAIUseSplineMoveTo() && NavMeshPathSpline.GetNumControlPoints() > 0)
		{
			UpdateSpineControllerTarget(DeltaTime);
			const FVector SplineTargetPositionNoZ = FVector(SplineTargetPosition.X, SplineTargetPosition.Y, 0);
			MoveDirection = (SplineTargetPositionNoZ - CurrentLocation).GetSafeNormal2D();
			CurrentMoveVector = MoveDirection;
			UpdateFocusPoint(DeltaTime, CurrentLocation);
			const float DeltaYawForDirection = FindAICharacterDeltaAngleForDesiredDirection(MoveDirection);
			const float SpeedRadio = RotationRateToSpeedRatio.GetRichCurveConst()->Eval(FMath::Abs(DeltaYawForDirection));
			UE_VLOG_UELOG(GetOwner(), LogPathFollowing, Display, TEXT("Spline move to speed scale:%.2f,Speed:%.2f"), SpeedRadio, NavMovementInterface->GetVelocityForNavMovement().Size());
			if (SpeedRadio< MinCanTurnInPlaceSpeedRate)
			{
				//停步
				VMMMovementComponent->StopMovement();
				return;
			}
			FVector XYVelocity = NavMovementInterface->GetVelocityForNavMovement();
			VMMMovementComponent->SetSpeedScale(SpeedRadio);
			if (bDebugSplineMoveTo)
			{
				DebugFollowSegment(CurrentLocation);
			}
		}
		else
		{
			MoveDirection = (CurrentTarget - CurrentLocation).GetSafeNormal2D();
		}
		CurrentMoveInput = MoveDirection;
		if (VMMMovementComponent->IsPathRequestBlocked())
		{
			UE_VLOG_UELOG(GetOwner(), LogNeonAI, Verbose, TEXT("VMMPathFollowing Request is blocked!Mabvbe has tag Input.Block."));
			return;
		}
		if (bStopMovementOnFinish && (MoveSegmentStartIndex >= DecelerationSegmentIndex) && AcceptanceRadius > 0.f)
		{
			FMetaNavMeshPath* MetaNavPath = bIsUsingMetaPath ? Path->CastPath<FMetaNavMeshPath>() : nullptr;
			const int32 LastSegmentEndIndex = Path->GetPathPoints().Num() - 1;
			const bool bFollowingLastSegment = (MoveSegmentEndIndex >= LastSegmentEndIndex);
			const bool bLastPathChunk = (MetaNavPath == nullptr || MetaNavPath->IsLastSection());
			//@FZJ:对当前位置进行一次moveto的判断，防止反复启停
			if (HasReachedDestination(CurrentLocation))
			{
				bIsDecelerating = true;
				CurrentMoveInput = FAISystem::InvalidDirection;
				const FVector PathEnd = GetPathDestination();
				UE_VLOG_ARROW(GetOwner(), LogNeonAI, Log, CurrentLocation, PathEnd, FColor::Red, TEXT("VMMPathFollowing directly Decelerate, PathEnd"));
			}
			else 
			{
				// 修正当前刹车目标终点
				const FVector PathEnd = (bMoveToGoalOnLastSegment && bLastPathChunk && bFollowingLastSegment && DestinationActor.IsValid() && !Path->IsPartial()) ? CurrentTarget : Path->GetEndLocation();
				const FVector::FReal DistToEndSq = FVector::DistSquared(CurrentLocation, PathEnd);
				// xucongwei begin
				float AcceptanceRangeToUse = GetFinalAcceptanceRadius(*Path, OriginalMoveRequestGoalLocation);
				// 检测是否实现了MoveTargetInterface
				if (INeonAIMoveTargetInterface* MoveTargetInterface = Cast<INeonAIMoveTargetInterface>(DestinationActor))
				{
					// 检测是否开启了方向敏感的接受半径
					if (MoveTargetInterface->IsDirectionalAcceptanceEnabled())
					{
						// 叠加方向敏感的接受半径
						AcceptanceRangeToUse += MoveTargetInterface->GetMoveTargetAcceptanceRadiusForActor(GetOwner());
					}
				}
				//@FZJ:如果动画停步距离是100，AcceptableRadius是50，那么需要在距离150的时候开始停步。
				CachedBrakingDistance = VMMMovementComponent->GetAcceptableRadius(true);//这个方法改成了读动画曲线，消耗很低，可以每帧调用，
				if (const bool bShouldDecelerate = DistToEndSq < FMath::Square(CachedBrakingDistance + AcceptanceRangeToUse))
				{
					// 再次检测预测实际的刹车距离
					const float VMMBrakingDistance = VMMMovementComponent->GetAcceptableRadius(false);
					if (DistToEndSq < FMath::Square(VMMBrakingDistance))
					{
						UE_VLOG_BOX(GetOwner(), LogNeonAI, Log, FBox(PathEnd - FVector(20, 20, 20), PathEnd + FVector(20, 20, 20)), FColor::Red, TEXT("VMMPathFollowing Decelerate, PathEnd"));
						UE_VLOG_UELOG(GetOwner(), LogNeonAI, Log, TEXT("VMMPathFollowing Decelerate, CurrentDistance %.2f, CachedBrakingDistance: %.2f AcceptanceRangeToUse %.2f"),
							FMath::Sqrt(DistToEndSq), CachedBrakingDistance, AcceptanceRangeToUse);
						bIsDecelerating = true;
						CurrentMoveInput = FAISystem::InvalidDirection;
					}
				}
			}
		}
		
		VMMMovementComponent->RequestRootMotionMove(CurrentMoveInput);
		PostProcessMove.ExecuteIfBound(this, CurrentMoveInput);
		FVector FinalDestination = GetPathDestination();
		UE_VLOG_BOX(GetOwner(), LogNeonAI, Verbose, FBox(FinalDestination - FVector(20, 20, 0), FinalDestination + FVector(20, 20, 40)), FColor::Blue, TEXT("VMMPathFollowing FinalDestination, %s"), *FinalDestination.ToString());
		UE_VLOG_BOX(GetOwner(), LogNeonAI, Verbose, FBox(CurrentLocation - FVector(20, 20, 20), CurrentLocation + FVector(20, 20, 20)), FColor::Green, TEXT("VMMPathFollowing CurrentLocation, %s"), *CurrentLocation.ToString());
		UE_VLOG_BOX(GetOwner(), LogNeonAI, Verbose, FBox(CurrentTarget - FVector(20, 20, 20), CurrentTarget + FVector(20, 20, 20)), FColor::Red, TEXT("VMMPathFollowing CurrentTarget, %s"), *CurrentTarget.ToString());
		UE_VLOG_ARROW(GetOwner(), LogNeonAI, Verbose, CurrentLocation, CurrentLocation + CurrentMoveInput * 100, FColor::Yellow, TEXT("VMMPathFollowing MoveDirection"));
	}
}

FVector UNeonAIPathFollowingComponent::GetMoveFocus(bool bAllowStrafe) const
{
	return IsUsingVMMMovement() ? GetVMMMoveFocus(bAllowStrafe) : Super::GetMoveFocus(bAllowStrafe);
}

bool UNeonAIPathFollowingComponent::IsUsingVMMMovement() const
{
	if (UNeonCharacterMovementComponentBase* VMMCMC = GetVMMMovementComponent())
	{
		return VMMCMC->bUseVirtualRootMotion;
	}
	return false;
}

UNeonCharacterMovementComponentBase* UNeonAIPathFollowingComponent::GetVMMMovementComponent() const
{
	AAIController* OwnerController = Cast<AAIController>(GetOwner());
	if (ACharacter* Character = OwnerController->GetCharacter())
	{
		return Cast<UNeonCharacterMovementComponentBase>(Character->GetCharacterMovement());
	}
	return nullptr;
}

FVector UNeonAIPathFollowingComponent::GetVMMMoveFocus(bool bAllowStrafe) const
{
	FVector MoveFocus = FVector::ZeroVector;
	if (bAllowStrafe && DestinationActor.IsValid())
	{
		MoveFocus = DestinationActor->GetActorLocation();
	}
	else if (IsAIUseSplineMoveTo())
	{
		MoveFocus = FocusPoint;
	}
	else
	{
		const FVector CurrentMoveDirection = GetCurrentDirection();
		float FocalPointDistance = UNeonAISettings::GetPtr() ? UNeonAISettings::GetPtr()->FocalPointDistance : 0.f;

		// 根据怪物大小类型获取聚焦点距离
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetVMMCharacter()))
		{
			if (const UNeonAISettings* AISettings = UNeonAISettings::GetPtr())
			{
				if (AISettings->FocalPointDistanceMap.Contains(AICharacter->GetMonsterSizeType()))
				{
					FocalPointDistance = AISettings->FocalPointDistanceMap[AICharacter->GetMonsterSizeType()];
				}
			}
		}
		
		MoveFocus = *CurrentDestination + (CurrentMoveDirection * FocalPointDistance);
	}

	return MoveFocus;
}

void UNeonAIPathFollowingComponent::K2_SetStopMovementOnFinish(bool bStop)
{
	SetStopMovementOnFinish(bStop);
}

bool UNeonAIPathFollowingComponent::K2_IsStopMovementOnFinish() const
{
	return bStopMovementOnFinish;
}

void UNeonAIPathFollowingComponent::ClearRequestStopMovement()
{
	UE_VLOG_UELOG(this, LogNeonAI, VeryVerbose, TEXT("CLEAR REQUEST STOP MOVEMENT"));
	bRequestStopMovement = false;
	RequestStopMovementStayFrame = 0;
	RequestStopMovementDelayFrame = -1;
}

void UNeonAIPathFollowingComponent::SetRequestStopMovementDelayFrame(int32 DelayFrame)
{
	RequestStopMovementDelayFrame = DelayFrame;
}

void UNeonAIPathFollowingComponent::RequestStopMovement(int32 DelayFrame)
{
	UE_VLOG_UELOG(this, LogNeonAI, VeryVerbose, TEXT("REQUEST STOP MOVEMENT, DelayFrame: %d"), DelayFrame);
	SetRequestStopMovementDelayFrame(DelayFrame);
	bRequestStopMovement = true;
}

FVector UNeonAIPathFollowingComponent::GetLastPathDestination() const
{
	return LastPathDestination;
}

bool UNeonAIPathFollowingComponent::ArePointsConnected(const FVector& StartLocation, const FVector& EndLocation) const
{
	if (!GetVMMCharacter())
	{
		return false;
	}

	UNavigationSystemV1* NavigationSystem = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!NavigationSystem)
	{
		return false;
	}
	ANavigationData* NavigationData =
		NavigationSystem->GetDefaultNavDataInstance(FNavigationSystem::ECreateIfEmpty::Create);

	if (!NavigationData)
	{
		return false;
	}

	FPathFindingQuery Query = FPathFindingQuery(GetVMMCharacter(),
		*NavigationData, StartLocation, EndLocation);
	return NavigationSystem->TestPathSync(Query);
}

bool UNeonAIPathFollowingComponent::IsSplinePathValid(/*const USplineComponent* SplineComponent,*/
	float DistanceIncrement) const
{
	UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!NavSystem) return false;

	float CurrentDistanceOnSpline = 0.0f;
	float const TotalSplineLength = NavMeshPathSpline.GetSplineLength();

	FVector CurrentStartPoint = Path->GetStartLocation();
	FNavLocation ReprojectedOutput;
	bool Reprojected = NavSystem->ProjectPointToNavigation(CurrentStartPoint, ReprojectedOutput,
		FVector(1.0f, 1.0f,
			GetVMMCharacter()->GetCharacterMovement()->MaxStepHeight *
			1.5f));

	// Did the projection worked,and is the point connected to last target.
	if (Reprojected)
	{
		CurrentStartPoint = ReprojectedOutput.Location;
	}

	while (CurrentDistanceOnSpline < TotalSplineLength)
	{
		CurrentDistanceOnSpline += FMath::Max(DistanceIncrement, 1.0f);

		FVector CurrentEndPoint = GetLocationAtDistanceAlongSpline(CurrentDistanceOnSpline);

		if (CurrentDistanceOnSpline >= TotalSplineLength)
		{
			CurrentEndPoint = Path->GetEndLocation();
		}

		Reprojected = NavSystem->ProjectPointToNavigation(CurrentEndPoint, ReprojectedOutput,
			FVector(1.0f, 1.0f,
				GetVMMCharacter()->GetCharacterMovement()->MaxStepHeight *
				2.5f));

		if (Reprojected)
		{
			CurrentEndPoint = ReprojectedOutput.Location;
		}
		else
		{
			return false;
		}


		if (!ArePointsConnected(CurrentStartPoint, CurrentEndPoint))
		{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
			if (bDebugSplineMoveTo)
			{
				DrawDebugSphere(GetWorld(), CurrentStartPoint + FVector::UpVector * 100.0f, 7.0f, 12, FColor::Red);
				DrawDebugSphere(GetWorld(), CurrentEndPoint + FVector::UpVector * 100.0f, 7.0f, 12, FColor::Red);
			}
#endif

			return false;
		}

		CurrentStartPoint = CurrentEndPoint;
	}
	return true;
}


bool UNeonAIPathFollowingComponent::IsAIUseSplineMoveTo() const
{
	if (!bEnableSplineMoveTo)
	{
		return false;
	}

	if (GetVMMCharacter() == nullptr || GetVMMCharacter()->GetMesh() == nullptr)
	{
		return false;
	}

	UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetVMMCharacter()->GetMesh()->GetAnimInstance());

	if (AnimInstance == nullptr)
	{
		return false;
	}

	const UVMM_LocomotionData* LocomotionData = AnimInstance->GetLocomotionData();
	if (!LocomotionData )
	{
		return false;
	}

	return LocomotionData->bEnableSplineMove;
}

bool UNeonAIPathFollowingComponent::IsCurrentAngleCanUseSplineMoveTo() const
{
	const float DeltaYawForDirection = FindAICharacterDeltaAngleForDesiredDirection(GetCurrentDirection());
	const float SpeedRadio = RotationRateToSpeedRatio.GetRichCurveConst()->Eval(FMath::Abs(DeltaYawForDirection));
	bool bIsGreaterThanMinAngle = SpeedRadio > MinCanTurnInPlaceSpeedRate;
	return bIsGreaterThanMinAngle;
}

FVector UNeonAIPathFollowingComponent::GetCurrentDistSplineTangent() const
{
	const float InKey = NavMeshPathSpline.GetParameterAtDistance(ProgressDistanceOnSpline);
	return NavMeshPathSpline.EvaluateDerivative(InKey);
}

float UNeonAIPathFollowingComponent::FindAICharacterDeltaAngleForDesiredDirection(const FVector DesiredDirection) const
{
	//寻路朝向的Yaw
	float DirectionForwardYaw = UKismetMathLibrary::MakeRotFromX(DesiredDirection).Yaw;
	FVector ActorForwardDirection = GetVMMCharacter()->GetActorForwardVector();
	//怪物朝向的Yaw
	float ActorForwardYawRotation = UKismetMathLibrary::MakeRotFromX(ActorForwardDirection).Yaw;

	//计算寻路方向与怪物方向的夹角
	return FMath::FindDeltaAngleDegrees(DirectionForwardYaw, ActorForwardYawRotation);

}

void UNeonAIPathFollowingComponent::SetMoveSegment(int32 SegmentStartIndex)
{
	Super::SetMoveSegment(SegmentStartIndex);

	if (IsAIUseSplineMoveTo())
	{
		FVector CurrentTarget = GetCurrentTargetLocation();
		const FNavigationPath* PathInstance = Path.Get();
		int32 EndSegmentIndex = SegmentStartIndex + 1;
		/*const float DeltaYawForDirection = FindAICharacterDeltaAngleForDesiredDirection(GetCurrentDirection());
		const float SpeedRadio = RotationRateToSpeedRatio.GetRichCurveConst()->Eval(FMath::Abs(DeltaYawForDirection));*/
		// Validate PathInstance like in the Pathfollowing component.
		if (PathInstance != nullptr 
			&& PathInstance->GetPathPoints().IsValidIndex(SegmentStartIndex) 
			&& PathInstance->GetPathPoints().IsValidIndex(EndSegmentIndex)
			&& IsCurrentAngleCanUseSplineMoveTo())
		{
			FVector PreviousTarget = PathInstance->GetPathPoints()[MoveSegmentStartIndex];
			const FVector CurrentLocation = NavMovementInterface->GetFeetLocation();

			//if (USplineComponent* Spline = EnhancedAIMovementController->GetSplineMoveToComponent())
			{
				float Dummy;

				// 找到与当前寻路目标点 `CurrentTarget` 在样条（NavMeshPathSpline）上最近的参数（输入键）
				float ClosestTargetInputKey = NavMeshPathSpline.FindNearest(CurrentTarget, Dummy);

				// 使用上面得到的参数在样条上求取对应的世界坐标位置（点）
				FVector ClosestTargetPointOnSpline = NavMeshPathSpline.Evaluate(ClosestTargetInputKey);

				// 将样条参数转换为从样条起点到该参数处的累计距离（沿样条的距离）
				float ClosestTargetDistanceOnSpline = NavMeshPathSpline.GetDistanceAtParameter(ClosestTargetInputKey);

				// 找到 AI 当前所在位置 `CurrentLocation` 在样条上最近的参数
				float ClosestAIInputKey = NavMeshPathSpline.FindNearest(CurrentLocation, Dummy);

				// 将 AI 最近参数转换为沿样条的累计距离（距离标量）
				float ClosestAILocationDistanceOnSpline = NavMeshPathSpline.GetDistanceAtParameter(ClosestAIInputKey);

				// 根据沿样条的距离求取对应的时间/归一化进度（具体含义取决于实现）
				float ClosestAILocationTimeOnSpline = GetTimeAtDistanceAlongSpline(
					ClosestAILocationDistanceOnSpline);


				// We regenerate the spline if
				if (FVector::Distance(LastValidEndPointSpline, CurrentTarget) > RadiusEndPointRegenerateSpline ||
					// New target far from old one
					//||
					FVector::Distance(CurrentTarget, PreviousTarget) < MinSegmentLengthCurvature
					// For small segment that don't require curvature
					|| GetVMMCharacter()->GetVelocity().Length() < 1.0f // Stationary
					|| ClosestTargetDistanceOnSpline < ProgressDistanceOnSpline
					// the new point would go backward on the current spline
					|| FVector::Distance(ClosestTargetPointOnSpline, CurrentTarget) > RadiusEndPointRegenerateSpline
					// The new position is too far from the old spline.
					|| ClosestAILocationTimeOnSpline > 0.8f // AI is close to the end of spline.
					|| ForceRegenerateSplineRepath
					)
				{
					ForceRegenerateSplineRepath = false;
					IsSegmentLongEnoughForCurvature = FVector::Distance(CurrentTarget, PreviousTarget) >=
						MinSegmentLengthCurvature;
					GeneratePathForCurrentSegmentAutomaticMethod(SegmentStartIndex, 1.0f);


					// Locally search a new valid spline by moving the First Tangent Left to Right.
					//if (!IsSplinePathValid(CheckSplineValidDistance))
					//{
					//	bool newValidPathFound = false;

					//	for (int i = 0; i < MaxRegenerateSplineNum; i++)
					//	{
					//		CurrentTrajectoryCurvatureReduction = 1 - ((i + 1.0f) * (1.0f / MaxRegenerateSplineNum));
					//		// Try first side
					//		GeneratePathForCurrentSegmentAutomaticMethod(SegmentStartIndex, CurrentTrajectoryCurvatureReduction);
					//		if (IsSplinePathValid(CheckSplineValidDistance))
					//		{
					//			newValidPathFound = true;
					//			break;
					//		}

					//		// Try to invert the first tangent
					//		SetTangentAtSplinePoint(
					//			0, GetTangentAtSplinePoint(0) * -1.0f);
					//		if (IsSplinePathValid(CheckSplineValidDistance))
					//		{
					//			newValidPathFound = true;
					//			break;
					//		}
					//	}
					//	if (!newValidPathFound)
					//	{
					//		CurrentTrajectoryCurvatureReduction = 0;
					//		GeneratePathForCurrentSegmentAutomaticMethod(SegmentStartIndex, 0.0f);
					//	}
					//}
					OldDirection = GetCurrentDirection();
					ProgressDistanceOnSpline = 0;
					CurrentSplineLength = NavMeshPathSpline.GetSplineLength();
					/*NextTimeSwitchSpeed = 0;
					CurrentTimerSwitchSpeed = 0;*/
					//CurrentSegmentZigZagIntensity = FMath::RandRange(MinZigZagIntensity, MaxZigZagIntensity);
				}
				else
				{
					// We don't regenerate here just change the end point of the spline (Makes following smoother).
					if (NavMeshPathSpline.GetNumControlPoints() >= 1)
					{
						SetLocationAtSplinePoint(1, CurrentTarget, true);
					}
				}
				LastValidEndPointSpline = CurrentTarget;
			}
		}
		else
		{
			//spline失败，进行原地转身
			UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Display,
				NavMovementInterface->GetFeetLocation(),
				GetCurrentTargetLocation(),
				FColor::Red,
				TEXT("Angle is so big , Cant spline move to ,ready to turn in palace ")
				);
		}
	}
}

void UNeonAIPathFollowingComponent::GeneratePathForCurrentSegmentAutomaticMethod(int32 SegmentStartIndex, float TangentScaleMultiplier)
{
	// Cache important values
	FVector SegmentEndLocation = GetCurrentTargetLocation();
	const FNavigationPath* PathInstance = Path.Get();
	FVector SegmentStartLocation = PathInstance->GetPathPoints()[MoveSegmentStartIndex];

	// Reset the spline target position as the end of previous segment.
	SplineTargetPosition = SegmentStartLocation;

	//寻路片段长度
	const float SegmentLength = FVector::Distance(SegmentEndLocation, SegmentStartLocation);
	//寻路方向
	FVector SegmentDirection = GetCurrentDirection().GetSafeNormal();
	//怪物前方朝向
	FVector ActorForwardDirection = GetVMMCharacter()->GetActorForwardVector();
	//怪物右方朝向
	FVector ActorRightDirection = GetVMMCharacter()->GetActorRightVector();
	//寻路朝向的Yaw
	float DirectionForwardYaw = UKismetMathLibrary::MakeRotFromX(SegmentDirection.GetSafeNormal()).Yaw;
	//怪物朝向的Yaw
	float ActorForwardYawRotation = UKismetMathLibrary::MakeRotFromX(ActorForwardDirection).Yaw;
	//当前位置
	FVector TesCurrentLocation = NavMovementInterface->GetFeetLocation();
	//默认朝前看
	CurrentMoveVector = ActorForwardDirection;
	FocusPoint = TesCurrentLocation + CurrentMoveVector * GetVMMAIFocusDistance();
	// 把寻路片段加入
	NavMeshPathSpline.Reset();
	int32 CurrentPointIndex = 0;

	AddPointToNavMeshPathSpline(SegmentStartLocation);
	NavMeshPathSpline.SetSplinePointType(CurrentPointIndex, EInterpCurveMode::CIM_CurveAuto);



	//计算寻路方向与怪物方向的夹角
	//float NewSegmentActorAlignment = 1.0f - FMath::Clamp(
	//	FMath::Abs(FMath::FindDeltaAngleDegrees(DirectionForwardYaw, ActorForwardYawRotation)) / 180.0f, 0.0f, 1.0f);


	//// 计算两个垂直于寻路方向的方向
	//FVector PerpendicularSegmentDirection = FVector(-SegmentDirection.Y, SegmentDirection.X, 0).GetSafeNormal();
	//FVector PerpendicularSegmentOppositeDirection = (PerpendicularSegmentDirection * -1.0f).GetSafeNormal();

	////分别计算两个垂直方向跟怪物前方的夹角
	//float PerpendicularSegmentDirectionDeltaAngle = FMath::FindDeltaAngleDegrees(UKismetMathLibrary::MakeRotFromX(PerpendicularSegmentDirection).Yaw,
	//	ActorForwardYawRotation);
	//float PerpendicularSegmentOppositeDirectionDeltaAngle = FMath::FindDeltaAngleDegrees(
	//	UKismetMathLibrary::MakeRotFromX(PerpendicularSegmentOppositeDirection).Yaw, ActorForwardYawRotation);

	//FVector SelectedPerpendicularSegmentDirection;
	////找到一个最小的夹角
	//if (FMath::Abs(PerpendicularSegmentDirectionDeltaAngle) < FMath::Abs(PerpendicularSegmentOppositeDirectionDeltaAngle))
	//{
	//	SelectedPerpendicularSegmentDirection = PerpendicularSegmentDirection;
	//}
	//else
	//{
	//	SelectedPerpendicularSegmentDirection = PerpendicularSegmentOppositeDirection;
	//}

	//// 对齐方式会影响切线缩放，当AI与新线段完全对齐时，我们不希望创建出曲线（那样看起来会不自然）。
	//// 正切缩放的乘数被用于从上述函数中进行局部搜索，以找到仍然存在于导航网格上的最高曲率。
	//float TangentScale = SegmentLength * TrajectoryCurvature * (1 - NewSegmentActorAlignment) * TangentScaleMultiplier;

	// U-turn.
	// 当AI与下一段对齐程度越高时，它就越试图保持其前进方向，
	// 而当它与下一段方向相反时，它就会尝试沿垂直于该段的方向进行U型转弯。
	//一开始默认朝前方
	FVector TangentDirection = ActorForwardDirection;/*FMath::Lerp(SelectedPerpendicularSegmentDirection,
		ActorForwardDirection, FMath::Max(0.2f, NewSegmentActorAlignment));*/
		//从起点开始模拟CMC的移动：一边走一边旋转，计算出路径点，并保证都在navmesh上面。
	//const float Time = RotationTimeCurve.GetRichCurveConst()->GetNumKeys()>0 ?  RotationTimeCurve.GetRichCurveConst()->Eval(SegmentLength) : (SegmentLength/RealMaxSpeed);
	const float AverageSpeed = RealMaxSpeed;// SegmentLength / Time;
	const float RotateRate = RotationRateCurve.GetRichCurveConst()->Eval(SegmentLength);
	FVector TesCurrentDirection = ActorForwardDirection;
	float SectionLength = AverageSpeed * SimulateDeltaTime;
	FVector FirstTagent = TangentDirection * SectionLength;
	// Set the first tangent spline
	SetTangentAtSplinePoint(CurrentPointIndex, FirstTagent);
	UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Display,
		SegmentStartLocation,
		SegmentStartLocation + FirstTagent,
		FColor::Orange,
		TEXT("Segment Start -AvgSpeed:%.2f,RotRate:%.2f,SegLength:%.2f"), 
		AverageSpeed,
		RotateRate,
		SegmentLength);

	float DsitToDestSquared;
	bool PingPongNum = 0;
	FVector LastSection;
	float LastDotValue = -1;
	float CosValue = UKismetMathLibrary::DegCos(BreakSplineGenerateMinAngle);
	do
	{
		FVector TestTargetDirection = (SegmentEndLocation - TesCurrentLocation).GetSafeNormal2D();
		float DotValue = FVector::DotProduct(TesCurrentDirection, TestTargetDirection);
		//DotValue只能变大不能变小，要么已经转向到直线可以到达，要么就是已经开始歪了，做个保险直接跳出
		if (DotValue > CosValue || DotValue < LastDotValue)
		{
			break;
		}
		LastDotValue = DotValue;
		CurrentPointIndex++;
		const float RotationRateMulitiply = RotationRateMulitiplyCurve.GetRichCurveConst()->Eval((SegmentEndLocation - TesCurrentLocation).Length());
		const float UsedRotationRate = RotateRate * RotationRateMulitiply;
		TesCurrentDirection = UKismetMathLibrary::RInterpTo_Constant(
			TesCurrentDirection.Rotation(),
			TestTargetDirection.Rotation(),
			SimulateDeltaTime,
			UsedRotationRate).Vector();
		FVector SectionVector = TesCurrentDirection * SectionLength;
		//算出旋转的角度
		FVector LastLocation = TesCurrentLocation;
		TesCurrentLocation = LastLocation + SectionVector;
		//测试是否在navmesh上，如果不在，则跳过弧线计算，直接朝end移动
		if (UNavigationSystemV1* NavigationSystem = UNavigationSystemV1::GetCurrent(GetWorld()))
		{
			FNavLocation NavOutLocationClose;
			// Re project point on navmesh.
			bool Reprojected = NavigationSystem->ProjectPointToNavigation(TesCurrentLocation, NavOutLocationClose,
				FVector(MinDistanceIncrementAlongSpline, MinDistanceIncrementAlongSpline,1000.f), &GetVMMCharacter()->GetNavAgentPropertiesRef());
			// Did the projection worked,and is the point connected to last target.
			if (Reprojected)
			{
				TesCurrentLocation = NavOutLocationClose.Location;
			}
			else
			{
				SectionVector = TestTargetDirection * SectionLength;
				TesCurrentLocation = LastLocation + SectionVector;
			}
		}
		else
		{
			SectionVector = TestTargetDirection * SectionLength;
			TesCurrentLocation = LastLocation + SectionVector;
		}
		AddPointToNavMeshPathSpline(TesCurrentLocation);
		NavMeshPathSpline.SetSplinePointType(CurrentPointIndex, EInterpCurveMode::CIM_CurveAuto);
		if (CurrentPointIndex > 1)
		{
			//取个平均的方向
			FVector SectionTagent = (SectionVector + LastSection) / 2.f;
			SetTangentAtSplinePoint(CurrentPointIndex - 1, SectionTagent);
			//算出每个点的朝向
			UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Display,
				LastLocation,
				LastLocation + SectionTagent,
				FColor::Orange,
				TEXT("Segment (%d) Tagent"),
				CurrentPointIndex - 1);
		}
		LastSection = SectionVector;
		PingPongNum = !PingPongNum;
		//星星连成一条线！
		UE_VLOG_SEGMENT(GetOwner(), LogPathFollowing, Display,
			LastLocation,
			TesCurrentLocation,
			PingPongNum ? FColor::Red : FColor::Green,
			TEXT("Segment (%d):RotationRate:%.2f"),
			CurrentPointIndex,
			UsedRotationRate);

		
		DsitToDestSquared = FVector::DistSquared(TesCurrentLocation, SegmentEndLocation);

	} while (DsitToDestSquared > SectionLength * SectionLength);
	
	CurrentPointIndex++;
	FVector EndSegmentTagent = SegmentEndLocation - TesCurrentLocation;
	FVector SectionTagent = (EndSegmentTagent + LastSection) / 2.f;
	SectionTagent = SectionTagent.GetClampedToMaxSize(SectionLength);
	SetTangentAtSplinePoint(CurrentPointIndex - 1, SectionTagent);
	UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Display,
		TesCurrentLocation,
		TesCurrentLocation + SectionTagent,
		FColor::Orange,
		TEXT("Segment (%d) Tagent"),
		CurrentPointIndex - 1);

	AddPointToNavMeshPathSpline(SegmentEndLocation);


	if (PathInstance->GetPathPoints().IsValidIndex(SegmentStartIndex + 2))
	{
		//如果之后还有第二个点，就继续预测
		const FVector NextTarget = PathInstance->GetPathPoints()[SegmentStartIndex + 2];
		FVector NextSegmentDirection = (SegmentEndLocation - NextTarget);
		float NextSegmentLength = NextSegmentDirection.Length();

		// We inverse the direction the of next segment to set it as tangent.
		FVector SecondTangentDirection = NextSegmentDirection * -1.0f;
		//float SecondTangentScale = NextSegmentLength;// *TrajectoryCurvature* TangentScaleMultiplier;
		NavMeshPathSpline.SetSplinePointType(1, EInterpCurveMode::CIM_CurveAuto);
		EndSegmentTagent += SecondTangentDirection;
		EndSegmentTagent /= 2.f;
	}
	SetTangentAtSplinePoint(CurrentPointIndex, EndSegmentTagent);
	NavMeshPathSpline.SetSplinePointType(CurrentPointIndex, EInterpCurveMode::CIM_CurveAuto);
	UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Display,
		SegmentEndLocation,
		SegmentEndLocation + EndSegmentTagent,
		FColor::Orange,
		TEXT("Segment (%d)end "),
		CurrentPointIndex
	);


	// Zero all tangents because segment is not long enough.
	if (!IsSegmentLongEnoughForCurvature)
	{
		SetTangentAtSplinePoint(0, FVector::ZeroVector);
		SetTangentAtSplinePoint(1, FVector::ZeroVector);
	}

	NavMeshPathSpline.UpdateSpline();
	SplineTargetPosition = SegmentStartLocation;
}

#pragma region SplineTool

void UNeonAIPathFollowingComponent::SetLocationAtSplinePoint(int32 PointIndex, const FVector& InLocation, bool bUpdateSpline)
{
	const int32 NumPoints = NavMeshPathSpline.GetNumControlPoints();

	if ((PointIndex >= 0) && (PointIndex < NumPoints))
	{
		NavMeshPathSpline.SetLocation(PointIndex, InLocation);

		if (bUpdateSpline)
		{
			NavMeshPathSpline.UpdateSpline();
		}
	}
}

float UNeonAIPathFollowingComponent::GetDistanceAlongSplineAtLocation(const FVector& InLocation) const
{
	float Dummy;

	const float Key =  NavMeshPathSpline.FindNearest(InLocation, Dummy);

	return NavMeshPathSpline.GetDistanceAtParameter(Key);

}



float UNeonAIPathFollowingComponent::GetSafeDistanceAlongSplineAtLocation(const FVector& InLocation) const
{
	float Result;
	float CurrentDist = GetDistanceAlongSplineAtLocation(InLocation);
	float PreviousDist = 0;
	for (int32  i = 1; i < NavMeshPathSpline.GetNumControlPoints(); i++)
	{
		//const float Key = i / NavMeshPathSpline.GetNumControlPoints();
		float DistForIndex = GetDistanceAlongSplineAtLocation(NavMeshPathSpline.GetLocation(i));
		if (CurrentDist > PreviousDist && CurrentDist < DistForIndex)
		{//去下一个，不能走回头路
			//if ((CurrentDist - PreviousDist) < (DistForIndex - CurrentDist))
			{
				Result = DistForIndex;
			}
		}
		PreviousDist = DistForIndex;
	}

	return Result;
}

float UNeonAIPathFollowingComponent::GetTimeAtDistanceAlongSpline(float Distance) const
{
	const int32 NumPoints = NavMeshPathSpline.GetNumControlPoints();

	if (NumPoints < 2)
	{
		return 0.0f;
	}

	float Param =  NavMeshPathSpline.GetParameterAtDistance(Distance);
	return UE::Geometry::FInterval1f(0.f, 1.f).Interpolate(UE::Geometry::FInterval1f(0, NumPoints).GetT(Param));
}

FVector UNeonAIPathFollowingComponent::GetLocationAtDistanceAlongSpline(float Distance) const
{

	const float Param = NavMeshPathSpline.GetParameterAtDistance(Distance);
	return NavMeshPathSpline.Evaluate(Param);
}

void UNeonAIPathFollowingComponent::UpdateSpineControllerTarget(const float DeltaTime)
{
	const FVector CurrentTarget = GetCurrentTargetLocation();
	if (IsAIUseSplineMoveTo() && NavMeshPathSpline.GetNumControlPoints()>0)
	{
		const FVector CurrentLocation = NavMovementInterface->GetFeetLocation();
		FVector XYVelocity = NavMovementInterface->GetVelocityForNavMovement();
		const float VelocitySize = XYVelocity.Length();
		const float NextDeltaDist = FMath::Max(VelocitySize * DeltaTime, MinDistanceIncrementAlongSpline);
		//float CurrentNormalizedVelocity = FMath::Clamp(VelocitySize / RealMaxSpeed, 0.0f, 1.0f);
		// 先计算当前的distance
		float PreciseSplineDistance = GetDistanceAlongSplineAtLocation(
			CurrentLocation);
		FVector CurrentLocationNoZ = FVector(CurrentLocation.X, CurrentLocation.Y, 0);
		FVector CurrentLocationOnSplineNoZ = FVector(SplineTargetPosition.X, SplineTargetPosition.Y, 0);
		float DistanceToTargetOnSpline = FVector::Distance(CurrentLocationOnSplineNoZ, CurrentLocationNoZ);

		//沿着spline预测下一个点的位置
		// 先判断离spline近不近
		if (DistanceToTargetOnSpline < NextDeltaDist)
		{
			ProgressDistanceOnSpline += NextDeltaDist;

			SplineTargetPosition = GetPointOnSpline(ProgressDistanceOnSpline, CurrentLocation.Z);

		}// 如果有点远，尝试回归spline
		//如果速度比较小，说明碰到其他物体，比如怪物，人物，墙面之类的。就直接朝下个点移动。
		//else if (VelocitySize < MinVelocitySizeSkipSplinePoint)
		//{
		//	float NewProgressDistanceOnSpline = GetSafeDistanceAlongSplineAtLocation(CurrentLocation);
		//	/*float NewProgressDistanceOnSpline = ProgressDistanceOnSpline + (DistanceIncrementSpline +
		//		CurrentNormalizedVelocity * VelocityBoostDistanceIncrementSpline) * DeltaTime;*/
		//	FVector NewSplineTargetPosition = GetPointOnSpline(NewProgressDistanceOnSpline, -1);
		//	FVector NewCurrentLocationOnSplineNoZ =
		//		FVector(NewSplineTargetPosition.X, NewSplineTargetPosition.Y, 0);

		//	// Just increment if not too far from AI location.
		//	/*if (FVector::Distance(CurrentLocationNoZ, NewCurrentLocationOnSplineNoZ) <
		//		MaxDistanceProgressOnSplineWhenBlocked)*/
		//	{
		//		ProgressDistanceOnSpline = NewProgressDistanceOnSpline;
		//		SplineTargetPosition = NewSplineTargetPosition;
		//	}
		//}
		// If the projected AI position on the spline is further on the spline we skip all the in between points on spline. (so the AI don't go back on missing points) 
		else if ((PreciseSplineDistance - ProgressDistanceOnSpline) > MinDistanceSkip)
		{
			//防止往回走 
			ProgressDistanceOnSpline = PreciseSplineDistance;
			//这就得检测nav mesh了
			SplineTargetPosition = GetPointOnSpline(ProgressDistanceOnSpline, CurrentLocation.Z);
		}

		// The spline has reach the end here = If distance > Length + Use Normal MoveVelocity (directly to end of segment)
		if (ProgressDistanceOnSpline >= CurrentSplineLength)
		{
			// End of segment
			SplineTargetPosition = CurrentTarget;
		}
		if(bDebugSplineMoveTo)
		{
#if ENABLE_VISUAL_LOG

			UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Verbose,
				CurrentLocation,
				SplineTargetPosition,
				FColor::Purple,
				TEXT("CurrentMoveTarget"));
#endif // ENABLE_VISUAL_LOG

		}

		
	}
	else
	{
		SplineTargetPosition = CurrentTarget;

	}

}



FVector UNeonAIPathFollowingComponent::GetPointOnSpline(float Distance, float OverrideZ) const
{
	// Find new target point.
	FVector ReturnPointOnSpline = GetLocationAtDistanceAlongSpline(
		Distance);

	if (OverrideZ != -1)
	{
		if (UNavigationSystemV1* NavigationSystem = UNavigationSystemV1::GetCurrent(GetWorld()))
		{
			FNavLocation NavOutLocationClose;
			// Re project point on navmesh.
			bool Reprojected = NavigationSystem->ProjectPointToNavigation(ReturnPointOnSpline, NavOutLocationClose,
				FVector(MinDistanceIncrementAlongSpline, MinDistanceIncrementAlongSpline, 100.f));
			// Did the projection worked,and is the point connected to last target.
			if (Reprojected)
			{
				ReturnPointOnSpline = NavOutLocationClose.Location;
			}
		}
	}
	return ReturnPointOnSpline;
}

void UNeonAIPathFollowingComponent::ResetFocusPoint(const FVector CurrentLocation)
{
	TargetFocusPoint = CurrentLocation + GetVMMCharacter()->GetActorForwardVector() *
		GetVMMAIFocusDistance();
}

void UNeonAIPathFollowingComponent::UpdateFocusPoint(float DeltaTime, FVector CurrentLocation)
{
	// We set the focus point as target when never initialized
	if (CurrentMoveVector.IsZero())
	{
		ResetFocusPoint(CurrentLocation);
	}
	else
	{
		//if (!OrientToImpulse)
		{
			TargetFocusPoint = CurrentLocation + CurrentMoveVector.GetSafeNormal() *
				GetVMMAIFocusDistance();
		}
		/*else
		{
			TargetFocusPoint = CurrentLocation + (CurrentMoveVector + CurrentImpulseForce).GetSafeNormal() *
				GetVMMAIFocusDistance();
		}*/
	}

	//if (FocusPoint.IsZero())
	{
		FocusPoint = TargetFocusPoint;
	}
	/*else
	{
		FVector TargetFocusVector = (TargetFocusPoint - CurrentLocation).GetSafeNormal();
		FVector CurrentFocusVector = (FocusPoint - CurrentLocation).GetSafeNormal();
		FVector InterpolatedFocusVector = InterpVectorByRotation(CurrentFocusVector, TargetFocusVector,
			RotationRateToSpeedRatio.GetRichCurveConst()->Eval(
				XYVelocity.Length()),
			DeltaTime).GetSafeNormal();
		FocusPoint = CurrentLocation + InterpolatedFocusVector * GetVMMAIFocusDistance();
	}*/

	UpdateMoveFocus();
}


float UNeonAIPathFollowingComponent::GetVMMAIFocusDistance() const
{
	float FocalPointDistance = UNeonAISettings::GetPtr() ? UNeonAISettings::GetPtr()->FocalPointDistance : 0.f;
	// 根据怪物大小类型获取聚焦点距离
	if (const ANeonAICharacter * AICharacter = Cast<ANeonAICharacter>(GetVMMCharacter()))
	{
		if (const UNeonAISettings* AISettings = UNeonAISettings::GetPtr())
		{
			if (AISettings->FocalPointDistanceMap.Contains(AICharacter->GetMonsterSizeType()))
			{
				return AISettings->FocalPointDistanceMap[AICharacter->GetMonsterSizeType()];

			}
		}
	}
	return FocalPointDistance;
}

FVector UNeonAIPathFollowingComponent::InterpVectorByRotation(const FVector& Current, const FVector& Target, float InterpSpeed, float DeltaTime)
{
	FVector CurrentNormalized = Current.GetSafeNormal();
	FVector TargetNormalized = Target.GetSafeNormal();

	FQuat CurrentRotation = FQuat::FindBetweenNormals(FVector::ForwardVector, CurrentNormalized);
	FQuat TargetRotation = FQuat::FindBetweenNormals(FVector::ForwardVector, TargetNormalized);

	FQuat InterpRotation = FMath::QInterpTo(CurrentRotation, TargetRotation, DeltaTime, InterpSpeed);

	FVector InterpVector = InterpRotation.RotateVector(FVector::ForwardVector);
	InterpVector.Normalize();
	return InterpVector * Target.Length();
}


void UNeonAIPathFollowingComponent::DebugFollowSegment(FVector CurrentLocation) const
{
	if (!bDebugSplineMoveTo)
	{
		return;
	}
#if ENABLE_VISUAL_LOG

	if (bDebugAppliedForces)
	{

		UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Verbose, 
			CurrentLocation + FVector::UpVector * 25.f, 
			CurrentLocation + CurrentMoveVector * 50.f * DebugScale + FVector::UpVector * 25.f,
			FColor::Green,
			TEXT("CurrentMoveVector"));
		/*DrawDebugDirectionalArrow(GetWorld(), CurrentLocation + FVector::UpVector * 100.0f, CurrentLocation
			+ CurrentMoveVector * 0.5f * DebugScale + FVector::UpVector * 100.0f, 4, FColor::Green,
			false, -1, 0, 8 );*/
	}

	if (bDebugDesiredRotation)
	{
		FVector FocusPointDir = (FocusPoint - CurrentLocation).GetSafeNormal();

		UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Verbose,
				CurrentLocation + FVector::UpVector * 50.0f,
				CurrentLocation + FocusPointDir * 150.0f * DebugScale + FVector::UpVector * 50.0f,
				FColor::Yellow,
				TEXT("FocusPointDir"));
		//DrawDebugDirectionalArrow(GetWorld(), CurrentLocation + FVector::UpVector * 100.0f,
		//	CurrentLocation + FocusPointDir * 150.0f * DebugScale + FVector::UpVector * 100.0f, 4 * DebugScale,
		//	FColor::Yellow,
		//	false, -1, 0, 8);

		FVector TargetFocusPointDir = (TargetFocusPoint - CurrentLocation).GetSafeNormal();

		UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Verbose,
			CurrentLocation + FVector::UpVector * 100.0f,
			CurrentLocation + TargetFocusPointDir * DebugScale * 200.0f + FVector::UpVector * 100.0f,
			FColor::Blue,
			TEXT("TargetFocusPointDir"));

		//DrawDebugDirectionalArrow(GetWorld(), CurrentLocation + FVector::UpVector * 100.0f,
		//	CurrentLocation + TargetFocusPointDir * DebugScale * 150.0f + FVector::UpVector * 100.0f, 4 * DebugScale,
		//	FColor::Blue,
		//	false, -1, 0, 8);
	}

	if (bDebugPredictedTrajectory)
	{
		DrawDebugPredictedTrajectory();
	}

	DrawDebugSphere(GetWorld(), SplineTargetPosition, ReachRadiusOnSpline, 12, FColor::Emerald,
		false, -1, 0, 1);
#endif // 
}

void UNeonAIPathFollowingComponent::DrawDebugPredictedTrajectory() const
{
	float DebugProgression = 0.0f;
	// Line Every 25cm.
	const float DebugDistanceStep = 25.0f;
	FVector OldSplineDebugPoint = GetPointOnSpline(DebugDistanceStep, -1);
	DebugProgression += DebugDistanceStep;

	FColor SplineDebugColor = FColor::Yellow;

	while (DebugProgression < CurrentSplineLength)
	{
		FVector NewSplineDebugPoint =
			GetPointOnSpline(DebugProgression, -1 );
		UE_VLOG_ARROW(GetOwner(), LogPathFollowing, Verbose,
			OldSplineDebugPoint, // + FVector::UpVector * 50.0f,
			NewSplineDebugPoint,
			SplineDebugColor,
			TEXT("%.1f"),DebugProgression);
		//DrawDebugLine(GetWorld(), OldSplineDebugPoint, // + FVector::UpVector * 50.0f,
		//	NewSplineDebugPoint //+ FVector::UpVector * 50.0f
		//	, SplineDebugColor, false, -1, 0, 4 * DebugScale);
		DebugProgression += DebugDistanceStep;
		OldSplineDebugPoint = NewSplineDebugPoint;
	}
}

void UNeonAIPathFollowingComponent::AddPointToNavMeshPathSpline(const FVector& Position)
{
	const float InKey = NavMeshPathSpline.GetNumControlPoints() > 0
		? NavMeshPathSpline.GetParameterAtIndex(NavMeshPathSpline.GetNumControlPoints() - 1) + 1.0f
		: 0.0f;

	FSplinePoint NewPoint;
	NewPoint.InputKey = InKey;	
	NewPoint.Position = Position;
	NewPoint.ArriveTangent = FVector::ZeroVector;
	NewPoint.LeaveTangent = FVector::ZeroVector;
	NewPoint.Rotation = FQuat::Identity.Rotator();
	NewPoint.Scale = FVector(1.f);
	NewPoint.Type = ESplinePointType::Curve;
	NavMeshPathSpline.AddPoint(NewPoint);

}

FVector UNeonAIPathFollowingComponent::GetTangentAtSplinePoint(int32 PointIndex) const
{
	if (NavMeshPathSpline.GetNumControlPoints() == 0)
	{
		return FVector::ForwardVector; // from legacy DummyPointPosition
	}
	const FVector Tangent =  NavMeshPathSpline.GetOutTangent(PointIndex);

	return  Tangent;
}

void UNeonAIPathFollowingComponent::SetTangentAtSplinePoint(int32 PointIndex, const FVector& InTangent)
{
	NavMeshPathSpline.SetInTangent(PointIndex, InTangent);
	NavMeshPathSpline.SetOutTangent(PointIndex, InTangent);
}
#pragma endregion SplineTool

void UNeonAIPathFollowingComponent::TickRequestStopMovement(float DeltaTime)
{
	// 应用延迟的停步效果
	if (bRequestStopMovement)
	{
		RequestStopMovementStayFrame++;

		bool bShouldStopMovement = true;

		if (RequestStopMovementDelayFrame > 0)
		{
			// 等待设置的停步延迟时间
			if (RequestStopMovementStayFrame < RequestStopMovementDelayFrame)
			{
				bShouldStopMovement = false;
			}
		}
		else if (const UNeonAISettings* AISettings = UNeonAISettings::GetPtr())
		{
			// 使用默认的停步延迟时间
			if (RequestStopMovementStayFrame < AISettings->StopMovementDelayFrame)
			{
				bShouldStopMovement = false;
			}
		}

		UE_VLOG_UELOG(this, LogNeonAI, VeryVerbose, TEXT("REQUEST STOP MOVEMENT, bShouldStopMovement: %s"), bShouldStopMovement ? TEXT("true") : TEXT("false"))

		if (GetVMMCharacter() && GetVMMCharacter()->IsStopRequestBlocked())
		{
			bShouldStopMovement = false;
			UE_VLOG_UELOG(this, LogNeonAI, VeryVerbose, TEXT("REQUEST STOP MOVEMENT, Blocked by tag"))
		}

		if (bShouldStopMovement)
		{
			ClearRequestStopMovement();
			if (NavMovementInterface.IsValid())
			{
				NavMovementInterface->StopMovementKeepPathing();
			}
			UE_VLOG_UELOG(this, LogNeonAI, VeryVerbose, TEXT("REQUEST STOP MOVEMENT, StopMovementKeepPathing"))
		}
	}
}

void UNeonAIPathFollowingComponent::UpdateMoveFocus()
{
	AAIController* AIOwner = Cast<AAIController>(GetOwner());
	bool bAllowStrafe = AIOwner ? AIOwner->bAllowStrafe : false;
	UE_VLOG_LOCATION(GetOwner(), LogNeonAI, VeryVerbose, GetMoveFocus(bAllowStrafe), 10.f, FColor::Black, TEXT("Old Move Focus"));
	Super::UpdateMoveFocus();
	UE_VLOG_LOCATION(GetOwner(), LogNeonAI, VeryVerbose, GetMoveFocus(bAllowStrafe), 10.f, FColor::White, TEXT("New Move Focus"));
}

float UNeonAIPathFollowingComponent::GetCachedPathLifetimeSeconds()
{
	return FMath::Max(0.0f, UE::NeonAI::PathCacheCVars::PathCacheLifetimeSeconds);
}

float UNeonAIPathFollowingComponent::GetCachedPathLocationTolerance()
{
	return FMath::Max(0.0f, UE::NeonAI::PathCacheCVars::PathCacheLocationTolerance);
}

int32 UNeonAIPathFollowingComponent::GetCachedPathMaxEntries()
{
	return FMath::Max(1, UE::NeonAI::PathCacheCVars::PathCacheMaxEntries);
}

int32 UNeonAIPathFollowingComponent::GetCachedPathMaxFailureRetry()
{
	return FMath::Max(0, UE::NeonAI::PathCacheCVars::PathCacheMaxFailureRetry);
}

bool UNeonAIPathFollowingComponent::IsPathCacheEnabled()
{
	return UE::NeonAI::PathCacheCVars::bEnablePathCache;
}

void UNeonAIPathFollowingComponent::StoreCachedPathResult(const FVector& StartLocation, const FVector& EndLocation, const ANavigationData* NavData, const TSubclassOf<UNavigationQueryFilter>& FilterClass, const FPathFindingResult& Result)
{
	if (!IsPathCacheEnabled() || NavData == nullptr)
	{
		return;
	}

	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : FPlatformTime::Seconds();
	const double ExpireTime = Now + GetCachedPathLifetimeSeconds();

	PathCacheEntries.RemoveAll([Now](const FNeonPathCacheEntry& Entry)
	{
		return Entry.IsExpired(Now);
	});

	const auto IsSameEntry = [&](const FNeonPathCacheEntry& Entry)
	{
		return Entry.NavigationData.Get() == NavData
			&& Entry.FilterClass == FilterClass
			&& FVector::DistSquared(Entry.StartLocation, StartLocation) < FMath::Square(GetCachedPathLocationTolerance())
			&& FVector::DistSquared(Entry.EndLocation, EndLocation) < FMath::Square(GetCachedPathLocationTolerance());
	};

	int32 FoundIndex = INDEX_NONE;
	for (int32 i = 0; i < PathCacheEntries.Num(); ++i)
	{
		if (IsSameEntry(PathCacheEntries[i]))
		{
			FoundIndex = i;
			break;
		}
	}

	if (FoundIndex != INDEX_NONE)
	{
		FNeonPathCacheEntry Entry = PathCacheEntries[FoundIndex];
		PathCacheEntries.RemoveAt(FoundIndex);

		Entry.PathResult = Result;
		Entry.ExpireTime = ExpireTime;
		Entry.FailureCount = Result.IsSuccessful() ? 0 : FMath::Clamp<uint8>(Entry.FailureCount + 1, 0, MAX_uint8);

		PathCacheEntries.Insert(Entry, 0);
		return;
	}

	FNeonPathCacheEntry NewEntry;
	NewEntry.StartLocation = StartLocation;
	NewEntry.EndLocation = EndLocation;
	NewEntry.NavigationData = NavData;
	NewEntry.FilterClass = FilterClass;
	NewEntry.PathResult = Result;
	NewEntry.ExpireTime = ExpireTime;
	NewEntry.FailureCount = Result.IsSuccessful() ? 0 : 1;

	PathCacheEntries.Insert(MoveTemp(NewEntry), 0);

	if (PathCacheEntries.Num() > GetCachedPathMaxEntries())
	{
		PathCacheEntries.SetNum(GetCachedPathMaxEntries());
	}
}

bool UNeonAIPathFollowingComponent::TryGetCachedPathResult(const FVector& StartLocation, const FVector& EndLocation, const ANavigationData* NavData, const TSubclassOf<UNavigationQueryFilter>& FilterClass, FPathFindingResult& OutResult) const
{
	if (!IsPathCacheEnabled() || NavData == nullptr)
	{
		return false;
	}

	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : FPlatformTime::Seconds();
	const float LocationToleranceSq = FMath::Square(GetCachedPathLocationTolerance());

	PathCacheEntries.RemoveAll([Now](const FNeonPathCacheEntry& Entry)
	{
		return Entry.IsExpired(Now);
	});

	for (int32 i = 0; i < PathCacheEntries.Num(); ++i)
	{
		FNeonPathCacheEntry& Entry = PathCacheEntries[i];
		if (Entry.NavigationData.Get() != NavData || Entry.FilterClass != FilterClass)
		{
			continue;
		}

		if (FVector::DistSquared(Entry.StartLocation, StartLocation) > LocationToleranceSq
			|| FVector::DistSquared(Entry.EndLocation, EndLocation) > LocationToleranceSq)
		{
			continue;
		}

		if (!Entry.PathResult.IsSuccessful() && Entry.FailureCount < GetCachedPathMaxFailureRetry())
		{
			return false;
		}

		OutResult = Entry.PathResult;

		// Move to front (LRU)
		if (i > 0)
		{
			FNeonPathCacheEntry FoundEntry = Entry;
			PathCacheEntries.RemoveAt(i);
			PathCacheEntries.Insert(FoundEntry, 0);
		}
		
		return true;
	}

	return false;
}

ANeonCharacterBase* UNeonAIPathFollowingComponent::GetVMMCharacter() const
{
	AAIController* OwnerController = Cast<AAIController>(GetOwner());
	return Cast<ANeonCharacterBase>(OwnerController->GetCharacter());
}

#pragma region PathOptimization

void UNeonAIPathFollowingComponent::OnPathUpdated()
{
	Super::OnPathUpdated();
	if (Path.IsValid() && OffsetFromCornersDistance > 0.0f)
	{
		if (FNavMeshPath* MetaNavPath = Path->CastPath<FNavMeshPath>())
		{
			MetaNavPath->OffsetFromCorners(OffsetFromCornersDistance);
		}
	}
}
#pragma endregion