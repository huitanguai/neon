#include "NeonAISquadConfigDataAsset.h"

#include "AI/Squad/NeonSquadController.h"

void UNeonAISquadConfigDataAsset::ApplyConfig(AActor* InActor)
{
	// Squad 配置不直接应用到 Actor，改由 SquadManager 在创建 Squad 时应用到 Controller。
}

void UNeonAISquadConfigDataAsset::ApplyConfigToSquadController(UNeonSquadController& InController) const
{
	InController.SetSquadStateTreeReference(SquadStateTreeReference);
	InController.SetControlBackend(ControlBackend);

	InController.SetFormationType(FormationType);
	InController.SetFormationSpacing(FormationSpacing);

	InController.ValidationUpdateInterval = ValidationUpdateInterval;
	InController.bEnableFormationUpdates = bEnableFormationUpdates;
	InController.CatchUpThreshold = CatchUpThreshold;
	InController.CatchUpSpeedMultiplier = CatchUpSpeedMultiplier;
	InController.RecalcDistanceThreshold = RecalcDistanceThreshold;
	InController.RecalcYawThresholdDeg = RecalcYawThresholdDeg;
	InController.MoveCommandDistanceThreshold = MoveCommandDistanceThreshold;
	InController.MoveCommandTimeThreshold = MoveCommandTimeThreshold;
	InController.RectangleFormationRowSize = RectangleFormationRowSize;
	InController.LeaderPredictBaselineSpeed = LeaderPredictBaselineSpeed;
	InController.LeaderPredictTimeMin = LeaderPredictTimeMin;
	InController.LeaderPredictTimeMax = LeaderPredictTimeMax;
	InController.LeaderPredictSmoothingInterpSpeed = LeaderPredictSmoothingInterpSpeed;
	InController.LeaderPredictMaxJumpDistance = LeaderPredictMaxJumpDistance;
	InController.LeaderPredictMaxBackstepPerTick = LeaderPredictMaxBackstepPerTick;
	InController.LeaderPredictDampAccelThreshold = LeaderPredictDampAccelThreshold;
	InController.LeaderPredictDampFactor = LeaderPredictDampFactor;
	InController.SpeedScaleRange = SpeedScaleRange;
	InController.StopDistanceTolerance = StopDistanceTolerance;
	InController.PredictiveDistancePadding = PredictiveDistancePadding;
	InController.FormationUpdateStates = FormationUpdateStates;
	InController.CombatTeamNotifyCooldown = CombatTeamNotifyCooldown;
	InController.FormationReadyDistance = FormationReadyDistance;
	InController.FormationReadySpeedTolerance = FormationReadySpeedTolerance;
	InController.bEnableCatchUpBoostWindow = bEnableCatchUpBoostWindow;
	InController.CatchUpBoostDuration = CatchUpBoostDuration;
	InController.CatchUpBoostMaxScale = CatchUpBoostMaxScale;
	InController.bEnableSlotReassignment = bEnableSlotReassignment;
	InController.SlotReassignmentMaxShift = SlotReassignmentMaxShift;
	InController.bEnableRelayAnchors = bEnableRelayAnchors;
	InController.RelayAnchorLerpAlpha = RelayAnchorLerpAlpha;
	InController.bLeaderSpeedFromInterface = bLeaderSpeedFromInterface;
	InController.bEnableLeaderMeshScaleInverse = bEnableLeaderMeshScaleInverse;
	InController.LeaderMovingSpeedThreshold = LeaderMovingSpeedThreshold;
	InController.OvershootSlowDistance = OvershootSlowDistance;
	InController.OvershootMinScale = OvershootMinScale;

	if (ControlBackend == ENeonSquadControlBackend::StateTree && bStartStateTreeOnInit)
	{
		InController.StartSquadStateTree();
	}
}
