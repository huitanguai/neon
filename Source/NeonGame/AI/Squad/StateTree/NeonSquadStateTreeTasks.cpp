#include "NeonSquadStateTreeTasks.h"

#include "AI/Squad/NeonSquadController.h"
#include "StateTreeExecutionContext.h"
#include "Tools/NeonLogSetting.h"
#include "VisualLogger/VisualLogger.h"

namespace UE::NeonSquad::Private
{
	template <typename TTaskInstanceData>
	static UNeonSquadController* ResolveSquadController(FStateTreeExecutionContext& Context, TTaskInstanceData& InstanceData, const TCHAR* ErrorText)
	{
		if (!InstanceData.SquadController)
		{
			InstanceData.SquadController = Cast<UNeonSquadController>(Context.GetOwner());
		}
		if (!InstanceData.SquadController)
		{
			UE_VLOG(Context.GetOwner(), LogNeonSquad, Error, TEXT("%s"), ErrorText);
		}
		return InstanceData.SquadController;
	}

	static bool ShouldRunByInterval(float DeltaTime, float TickInterval, float& InOutElapsedTime)
	{
		if (TickInterval <= 0.0f)
		{
			return true;
		}

		InOutElapsedTime += DeltaTime;
		if (InOutElapsedTime + KINDA_SMALL_NUMBER < TickInterval)
		{
			return false;
		}

		InOutElapsedTime = 0.0f;
		return true;
	}
}

FNeonSquadStateTreeTask_EnsureLeader::FNeonSquadStateTreeTask_EnsureLeader()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = true;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_EnsureLeader::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_EnsureLeader failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.SquadController->EnsureLeaderForStateTree();
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_EnsureLeader::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	(void)DeltaTime;
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_EnsureLeader failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.SquadController->EnsureLeaderForStateTree();
	return EStateTreeRunStatus::Running;
}

FNeonSquadStateTreeTask_LogSnapshot::FNeonSquadStateTreeTask_LogSnapshot()
{
	bShouldCallTick = false;
	bShouldCopyBoundPropertiesOnTick = false;
#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
	bCanEditConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FNeonSquadStateTreeTask_LogSnapshot::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_LogSnapshot failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.SquadController->LogSquadSnapshotForStateTree();
	return EStateTreeRunStatus::Succeeded;
}

FNeonSquadStateTreeTask_RefreshBehaviorStates::FNeonSquadStateTreeTask_RefreshBehaviorStates()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = true;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_RefreshBehaviorStates::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_RefreshBehaviorStates failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.SquadController->RefreshMemberBehaviorStatesForStateTree();
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_RefreshBehaviorStates::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	(void)DeltaTime;
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_RefreshBehaviorStates failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.SquadController->RefreshMemberBehaviorStatesForStateTree();
	return EStateTreeRunStatus::Running;
}

FNeonSquadStateTreeTask_UpdateFormation::FNeonSquadStateTreeTask_UpdateFormation()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = true;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_UpdateFormation::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.TimeSinceLastRun = 0.0f;
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_UpdateFormation failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.SquadController->UpdateFormationTargetsForStateTree(0.0f);
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_UpdateFormation::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_UpdateFormation failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	if (UE::NeonSquad::Private::ShouldRunByInterval(DeltaTime, InstanceData.TickInterval, InstanceData.TimeSinceLastRun))
	{
		InstanceData.SquadController->UpdateFormationTargetsForStateTree(DeltaTime);
	}

	return EStateTreeRunStatus::Running;
}

FNeonSquadStateTreeTask_ApplySpeedMatch::FNeonSquadStateTreeTask_ApplySpeedMatch()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = true;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_ApplySpeedMatch::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.TimeSinceLastRun = 0.0f;
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_ApplySpeedMatch failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.SquadController->ApplySpeedMatchForStateTree(0.0f);
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_ApplySpeedMatch::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_ApplySpeedMatch failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	if (UE::NeonSquad::Private::ShouldRunByInterval(DeltaTime, InstanceData.TickInterval, InstanceData.TimeSinceLastRun))
	{
		InstanceData.SquadController->ApplySpeedMatchForStateTree(DeltaTime);
	}

	return EStateTreeRunStatus::Running;
}

FNeonSquadStateTreeTask_BroadcastHatred::FNeonSquadStateTreeTask_BroadcastHatred()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = true;
#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
	bCanEditConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FNeonSquadStateTreeTask_BroadcastHatred::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.TimeSinceLastBroadcast = 0.0f;
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_BroadcastHatred failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	if (InstanceData.BroadcastInterval < 0.0f)
	{
		const bool bMembersOnly = InstanceData.BroadcastMode == ENeonSquadHatredBroadcastMode::MembersOnly;
		InstanceData.SquadController->BroadcastCombatHatredForStateTree(bMembersOnly, InstanceData.DistanceBroadcastRange);
	}

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_BroadcastHatred::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_BroadcastHatred failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	if (InstanceData.BroadcastInterval < 0.0f)
	{
		return EStateTreeRunStatus::Running;
	}

	InstanceData.TimeSinceLastBroadcast += DeltaTime;
	if (InstanceData.TimeSinceLastBroadcast + KINDA_SMALL_NUMBER >= InstanceData.BroadcastInterval)
	{
		InstanceData.TimeSinceLastBroadcast = 0.0f;
		const bool bMembersOnly = InstanceData.BroadcastMode == ENeonSquadHatredBroadcastMode::MembersOnly;
		InstanceData.SquadController->BroadcastCombatHatredForStateTree(bMembersOnly, InstanceData.DistanceBroadcastRange);
	}

	return EStateTreeRunStatus::Running;
}

FNeonSquadStateTreeTask_CheckFormationReady::FNeonSquadStateTreeTask_CheckFormationReady()
{
	bShouldCallTick = true;
	bShouldCopyBoundPropertiesOnTick = true;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_CheckFormationReady::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_CheckFormationReady failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	const bool bReached = InstanceData.SquadController->AreMembersAtAssignedFormationForStateTree(InstanceData.AcceptanceRadius);
	return bReached ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNeonSquadStateTreeTask_CheckFormationReady::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	(void)DeltaTime;
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_CheckFormationReady failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	const bool bReached = InstanceData.SquadController->AreMembersAtAssignedFormationForStateTree(InstanceData.AcceptanceRadius);
	return bReached ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}

FNeonSquadStateTreeTask_ResetFormationRuntimeInfo::FNeonSquadStateTreeTask_ResetFormationRuntimeInfo()
{
	bShouldCallTick = false;
	bShouldCopyBoundPropertiesOnTick = false;
#if WITH_EDITORONLY_DATA
	bConsideredForCompletion = false;
	bCanEditConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus FNeonSquadStateTreeTask_ResetFormationRuntimeInfo::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!UE::NeonSquad::Private::ResolveSquadController(Context, InstanceData,
		TEXT("FNeonSquadStateTreeTask_ResetFormationRuntimeInfo failed: SquadController is missing.")))
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.SquadController->HandleFormationUpdateDisabled();
	return EStateTreeRunStatus::Succeeded;
}
