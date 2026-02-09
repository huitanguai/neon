#include "NeonSquadController.h"
#include "AISystem.h"
#include "AI/NeonAICommon.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "AI/Data/DataAsset/NeonAISquadConfigDataAsset.h"
#include "AI/Squad/StateTree/NeonSquadStateTreeSchema.h"
#include "Containers/Set.h"
#include "NavigationSystem.h"
#include "Base/Character/NeonCharacterBase.h"
#include "NeonSquadManagerSubsystem.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISense_Team.h"
#include "StateTreeExecutionContext.h"
#include "VisualLogger/VisualLogger.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tools/NeonLogSetting.h"

namespace
{
	static const FName SquadBehaviorStateChangedFunctionName(TEXT("OnSquadMemberBehaviorStateChanged"));
	static const FName SquadAuthorityPriorityChangedFunctionName(TEXT("OnSquadMemberAuthorityPriorityChanged"));
}

void UNeonSquadController::Init(int32 InSquadID, const TArray<AActor*>& InMembers)
{
	SquadID = InSquadID;
	AddMembers(InMembers);
}

void UNeonSquadController::ApplyConfigDataAsset(const UNeonAISquadConfigDataAsset* InConfigAsset)
{
	if (!InConfigAsset)
	{
		return;
	}

	InConfigAsset->ApplyConfigToSquadController(*this);
}

void UNeonSquadController::SetControlBackend(ENeonSquadControlBackend InBackend)
{
	if (ControlBackend == InBackend)
	{
		return;
	}

	ControlBackend = InBackend;
	if (ControlBackend == ENeonSquadControlBackend::LegacyCpp)
	{
		StopSquadStateTree();
	}
}

void UNeonSquadController::SetSquadStateTreeReference(FStateTreeReference NewStateTreeReference)
{
	if (SquadStateTreeRef.IsValid())
	{
		FStateTreeReadOnlyExecutionContext Context(this, SquadStateTreeRef.GetStateTree(), SquadStateTreeInstanceData);
		if (Context.GetStateTreeRunStatus() == EStateTreeRunStatus::Running)
		{
			NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("%hs : Trying to change the Squad StateTree on a running instance."), __FUNCTION__);
			return;
		}
	}

	SquadStateTreeRef = MoveTemp(NewStateTreeReference);
}

void UNeonSquadController::StartSquadStateTree()
{
	bIsRunningSquadStateTree = false;

	if (!SquadStateTreeRef.IsValid())
	{
		if (!bHasWarnedInvalidStateTree)
		{
			NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("%hs: Squad StateTree asset is not set."), __FUNCTION__);
			bHasWarnedInvalidStateTree = true;
		}
		return;
	}

	if (!SquadStateTreeRef.GetStateTree()->GetSchema()
		|| !SquadStateTreeRef.GetStateTree()->GetSchema()->GetClass()->IsChildOf(UNeonSquadStateTreeSchema::StaticClass()))
	{
		if (!bHasWarnedInvalidStateTree)
		{
			NEON_UE_LOG(this, LogNeonSquad, Error, TEXT("%hs: Squad StateTree schema is not compatible."), __FUNCTION__);
			bHasWarnedInvalidStateTree = true;
		}
		return;
	}

	FStateTreeExecutionContext Context(*this, *SquadStateTreeRef.GetStateTree(), SquadStateTreeInstanceData);
	Context.SetCollectExternalDataCallback(FOnCollectStateTreeExternalData::CreateStatic(&UNeonSquadStateTreeSchema::CollectExternalData));
	if (!UNeonSquadStateTreeSchema::SetContextRequirements(*this, Context, true))
	{
		if (!bHasWarnedInvalidStateTree)
		{
			NEON_UE_LOG(this, LogNeonSquad, Error, TEXT("%hs: Squad StateTree context requirements failed."), __FUNCTION__);
			bHasWarnedInvalidStateTree = true;
		}
		return;
	}

	const EStateTreeRunStatus CurrentRunStatus = Context.Start(FStateTreeExecutionContext::FStartParameters
		{
			.GlobalParameters = &SquadStateTreeRef.GetParameters()
		});
	bIsRunningSquadStateTree = CurrentRunStatus == EStateTreeRunStatus::Running;
	bIsPausedSquadStateTree = false;

	if (!bIsRunningSquadStateTree)
	{
		UE_VLOG(this, LogNeonSquad, Error, TEXT("%hs: Squad StateTree run failed."), __FUNCTION__);
	}
	else
	{
		bHasWarnedInvalidStateTree = false;
	}
}

void UNeonSquadController::StopSquadStateTree()
{
	if (!bIsRunningSquadStateTree || !SquadStateTreeRef.IsValid())
	{
		return;
	}

	FStateTreeExecutionContext Context(*this, *SquadStateTreeRef.GetStateTree(), SquadStateTreeInstanceData);
	Context.SetCollectExternalDataCallback(FOnCollectStateTreeExternalData::CreateStatic(&UNeonSquadStateTreeSchema::CollectExternalData));
	if (!UNeonSquadStateTreeSchema::SetContextRequirements(*this, Context, true))
	{
		return;
	}

	Context.Stop();
	bIsRunningSquadStateTree = false;
}

void UNeonSquadController::TickSquadStateTree(float DeltaTime)
{
	if (!bIsRunningSquadStateTree)
	{
		StartSquadStateTree();
	}

	if (!bIsRunningSquadStateTree || bIsPausedSquadStateTree)
	{
		return;
	}

	if (!SquadStateTreeRef.IsValid())
	{
		if (!bHasWarnedInvalidStateTree)
		{
			NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("%hs: Trying to tick Squad StateTree with invalid asset."), __FUNCTION__);
			bHasWarnedInvalidStateTree = true;
		}
		return;
	}

	FStateTreeExecutionContext Context(*this, *SquadStateTreeRef.GetStateTree(), SquadStateTreeInstanceData);
	Context.SetCollectExternalDataCallback(FOnCollectStateTreeExternalData::CreateStatic(&UNeonSquadStateTreeSchema::CollectExternalData));
	if (!UNeonSquadStateTreeSchema::SetContextRequirements(*this, Context, false))
	{
		return;
	}

	const EStateTreeRunStatus CurrentRunStatus = Context.Tick(DeltaTime);
	bIsRunningSquadStateTree = CurrentRunStatus == EStateTreeRunStatus::Running;
}

void UNeonSquadController::TickCoreStateTree(float DeltaTime)
{
	TickCoreLogic(DeltaTime);
}

bool UNeonSquadController::HasValidLeader() const
{
	return CurrentLeader != nullptr && !CurrentLeader->IsActorBeingDestroyed();
}

bool UNeonSquadController::IsFormationUpdateAllowedLegacy() const
{
	return bEnableFormationUpdates && ShouldUpdateFormationByBehaviorState();
}

bool UNeonSquadController::IsFormationUpdateAllowed() const
{
	return IsFormationUpdateAllowedLegacy();
}

void UNeonSquadController::Tick(float DeltaTime)
{
	if (ControlBackend == ENeonSquadControlBackend::StateTree)
	{
		TickSquadStateTree(DeltaTime);
		return;
	}

	TickLegacy(DeltaTime);
}

void UNeonSquadController::TickLegacy(float DeltaTime)
{
	TickCoreLogic(DeltaTime);
}

void UNeonSquadController::TickCoreLogic(float DeltaTime)
{
	if (!EnsureLeaderForStateTree())
	{
		return;
	}

	LogSquadSnapshotForStateTree();
	RefreshMemberBehaviorStatesForStateTree();

	const bool bShouldUpdate = IsFormationUpdateAllowedLegacy();
	if (!bShouldUpdate)
	{
		HandleFormationUpdateDisabled();
		return;
	}

	HandleFormationUpdateEnabled(DeltaTime);
}

bool UNeonSquadController::EnsureLeaderForStateTree()
{
	if (!CurrentLeader || CurrentLeader->IsActorBeingDestroyed())
	{
		// 尝试选举新队长
		ElectNewLeader();

		if (!CurrentLeader)
		{
			// 全军覆没或无主，停止逻辑
			SmoothedLeaderSpeed = 0.0f;
			bHasPredictedLeaderLoc = false;
			return false;
		}
	}
	// 重置警告标记，因为我们有合法的队长了
	bHasWarnedNoLeader = false;
	return true;
}

void UNeonSquadController::LogSquadSnapshotForStateTree() const
{
	if (CurrentLeader)
	{
		LogSquadSnapshot(CurrentLeader->GetActorLocation());
	}
}

void UNeonSquadController::RefreshMemberBehaviorStatesForStateTree()
{
	RefreshAllMemberBehaviorStates();
}

void UNeonSquadController::HandleFormationUpdateEnabled(float DeltaTime)
{
	bFormationUpdatesActive = true;
	TickLegacyFormationAndSpeed(DeltaTime);
}

void UNeonSquadController::TickLegacyFormationAndSpeed(float DeltaTime)
{
	UpdateFormationTargetsForStateTree(DeltaTime);
	ApplySpeedMatchForStateTree(DeltaTime);
}

void UNeonSquadController::HandleFormationUpdateDisabled()
{
	if (bFormationUpdatesActive)
	{
		ResetMemberSpeedsToBaseline();
	}
	bFormationUpdatesActive = false;
	bHasLeaderHistory = false;
	SmoothedLeaderSpeed = 0.0f;
	bHasPredictedLeaderLoc = false;
	LastFormationUpdateFrame = TNumericLimits<uint64>::Max();
	LastSpeedMatchFrame = TNumericLimits<uint64>::Max();
}

void UNeonSquadController::SetFormationType(ENeonFormationType NewType)
{
	CurrentFormation = NewType;
}

void UNeonSquadController::SetFormationSpacing(float NewSpacing)
{
	FormationSpacing = NewSpacing;
}

void UNeonSquadController::UpdateFormationTargetsForStateTree(float DeltaTime)
{
	if (!CurrentLeader || !bEnableFormationUpdates)
	{
		return;
	}
	
	const uint64 CurrentFrame = GFrameCounter;
	if (LastFormationUpdateFrame == CurrentFrame)
	{
		return;
	}
	LastFormationUpdateFrame = CurrentFrame;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float CurrentTime = World->GetTimeSeconds();
	const FVector LeaderLoc = CurrentLeader->GetActorLocation();
	const FVector LeaderVel = CurrentLeader->GetVelocity();
	const float LeaderSpeed = GetLeaderSpeed(LeaderVel);
	const float DeltaTimeClamped = FMath::Max(DeltaTime, KINDA_SMALL_NUMBER);

	const float TargetSmoothedSpeed = LeaderSpeed;
	if (!bHasPredictedLeaderLoc)
	{
		SmoothedLeaderSpeed = TargetSmoothedSpeed;
	}
	SmoothedLeaderSpeed = FMath::FInterpTo(SmoothedLeaderSpeed, TargetSmoothedSpeed, DeltaTimeClamped, LeaderPredictSmoothingInterpSpeed);

	const float SpeedAccel = FMath::Abs(LeaderSpeed - SmoothedLeaderSpeed) / DeltaTimeClamped;
	const bool bIsSpeedSpiking = SpeedAccel > LeaderPredictDampAccelThreshold;
	const float PredictTime = FMath::Clamp(
		(LeaderSpeed > 0.f ? SmoothedLeaderSpeed : LeaderSpeed) / FMath::Max(LeaderPredictBaselineSpeed, KINDA_SMALL_NUMBER) * (bIsSpeedSpiking ? LeaderPredictDampFactor : 1.0f),
		FMath::Min(LeaderPredictTimeMin, LeaderPredictTimeMax),
		FMath::Max(LeaderPredictTimeMin, LeaderPredictTimeMax));

	const FVector RawPredictedLeaderLoc = LeaderLoc + LeaderVel * PredictTime;

	if (!bHasPredictedLeaderLoc)
	{
		SmoothedPredictedLeaderLoc = RawPredictedLeaderLoc;
		bHasPredictedLeaderLoc = true;
	}
	else
	{
		FVector Interped = FMath::VInterpTo(SmoothedPredictedLeaderLoc, RawPredictedLeaderLoc, DeltaTimeClamped, LeaderPredictSmoothingInterpSpeed);
		const FVector DeltaPred = Interped - SmoothedPredictedLeaderLoc;
		const float DeltaSize = DeltaPred.Size();
		if (DeltaSize > LeaderPredictMaxJumpDistance)
		{
			Interped = SmoothedPredictedLeaderLoc + DeltaPred * (LeaderPredictMaxJumpDistance / DeltaSize);
		}

		const FVector ForwardDir = LeaderVel.IsNearlyZero() ? CurrentLeader->GetActorForwardVector().GetSafeNormal() : LeaderVel.GetSafeNormal();
		if (!ForwardDir.IsNearlyZero())
		{
			const FVector PrevOffset = SmoothedPredictedLeaderLoc - LeaderLoc;
			const FVector CandidateOffset = Interped - LeaderLoc;
			const float PrevProj = FVector::DotProduct(PrevOffset, ForwardDir);
			const float CandidateProj = FVector::DotProduct(CandidateOffset, ForwardDir);
			const float MinProj = PrevProj - LeaderPredictMaxBackstepPerTick;
			if (CandidateProj < MinProj)
			{
				const float Adjust = MinProj - CandidateProj;
				Interped += ForwardDir * Adjust;
			}
		}

		SmoothedPredictedLeaderLoc = Interped;
	}

	const FVector FormationAnchor = bEnableRelayAnchors ? FMath::Lerp(LeaderLoc, SmoothedPredictedLeaderLoc, RelayAnchorLerpAlpha) : SmoothedPredictedLeaderLoc;
	const bool bTimeGate = (CurrentTime - LastValidationTime > ValidationUpdateInterval);
	const float LeaderDistMoved = bHasLeaderHistory ? FVector::Dist2D(LeaderLoc, LastLeaderCalcLocation) : MAX_flt;
	const float LeaderYawDelta = bHasLeaderHistory ? FMath::Abs(FRotator::NormalizeAxis(CurrentLeader->GetActorRotation().Yaw - LastLeaderCalcRotation.Yaw)) : 180.f;
	const bool bPosGate = LeaderDistMoved > RecalcDistanceThreshold || LeaderYawDelta > RecalcYawThresholdDeg;
	const bool bShouldRecalculate = bTimeGate || bPosGate;

	if (bShouldRecalculate)
	{
		LastValidationTime = CurrentTime;
		LastLeaderCalcLocation = LeaderLoc;
		LastLeaderCalcRotation = CurrentLeader->GetActorRotation();
		bHasLeaderHistory = true;

		FRotator LeaderRot;
		if (LeaderSpeed > 100.0f)
		{
			LeaderRot = LeaderVel.ToOrientationRotator();
			LeaderRot.Pitch = 0.0f;
			LeaderRot.Roll = 0.0f;
		}
		else
		{
			LeaderRot = CurrentLeader->GetActorRotation();
		}

		int32 FormationSlotCounter = 1;
		TSet<int32> OccupiedSlots;
		TMap<int32, FVector> SlotProjectedLocationCache;
		TSet<int32> SlotProjectionFailed;

		for (int32 i = 0; i < Members.Num(); ++i)
		{
			FNeonSquadMemberInfo& MemberInfo = Members[i];
			if (MemberInfo.bIsLeader || !MemberInfo.AgentActor || MemberInfo.AgentActor->IsActorBeingDestroyed())
			{
				continue;
			}

			const int32 BaseSlot = FormationSlotCounter++;
			int32 SelectedSlot = BaseSlot;

			auto TryAssignSlot = [&](int32 CandidateSlot, FVector& OutPos) -> bool
			{
				if (CandidateSlot < 1 || OccupiedSlots.Contains(CandidateSlot))
				{
					return false;
				}

				if (const FVector* CachedPos = SlotProjectedLocationCache.Find(CandidateSlot))
				{
					OutPos = *CachedPos;
					return true;
				}

				if (SlotProjectionFailed.Contains(CandidateSlot))
				{
					return false;
				}

				const FVector LocalOffset = CalculateFormationOffset(CandidateSlot, Members.Num());
				const FVector WorldOffset = LeaderRot.RotateVector(LocalOffset);
				const FVector CandidatePos = FormationAnchor + WorldOffset;
				FVector ProjectedPos;
				if (ProjectToNavMesh(CandidatePos, ProjectedPos))
				{
					SlotProjectedLocationCache.Add(CandidateSlot, ProjectedPos);
					OutPos = ProjectedPos;
					return true;
				}

				SlotProjectionFailed.Add(CandidateSlot);
				return false;
			};

			FVector TargetPos = FVector::ZeroVector;
			bool bHasValidSlot = TryAssignSlot(BaseSlot, TargetPos);
			if (!bHasValidSlot && bEnableSlotReassignment)
			{
				for (int32 Shift = 1; Shift <= SlotReassignmentMaxShift && !bHasValidSlot; ++Shift)
				{
					const int32 ForwardSlot = BaseSlot + Shift;
					if (TryAssignSlot(ForwardSlot, TargetPos))
					{
						bHasValidSlot = true;
						SelectedSlot = ForwardSlot;
						break;
					}

					const int32 BackwardSlot = BaseSlot - Shift;
					if (BackwardSlot > 0 && TryAssignSlot(BackwardSlot, TargetPos))
					{
						bHasValidSlot = true;
						SelectedSlot = BackwardSlot;
						break;
					}
				}
			}

			if (!bHasValidSlot)
			{
				FVector ProjectedPos;
				if (ProjectToNavMesh(LeaderLoc, ProjectedPos))
				{
					TargetPos = ProjectedPos;
				}
				else
				{
					TargetPos = LeaderLoc;
				}
			}

			OccupiedSlots.Add(SelectedSlot);
			MemberInfo.AssignedFormationSlot = SelectedSlot;
			MemberInfo.CachedTargetLocation = TargetPos;
			UE_VLOG_LOCATION(MemberInfo.AgentActor, LogNeonSquad, Verbose, TargetPos, 35.f, FColor::Green, TEXT("Squad slot %d target at %s (anchor %s)"), SelectedSlot, *TargetPos.ToCompactString(), *FormationAnchor.ToCompactString());
		}
	}

	for (int32 i = 0; i < Members.Num(); ++i)
	{
		FNeonSquadMemberInfo& MemberInfo = Members[i];
		if (MemberInfo.bIsLeader || !MemberInfo.AgentActor || MemberInfo.AgentActor->IsActorBeingDestroyed())
		{
			continue;
		}

		if (!IsBehaviorStateAllowed(MemberInfo.CachedBehaviorState))
		{
			continue;
		}

		if (MemberInfo.CachedTargetLocation.IsZero())
		{
			MemberInfo.CachedTargetLocation = MemberInfo.AgentActor->GetActorLocation();
		}

		const float DistToCached = FVector::Dist(MemberInfo.AgentActor->GetActorLocation(), MemberInfo.CachedTargetLocation);
		const bool bPassedMoveThreshold = DistToCached > MoveCommandDistanceThreshold;
		const bool bPassedTimeThreshold = (CurrentTime - MemberInfo.LastMoveCommandTime) > MoveCommandTimeThreshold;
		if (bPassedMoveThreshold || bPassedTimeThreshold)
		{
			UE_VLOG_LOCATION(MemberInfo.AgentActor, LogNeonSquad, Verbose, MemberInfo.CachedTargetLocation, 35.f, FColor::Green, TEXT("Squad move to %s (dist %.2f)"), *MemberInfo.CachedTargetLocation.ToCompactString(), DistToCached);
			INeonSquadMemberInterface::Execute_ReceiveSquadOrder_MoveTo(MemberInfo.AgentActor, MemberInfo.CachedTargetLocation);
			MemberInfo.LastMoveCommandTime = CurrentTime;
		}
	}
}

void UNeonSquadController::ApplySpeedMatchForStateTree(float DeltaTime)
{
	if (!CurrentLeader || !bEnableFormationUpdates)
	{
		return;
	}
	
	const uint64 CurrentFrame = GFrameCounter;
	if (LastSpeedMatchFrame == CurrentFrame)
	{
		return;
	}
	LastSpeedMatchFrame = CurrentFrame;

	UpdateLeaderSpeedScale();

	const FVector LeaderVel = CurrentLeader->GetVelocity();
	const float LeaderSpeed = GetLeaderSpeed(LeaderVel);
	const float PredictSpeed = bHasPredictedLeaderLoc ? SmoothedLeaderSpeed : LeaderSpeed;
	const float PredictTime = FMath::Clamp(
		PredictSpeed / FMath::Max(LeaderPredictBaselineSpeed, KINDA_SMALL_NUMBER),
		FMath::Min(LeaderPredictTimeMin, LeaderPredictTimeMax),
		FMath::Max(LeaderPredictTimeMin, LeaderPredictTimeMax));
	const float LeaderPredictedDistance = LeaderSpeed * PredictTime;

	for (int32 i = 0; i < Members.Num(); ++i)
	{
		FNeonSquadMemberInfo& MemberInfo = Members[i];
		if (MemberInfo.bIsLeader || !MemberInfo.AgentActor || MemberInfo.AgentActor->IsActorBeingDestroyed())
		{
			continue;
		}

		if (MemberInfo.CachedTargetLocation.IsZero())
		{
			MemberInfo.CachedTargetLocation = MemberInfo.AgentActor->GetActorLocation();
		}

		MemberInfo.CatchUpBoostRemaining = FMath::Max(0.0f, MemberInfo.CatchUpBoostRemaining - DeltaTime);
		if (!IsBehaviorStateAllowed(MemberInfo.CachedBehaviorState))
		{
			if (MemberInfo.AgentActor->Implements<UNeonSquadMemberInterface>())
			{
				INeonSquadMemberInterface::Execute_SetSquadMemberMoveSpeedScale(MemberInfo.AgentActor, 1.f);
			}
			continue;
		}

		UpdateMemberSpeed(MemberInfo, MemberInfo.CachedTargetLocation, LeaderSpeed, LeaderPredictedDistance);
	}
}

void UNeonSquadController::UpdateMemberSpeed(FNeonSquadMemberInfo& MemberInfo, const FVector& GoalLocation, float LeaderSpeed, float LeaderPredictedDistance)
{
	if (!MemberInfo.AgentActor)
		return;
		
	// //先拆分“基线速度”和“速度倍率”，避免反复用放缩后的绝对速度做除法导致漂移
	// // 1/8 LYY :这里的接口调用的不对，这里拿到的动画速度已经是速度缩放之前的速度了(当前在播放的动画Sequence的平均速度)
	// const float AgentSpeedScale = MemberInfo.AgentActor->Implements<UNeonSquadMemberInterface>() ?INeonSquadMemberInterface::Execute_GetSquadMemberMoveSpeedScale(MemberInfo.AgentActor) : 1.0f;  
	// const float AgentAbsoluteSpeed = INeonSquadMemberInterface::Execute_GetSquadMemberCurrentAnimationAverageSpeed(MemberInfo.AgentActor);
	// const float BaselineSpeed = FMath::Max(AgentAbsoluteSpeed / FMath::Max(AgentSpeedScale, KINDA_SMALL_NUMBER), KINDA_SMALL_NUMBER);
	
	// 1/8 LYY: 直接拿到的动画速度已经是速度缩放之前的速度了(当前在播放的动画的当帧速度)
	const float BaselineSpeed = MemberInfo.AgentActor->Implements<UNeonSquadMemberInterface>() ?INeonSquadMemberInterface::Execute_GetSquadMemberCurrentAnimationSpeed(MemberInfo.AgentActor) : 1.0f;
	const FVector MemberLoc = INeonSquadMemberInterface::Execute_GetSquadMemberLocation(MemberInfo.AgentActor);
	const float DistToGoal = FVector::Dist(MemberLoc, GoalLocation);

	const float PredictiveBaseline = FMath::Max(LeaderPredictedDistance, PredictiveDistancePadding);
	const float EffectiveDist = FMath::Max(DistToGoal, StopDistanceTolerance);

	// 以队长速度为主导进行速度匹配
	const float LeaderMatchScale = LeaderSpeed > KINDA_SMALL_NUMBER ? LeaderSpeed / BaselineSpeed : 1.0f;
	float SpeedScale = LeaderMatchScale;

	const bool bNeedCatchUp = DistToGoal > CatchUpThreshold;
	if (bNeedCatchUp)
	{
		const float CatchUpRatio = FMath::Clamp((DistToGoal - CatchUpThreshold) / CatchUpThreshold, 0.0f, 1.0f);
		const float CatchUpScale = FMath::Lerp(1.0f, CatchUpSpeedMultiplier, CatchUpRatio);
		SpeedScale *= CatchUpScale;
		if (bEnableCatchUpBoostWindow)
		{
			MemberInfo.CatchUpBoostRemaining = FMath::Max(MemberInfo.CatchUpBoostRemaining, CatchUpBoostDuration);
		}
	}

	const bool bLeaderStillMoving = LeaderSpeed > LeaderMovingSpeedThreshold;
	if (bLeaderStillMoving && DistToGoal < OvershootSlowDistance)
	{
		const float OvershootAlpha = FMath::Clamp(DistToGoal / OvershootSlowDistance, 0.0f, 1.0f);
		const float OvershootScale = FMath::Lerp(OvershootMinScale, 1.0f, OvershootAlpha);
		SpeedScale *= OvershootScale;
	}

	// 保留距离驱动的下限，防止速度完全锁死
	// const float DistanceDrivenScale = EffectiveDist / PredictiveBaseline;
	// SpeedScale = FMath::Max(SpeedScale, DistanceDrivenScale);

	const bool bInBoostWindow = bEnableCatchUpBoostWindow && MemberInfo.CatchUpBoostRemaining > 0.0f;
	// 当前基线速度有问题，不能使用Leader匹配速度
	//const float MaxScale = bInBoostWindow ? FMath::Max(CatchUpBoostMaxScale, LeaderMatchScale) : FMath::Max(SpeedScaleRange.Y, LeaderMatchScale);
	const float MaxScale = bInBoostWindow ? CatchUpBoostMaxScale : SpeedScaleRange.Y;
	SpeedScale = FMath::Clamp(SpeedScale, SpeedScaleRange.X, MaxScale);

	const float DesiredSpeed = BaselineSpeed * SpeedScale;
	// 优先通过“速度倍率”接口下发，保证配速只调整比例，不污染基线速度
	INeonSquadMemberInterface::Execute_SetSquadMemberMoveSpeedScale(MemberInfo.AgentActor, SpeedScale);

	UE_VLOG(MemberInfo.AgentActor, LogNeonSquad, Verbose, TEXT("SpeedMatch dist=%.1f predBase=%.1f base=%.1f leader=%.1f scale=%.2f (leaderScale=%.2f, boost=%.2fs, max=%.2f, overshoot=%d) -> desired=%.1f"),
		DistToGoal, PredictiveBaseline, BaselineSpeed, LeaderSpeed, SpeedScale, LeaderMatchScale, MemberInfo.CatchUpBoostRemaining, MaxScale, bLeaderStillMoving && DistToGoal < OvershootSlowDistance, DesiredSpeed);
}

bool UNeonSquadController::RefreshMemberBehaviorState(FNeonSquadMemberInfo& MemberInfo, bool bDetectCombatTransition)
{
	if (!MemberInfo.AgentActor || !MemberInfo.AgentActor->Implements<UNeonSquadMemberInterface>())
	{
		return false;
	}

	const ENeonAIBehaviorState OldState = MemberInfo.CachedBehaviorState;
	const ENeonAIBehaviorState NewState = INeonSquadMemberInterface::Execute_GetSquadMemberBehaviorState(MemberInfo.AgentActor);
	MemberInfo.CachedBehaviorState = NewState;
	const ENeonAIBehaviorStateGroup NewStateGroup = INeonSquadMemberInterface::Execute_GetSquadMemberBehaviorStateGroup(MemberInfo.AgentActor);
	MemberInfo.CachedBehaviorStateGroup = NewStateGroup;
	if (!bDetectCombatTransition || OldState == NewState)
	{
		return false;
	}

	return OldState != ENeonAIBehaviorState::Combat && NewState == ENeonAIBehaviorState::Combat;
}

void UNeonSquadController::RefreshAllMemberBehaviorStates()
{
	AActor* CombatTriggerActor = nullptr;
	for (FNeonSquadMemberInfo& MemberInfo : Members)
	{
		if (!CombatTriggerActor && RefreshMemberBehaviorState(MemberInfo, true))
		{
			CombatTriggerActor = MemberInfo.AgentActor;
		}
	}

	if (CombatTriggerActor)
	{
		TryBroadcastCombatTeamEvent(CombatTriggerActor);
	}
}

bool UNeonSquadController::ShouldUpdateFormationByBehaviorState() const
{
	if (FormationUpdateStates.Num() == 0)
	{
		return true;
	}

	for (const FNeonSquadMemberInfo& MemberInfo : Members)
	{
		// 有任意队员需要更新，就需要更新整个队伍
		if (IsBehaviorStateAllowed(MemberInfo.CachedBehaviorState))
		{
			return true;
		}
	}

	return false;
}

bool UNeonSquadController::IsBehaviorStateAllowed(ENeonAIBehaviorState InState) const
{
	return FormationUpdateStates.Num() == 0 || FormationUpdateStates.Contains(InState);
}

bool UNeonSquadController::FindCombatTargetFromSquad(AActor*& OutTargetActor, FVector& OutTargetLocation) const
{
	OutTargetActor = nullptr;
	OutTargetLocation = FAISystem::InvalidLocation;

	if (CurrentLeader && TryGetCombatTargetFromMember(CurrentLeader, OutTargetActor, OutTargetLocation))
	{
		return true;
	}

	for (const FNeonSquadMemberInfo& MemberInfo : Members)
	{
		AActor* MemberActor = MemberInfo.AgentActor;
		if (!MemberActor || MemberActor->IsActorBeingDestroyed())
		{
			continue;
		}

		if (TryGetCombatTargetFromMember(MemberActor, OutTargetActor, OutTargetLocation))
		{
			return true;
		}
	}

	return false;
}

bool UNeonSquadController::BroadcastCombatTarget(AActor* TargetActor, const FVector& TargetLocation, bool bMembersOnly, float DistanceBroadcastRange, bool bUpdateRecentCache)
{
	if (!TargetActor)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	AActor* Broadcaster = nullptr;
	float BroadcastRange = 0.0f;
	if (!BuildCombatTeamBroadcastInfo(Broadcaster, BroadcastRange))
	{
		return false;
	}

	if (!bMembersOnly && DistanceBroadcastRange > 0.0f)
	{
		BroadcastRange = DistanceBroadcastRange;
	}

	UAIPerceptionSystem* PerceptionSystem = UAIPerceptionSystem::GetCurrent(World);
	if (!PerceptionSystem)
	{
		return false;
	}

	FAITeamStimulusEvent TeamEvent(Broadcaster, TargetActor, TargetLocation, BroadcastRange, 0.0f, 1.0f);
	if (bMembersOnly)
	{
		CombatTeamNotifiedMembers.Reset();
		CombatTeamNotifiedMembers.Reserve(Members.Num());
		for (const FNeonSquadMemberInfo& MemberInfo : Members)
		{
			AActor* MemberActor = MemberInfo.AgentActor;
			if (!MemberActor || MemberActor->IsActorBeingDestroyed())
			{
				continue;
			}
			CombatTeamNotifiedMembers.Add(MemberActor);
		}

		if (CombatTeamNotifiedMembers.Num() == 0)
		{
			return false;
		}

		TSet<TWeakObjectPtr<AActor>> MemberFilterSet = CombatTeamNotifiedMembers;
		auto ListenerFilter = [MemberFilterSet = MoveTemp(MemberFilterSet)](const AActor* ListenerActor) mutable -> bool
		{
			return ListenerActor && MemberFilterSet.Contains(ListenerActor);
		};
		TeamEvent.SetListenerFilter(MoveTemp(ListenerFilter));
	}

	PerceptionSystem->OnEvent(TeamEvent);
	if (bUpdateRecentCache)
	{
		LastCombatTeamEventTime = World->GetTimeSeconds();
		LastCombatTeamTargetActor = TargetActor;
		LastCombatTeamTargetLocation = TargetLocation;
	}
	return true;
}

bool UNeonSquadController::BroadcastCombatHatredForStateTree(bool bMembersOnly, float DistanceBroadcastRange)
{
	AActor* TargetActor = nullptr;
	FVector TargetLocation = FAISystem::InvalidLocation;
	if (!FindCombatTargetFromSquad(TargetActor, TargetLocation))
	{
		return false;
	}

	return BroadcastCombatTarget(TargetActor, TargetLocation, bMembersOnly, DistanceBroadcastRange, true);
}

void UNeonSquadController::TryBroadcastCombatTeamEvent(AActor* TriggerActor)
{
	if (!TriggerActor)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float CurrentTime = World->GetTimeSeconds();
	if (CombatTeamNotifyCooldown > 0.0f && LastCombatTeamEventTime >= 0.0f
		&& CurrentTime - LastCombatTeamEventTime < CombatTeamNotifyCooldown)
	{
		return;
	}

	AActor* TargetActor = nullptr;
	FVector TargetLocation = FAISystem::InvalidLocation;
	if (!TryGetCombatTargetFromMember(TriggerActor, TargetActor, TargetLocation))
	{
		return;
	}

	BroadcastCombatTarget(TargetActor, TargetLocation, true, WORLD_MAX, true);
}

void UNeonSquadController::TryBroadcastCombatTeamEventToNewMembers(const TArray<AActor*>& NewMembers)
{
	if (NewMembers.Num() == 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float CurrentTime = World->GetTimeSeconds();
	if (CombatTeamNotifyCooldown <= 0.0f || LastCombatTeamEventTime < 0.0f
		|| CurrentTime - LastCombatTeamEventTime >= CombatTeamNotifyCooldown)
	{
		return;
	}

	if (!LastCombatTeamTargetActor.IsValid())
	{
		return;
	}

	AActor* Broadcaster = nullptr;
	float BroadcastRange = 0.0f;
	if (!BuildCombatTeamBroadcastInfo(Broadcaster, BroadcastRange))
	{
		return;
	}

	TSet<TWeakObjectPtr<AActor>> NewRecipientSet;
	NewRecipientSet.Reserve(NewMembers.Num());
	for (AActor* MemberActor : NewMembers)
	{
		if (!MemberActor || MemberActor->IsActorBeingDestroyed())
		{
			continue;
		}

		if (CombatTeamNotifiedMembers.Contains(MemberActor))
		{
			continue;
		}

		NewRecipientSet.Add(MemberActor);
	}

	if (NewRecipientSet.Num() == 0)
	{
		return;
	}

	if (UAIPerceptionSystem* PerceptionSystem = UAIPerceptionSystem::GetCurrent(World))
	{
		TSet<TWeakObjectPtr<AActor>> MemberFilterSet = NewRecipientSet;
		auto ListenerFilter = [MemberFilterSet = MoveTemp(MemberFilterSet)](const AActor* ListenerActor) mutable -> bool
		{
			return ListenerActor && MemberFilterSet.Contains(ListenerActor);
		};

		FAITeamStimulusEvent TeamEvent(Broadcaster, LastCombatTeamTargetActor.Get(), LastCombatTeamTargetLocation, BroadcastRange, 0.0f, 1.0f);
		TeamEvent.SetListenerFilter(MoveTemp(ListenerFilter));
		PerceptionSystem->OnEvent(TeamEvent);
	}

	for (const TWeakObjectPtr<AActor>& MemberPtr : NewRecipientSet)
	{
		CombatTeamNotifiedMembers.Add(MemberPtr);
	}
}

bool UNeonSquadController::BuildCombatTeamBroadcastInfo(AActor*& OutBroadcaster, float& OutRange) const
{
	OutBroadcaster = nullptr;
	OutRange = WORLD_MAX;

	if (CurrentLeader && !CurrentLeader->IsActorBeingDestroyed())
	{
		OutBroadcaster = CurrentLeader;
		return true;
	}

	for (const FNeonSquadMemberInfo& MemberInfo : Members)
	{
		AActor* MemberActor = MemberInfo.AgentActor;
		if (!MemberActor || MemberActor->IsActorBeingDestroyed())
		{
			continue;
		}

		OutBroadcaster = MemberActor;
		return true;
	}

	return false;
}

bool UNeonSquadController::TryGetCombatTargetFromMember(AActor* MemberActor, AActor*& OutTargetActor, FVector& OutTargetLocation) const
{
	OutTargetActor = nullptr;
	OutTargetLocation = FAISystem::InvalidLocation;

	if (!MemberActor)
	{
		return false;
	}

	if (UNeonAIHatredComponent* HatredComponent = UE::NeonAI::GetHatredComponent(MemberActor))
	{
		const FNeonAIHatredTargetRuntimeData& TargetInfo = HatredComponent->GetHighestHatredTargetRuntimeData();
		if (IsValid(TargetInfo.TargetActor.Get()))
		{
			OutTargetActor = TargetInfo.TargetActor.Get();
			OutTargetLocation = TargetInfo.TargetLocation;
			if (!FAISystem::IsValidLocation(OutTargetLocation))
			{
				OutTargetLocation = OutTargetActor->GetActorLocation();
			}
			return true;
		}
	}

	return false;
}

int32 UNeonSquadController::GetMemberAuthorityPriority(AActor* Member) const
{
	if (!Member || !Member->Implements<UNeonSquadMemberInterface>())
	{
		return 0;
	}

	return INeonSquadMemberInterface::Execute_GetSquadMemberAuthorityPriority(Member);
}

void UNeonSquadController::BindAuthorityPriorityDelegate(FNeonSquadMemberInfo& MemberInfo)
{
	if (!MemberInfo.AgentActor || !MemberInfo.AgentActor->Implements<UNeonSquadMemberInterface>())
	{
		return;
	}

	INeonSquadMemberInterface::Execute_RegisterSquadMemberAuthorityPriorityChanged(MemberInfo.AgentActor, this, SquadAuthorityPriorityChangedFunctionName, true);
}

void UNeonSquadController::UnbindAuthorityPriorityDelegate(FNeonSquadMemberInfo& MemberInfo)
{
	if (!MemberInfo.AgentActor || !MemberInfo.AgentActor->Implements<UNeonSquadMemberInterface>())
	{
		return;
	}

	INeonSquadMemberInterface::Execute_RegisterSquadMemberAuthorityPriorityChanged(MemberInfo.AgentActor, this, SquadAuthorityPriorityChangedFunctionName, false);
}

void UNeonSquadController::BindBehaviorStateDelegate(FNeonSquadMemberInfo& MemberInfo)
{
	if (!MemberInfo.AgentActor || !MemberInfo.AgentActor->Implements<UNeonSquadMemberInterface>())
	{
		return;
	}

	INeonSquadMemberInterface::Execute_RegisterSquadMemberBehaviorStateChanged(MemberInfo.AgentActor, this, SquadBehaviorStateChangedFunctionName, true);
}

void UNeonSquadController::UnbindBehaviorStateDelegate(FNeonSquadMemberInfo& MemberInfo)
{
	if (!MemberInfo.AgentActor || !MemberInfo.AgentActor->Implements<UNeonSquadMemberInterface>())
	{
		return;
	}

	INeonSquadMemberInterface::Execute_RegisterSquadMemberBehaviorStateChanged(MemberInfo.AgentActor, this, SquadBehaviorStateChangedFunctionName, false);
}

void UNeonSquadController::ResetMemberSpeedsToBaseline()
{
	for (FNeonSquadMemberInfo& MemberInfo : Members)
	{
		if (!MemberInfo.AgentActor || MemberInfo.AgentActor->IsActorBeingDestroyed())
		{
			continue;
		}

		if (!MemberInfo.AgentActor->Implements<UNeonSquadMemberInterface>())
		{
			continue;
		}

		INeonSquadMemberInterface::Execute_SetSquadMemberMoveSpeedScale(MemberInfo.AgentActor, 1.f);
	}
}

void UNeonSquadController::OnSquadMemberBehaviorStateChanged(ENeonAIBehaviorState NewState, ENeonAIBehaviorState OldState)
{
	RefreshAllMemberBehaviorStates();
	const bool bShouldUpdate = IsFormationUpdateAllowedLegacy();
	if (!bShouldUpdate && bFormationUpdatesActive)
	{
		ResetMemberSpeedsToBaseline();
		bHasLeaderHistory = false;
	}
	bFormationUpdatesActive = bShouldUpdate;
}

void UNeonSquadController::OnSquadMemberAuthorityPriorityChanged(int32 NewPriority, int32 OldPriority)
{
	if (NewPriority == OldPriority)
	{
		return;
	}

	ElectNewLeader();
}

FVector UNeonSquadController::CalculateFormationOffset(int32 FormationIndex, int32 TotalMembers)
{
	// Formation Index starts at 1 (0 is Leader)
	float X = 0.f; // Forward/Backward
	float Y = 0.f; // Right/Left

	switch (CurrentFormation)
	{
	case ENeonFormationType::Wedge:
	{
		// Wedge: 1 behind L/R, 2 behind L/R...
		// Index 1: Left (-Y), Back (-X)
		// Index 2: Right (+Y), Back (-X)
		int32 Row = (FormationIndex + 1) / 2;
		bool bIsRight = (FormationIndex % 2 == 0);

		X = -1.0f * Row * FormationSpacing;
		Y = (bIsRight ? 1.0f : -1.0f) * Row * FormationSpacing; // Simple widening wedge
		if (FormationIndex % 2 != 0)
			Y += (bIsRight ? 1 : -1) * (FormationSpacing * 0.5f); // Optional Jitter
	}
	break;

	case ENeonFormationType::Line:
	{
		// Line side by side (alternating L/R)
		bool bIsRight = (FormationIndex % 2 == 0);
		int32 Slot = (FormationIndex + 1) / 2;
		Y = (bIsRight ? 1.0f : -1.0f) * Slot * FormationSpacing;
	}
	break;

	case ENeonFormationType::Column:
	default:
	{
		// Column: All behind
		X = -1.0f * FormationIndex * FormationSpacing;
	}
	break;

	case ENeonFormationType::Circle:
	{
		const int32 FollowerCount = FMath::Max(1, TotalMembers - 1);
		const float AngleStep = (2.0f * PI) / static_cast<float>(FollowerCount);
		const float Angle = static_cast<float>(FormationIndex - 1) * AngleStep;
		const float TargetRadius = (FormationSpacing * static_cast<float>(FollowerCount)) / (2.0f * PI);
		const float Radius = FMath::Max(FormationSpacing, TargetRadius);
		X = -FMath::Cos(Angle) * Radius;
		Y = FMath::Sin(Angle) * Radius;
	}
	break;

	case ENeonFormationType::Rectangle:
	{
		const int32 RowSize = FMath::Max(1, RectangleFormationRowSize);
		const int32 SlotIndex = FormationIndex - 1;
		const int32 Row = SlotIndex / RowSize;
		const int32 Col = SlotIndex % RowSize;
		const float CenteredCol = static_cast<float>(Col) - (static_cast<float>(RowSize - 1) * 0.5f);
		X = -1.0f * static_cast<float>(Row + 1) * FormationSpacing;
		Y = CenteredCol * FormationSpacing;
	}
	break;
	}

	return FVector(X, Y, 0.0f);
}

bool UNeonSquadController::ProjectToNavMesh(const FVector& Origin, FVector& OutProjected)
{
	if (UWorld *World = GetWorld())
	{
		if (UNavigationSystemV1 *NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
		{
			FNavLocation Loc;
			FVector QueryExtent(200.f, 200.f, 200.f); // Tolerance
			if (NavSys->ProjectPointToNavigation(Origin, Loc, QueryExtent))
			{
				OutProjected = Loc.Location;
				return true;
			}
		}
	}
	// Fallback logic handled by caller
	return false;
}

void UNeonSquadController::ElectNewLeader()
{
	AActor* PreviousLeader = CurrentLeader;
	int32 PreviousPriority = MIN_int32;
	bool bPreviousLeaderEligible = false;

	if (PreviousLeader && !PreviousLeader->IsActorBeingDestroyed())
	{
		const int32 PreviousIndex = Members.IndexOfByPredicate([&](const FNeonSquadMemberInfo& Info)
		{
			return Info.AgentActor == PreviousLeader;
		});

		if (PreviousIndex != INDEX_NONE)
		{
			bPreviousLeaderEligible = true;
			PreviousPriority = GetMemberAuthorityPriority(PreviousLeader);
		}
	}

	AActor* BestCandidate = nullptr;
	int32 BestPriority = MIN_int32;

	for (const FNeonSquadMemberInfo& MemberInfo : Members)
	{
		AActor* MemberActor = MemberInfo.AgentActor;
		if (!MemberActor || MemberActor->IsActorBeingDestroyed())
		{
			continue;
		}

		const int32 CandidatePriority = GetMemberAuthorityPriority(MemberActor);
		if (!BestCandidate || CandidatePriority > BestPriority)
		{
			BestCandidate = MemberActor;
			BestPriority = CandidatePriority;
		}
	}

	if (bPreviousLeaderEligible && BestCandidate)
	{
		if (BestPriority <= PreviousPriority)
		{
			CurrentLeader = PreviousLeader;
			for (FNeonSquadMemberInfo& MemberInfo : Members)
			{
				MemberInfo.bIsLeader = (MemberInfo.AgentActor == PreviousLeader);
			}
			return;
		}
	}

	if (BestCandidate)
	{
		const bool bLeaderChanged = BestCandidate != PreviousLeader;
		CurrentLeader = BestCandidate;
		for (FNeonSquadMemberInfo& MemberInfo : Members)
		{
			MemberInfo.bIsLeader = (MemberInfo.AgentActor == BestCandidate);
		}

		bHasWarnedNoLeader = false;

		if (bLeaderChanged)
		{
			NEON_UE_LOG(this, LogNeonSquad, Log, TEXT("New Leader Elected: %s"), *BestCandidate->GetName());
		}
	}
	else
	{
		CurrentLeader = nullptr;
		if (!bHasWarnedNoLeader)
		{
			NEON_UE_LOG(this, LogNeonSquad, Warning, TEXT("Squad Wiped Out or Empty: No eligible leader found."));
			bHasWarnedNoLeader = true;
		}
	}
}

float UNeonSquadController::GetLeaderSpeed(const FVector& LeaderVelocity) const
{
	if (bLeaderSpeedFromInterface && CurrentLeader && CurrentLeader->Implements<UNeonSquadMemberInterface>())
	{
		return INeonSquadMemberInterface::Execute_GetSquadMemberCurrentAnimationAverageSpeed(CurrentLeader);
	}

	return LeaderVelocity.Size();
}

float UNeonSquadController::CalculateLeaderMeshScaleInverse() const
{
	if (const ACharacter* Character = Cast<ACharacter>(CurrentLeader))
	{
		if (const USkeletalMeshComponent* MeshComp = Character->GetMesh())
		{
			const FVector MeshScale = MeshComp->GetComponentScale();
			const float UniformScale = FMath::Max3(MeshScale.X, MeshScale.Y, MeshScale.Z);
			if (UniformScale > KINDA_SMALL_NUMBER)
			{
				return 1.0f / UniformScale;
			}
		}
	}

	return 1.0f;
}

float UNeonSquadController::CalculateMemberMeshScaleInverse(const AActor* Member)
{
	if (const ACharacter* Character = Cast<ACharacter>(Member))
	{
		if (const USkeletalMeshComponent* MeshComp = Character->GetMesh())
		{
			const FVector MeshScale = MeshComp->GetComponentScale();
			const float UniformScale = FMath::Max3(MeshScale.X, MeshScale.Y, MeshScale.Z);
			if (UniformScale > KINDA_SMALL_NUMBER)
			{
				return 1.0f / UniformScale;
			}
		}
	}

	return 1.0f;
}

void UNeonSquadController::UpdateLeaderSpeedScale()
{
	if (!CurrentLeader || !CurrentLeader->Implements<UNeonSquadMemberInterface>())
	{
		return;
	}

	if (!bEnableLeaderMeshScaleInverse)
	{
		return;
	}

	const float LeaderScaleInverse = CalculateLeaderMeshScaleInverse();
	INeonSquadMemberInterface::Execute_SetSquadMemberMoveSpeedScale(CurrentLeader, LeaderScaleInverse);
}

FColor UNeonSquadController::GetSquadDebugColor() const
{
	static const FColor ColorTable[] = {
		FColor::Turquoise, FColor::Cyan, FColor::Emerald, FColor::Orange,
		FColor::Silver, FColor::Purple, FColor::Blue, FColor::Red
	};
	constexpr int32 NumColors = sizeof(ColorTable) / sizeof(FColor);
	if (SquadID >= 0)
	{
		return ColorTable[SquadID % NumColors];
	}
	return FColor::White;
}

void UNeonSquadController::LogSquadSnapshot(const FVector& LeaderLoc) const
{
	const FColor SquadColor = GetSquadDebugColor();
	const FString FormationName = StaticEnum<ENeonFormationType>()->GetNameStringByValue(static_cast<int64>(CurrentFormation));

	if (CurrentLeader)
	{
		UE_VLOG_LOCATION(CurrentLeader, LogNeonSquad, Verbose, LeaderLoc, 45.f, SquadColor, TEXT("[Squad %d] Leader %s Formation %s"), SquadID, *GetNameSafe(CurrentLeader), *FormationName);
	}

	for (const FNeonSquadMemberInfo& MemberInfo : Members)
	{
		if (!MemberInfo.AgentActor || MemberInfo.AgentActor->IsActorBeingDestroyed())
		{
			continue;
		}

		const bool bIsLeader = MemberInfo.bIsLeader;
		const FColor MemberColor = bIsLeader ? FColor::Yellow : SquadColor;
		const FString RoleLabel = bIsLeader ? TEXT("Leader") : TEXT("Member");
		const FString TargetLabel = MemberInfo.CachedTargetLocation.IsZero() ? TEXT("N/A") : MemberInfo.CachedTargetLocation.ToCompactString();
		UE_VLOG_LOCATION(MemberInfo.AgentActor, LogNeonSquad, Verbose, MemberInfo.AgentActor->GetActorLocation(), 30.f, MemberColor, TEXT("[Squad %d] %s %s Slot %d Target %s"), SquadID, *RoleLabel, *GetNameSafe(MemberInfo.AgentActor), MemberInfo.AssignedFormationSlot, *TargetLabel);
	}
}

void UNeonSquadController::OnMemberDestroyed(AActor* DestroyedActor)
{
	RemoveMember(DestroyedActor, true);
}

void UNeonSquadController::OnMemberDead(ACharacter *DeadCharacter)
{
	RemoveMember(DeadCharacter, true);
}

void UNeonSquadController::OnMemberPooled(AActor* PooledActor, ENeonPoolingRequestType PoolingRequestType)
{
	RemoveMember(PooledActor, true);
}

void UNeonSquadController::AddMembers(const TArray<AActor*>& InMembers)
{
	TArray<AActor*> NewlyAddedMembers;
	NewlyAddedMembers.Reserve(InMembers.Num());
	for (AActor* Actor : InMembers)
	{
		if (!Actor || !Actor->Implements<UNeonSquadMemberInterface>())
		{
			continue;
		}

		// Skip duplicates
		bool bAlreadyInSquad = false;
		for (const FNeonSquadMemberInfo& Info : Members)
		{
			if (Info.AgentActor == Actor)
			{
				bAlreadyInSquad = true;
				break;
			}
		}
		if (bAlreadyInSquad)
		{
			continue;
		}

		FNeonSquadMemberInfo Info;
		Info.AgentActor = Actor;
		Info.MemberIndex = Members.Num();
		Info.bIsLeader = false;

		Actor->OnDestroyed.RemoveDynamic(this, &UNeonSquadController::OnMemberDestroyed);
		Actor->OnDestroyed.AddDynamic(this, &UNeonSquadController::OnMemberDestroyed);

		if (ANeonCharacterBase* CharaBase = Cast<ANeonCharacterBase>(Actor))
		{
			CharaBase->OnCharacterDeath.RemoveDynamic(this, &UNeonSquadController::OnMemberDead);
			CharaBase->OnCharacterDeath.AddDynamic(this, &UNeonSquadController::OnMemberDead);
		}

		if (INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Actor))
		{
			PoolInterface->BindOnActorPooled(this, FName(TEXT("OnMemberPooled")));
		}

		RefreshMemberBehaviorState(Info, false);
		BindAuthorityPriorityDelegate(Info);
		// NOTE: 目前改为纯轮询行为状态，避免双路径（每帧刷新 + 委托）带来的重复开销与潜在重复绑定问题；如需即时事件再开启。
		// BindBehaviorStateDelegate(Info);
		Members.Add(Info);
		INeonSquadMemberInterface::Execute_SetSquadID(Actor, SquadID);
		NewlyAddedMembers.Add(Actor);
	}

	// Refresh indices
	for (int32 i = 0; i < Members.Num(); i++)
	{
		Members[i].MemberIndex = i;
	}

	if (Members.Num() > 0)
	{
		ElectNewLeader();
	}

	if (NewlyAddedMembers.Num() > 0)
	{
		TryBroadcastCombatTeamEventToNewMembers(NewlyAddedMembers);
	}
}

void UNeonSquadController::RemoveMember(AActor* Member, bool bNotifyManager)
{
	if (!Member)
	{
		return;
	}

	int32 RemovedIndex = -1;
	for (int32 i = Members.Num() - 1; i >= 0; i--)
	{
		if (Members[i].AgentActor == Member)
		{
			RemovedIndex = i;
			UnbindAuthorityPriorityDelegate(Members[i]);
			// NOTE: 当前未使用行为状态委托，保留解绑入口但注释掉，避免额外绑定管理；如改回事件驱动再启用。
			// UnbindBehaviorStateDelegate(Members[i]);
			Member->OnDestroyed.RemoveDynamic(this, &UNeonSquadController::OnMemberDestroyed);

			if (ANeonCharacterBase* CharaBase = Cast<ANeonCharacterBase>(Member))
			{
				CharaBase->OnCharacterDeath.RemoveDynamic(this, &UNeonSquadController::OnMemberDead);
			}

			if (INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Member))
			{
				PoolInterface->UnbindOnActorPooled(this, FName(TEXT("OnMemberPooled")));
			}

			Members.RemoveAt(i);
			break;
		}
	}

	if (RemovedIndex == -1)
	{
		return;
	}

	CombatTeamNotifiedMembers.Remove(Member);

	for (int32 i = 0; i < Members.Num(); i++)
	{
		Members[i].MemberIndex = i;
	}

	if (Member->Implements<UNeonSquadMemberInterface>())
	{
		INeonSquadMemberInterface::Execute_SetSquadID(Member, InvalidSquadID);
	}

	if (Member == CurrentLeader || CurrentLeader == nullptr)
	{
		ElectNewLeader();
	}

	if (Members.Num() == 0 && bNotifyManager)
	{
		if (UNeonSquadManagerSubsystem *Manager = GetTypedOuter<UNeonSquadManagerSubsystem>())
		{
			Manager->DisbandSquad(SquadID);
		}
	}
}

bool UNeonSquadController::AreMembersInFormation(float DistanceTolerance, float SpeedTolerance) const
{
	const float DistTol = DistanceTolerance > 0.0f ? DistanceTolerance : FormationReadyDistance;
	const float SpeedTol = SpeedTolerance > 0.0f ? SpeedTolerance : FormationReadySpeedTolerance;

	for (const FNeonSquadMemberInfo& MemberInfo : Members)
	{
		if (MemberInfo.bIsLeader || !MemberInfo.AgentActor || MemberInfo.AgentActor->IsActorBeingDestroyed())
		{
			continue;
		}

		const FVector TargetLoc = MemberInfo.CachedTargetLocation.IsZero() ? MemberInfo.AgentActor->GetActorLocation() : MemberInfo.CachedTargetLocation;
		const float DistToTarget = FVector::Dist2D(MemberInfo.AgentActor->GetActorLocation(), TargetLoc);
		const float CurrentSpeed = MemberInfo.AgentActor->GetVelocity().Size();

		if (DistToTarget > DistTol || CurrentSpeed > SpeedTol)
		{
			return false;
		}
	}

	return true;
}

bool UNeonSquadController::AreMembersAtAssignedFormationForStateTree(float AcceptanceRadius) const
{
	const float Radius = AcceptanceRadius > 0.0f ? AcceptanceRadius : FormationReadyDistance;
	const float RadiusSq = Radius * Radius;

	for (const FNeonSquadMemberInfo& MemberInfo : Members)
	{
		if (MemberInfo.bIsLeader || !MemberInfo.AgentActor || MemberInfo.AgentActor->IsActorBeingDestroyed())
		{
			continue;
		}

		const FVector TargetLoc = MemberInfo.CachedTargetLocation.IsZero() ? MemberInfo.AgentActor->GetActorLocation() : MemberInfo.CachedTargetLocation;
		const float DistSq = FVector::DistSquared2D(MemberInfo.AgentActor->GetActorLocation(), TargetLoc);
		if (DistSq > RadiusSq)
		{
			return false;
		}
	}

	return true;
}
