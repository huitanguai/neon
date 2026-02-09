#pragma once

#include "CoreMinimal.h"
#include "StateTreeReference.h"
#include "AI/NeonAIConfigAsset.h"
#include "AI/Squad/NeonSquadTypes.h"
#include "AI/StateManage/NeonAIStateDefine.h"
#include "NeonAISquadConfigDataAsset.generated.h"

class UNeonSquadController;

UCLASS(BlueprintType)
class UNeonAISquadConfigDataAsset : public UNeonAIPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual void ApplyConfig(AActor* InActor) override;

	void ApplyConfigToSquadController(UNeonSquadController& InController) const;

public:
	// Squad 运行使用的 StateTree 资源引用。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|StateTree", meta = (Schema = "/Script/NeonGame.NeonSquadStateTreeSchema", SchemaCanBeOverriden))
	FStateTreeReference SquadStateTreeReference;

	// Squad 控制后端类型（LegacyCpp 或 StateTree）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|StateTree")
	ENeonSquadControlBackend ControlBackend = ENeonSquadControlBackend::StateTree;

	// 初始化时是否自动启动 Squad StateTree。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|StateTree")
	bool bStartStateTreeOnInit = true;

	// Squad 使用的基础队形类型。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Shape")
	ENeonFormationType FormationType = ENeonFormationType::Wedge;

	// 队形基础间距（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Shape")
	float FormationSpacing = 200.0f;

	// 长方形队形每行成员数量。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Shape", meta = (ClampMin = "1"))
	int32 RectangleFormationRowSize = 4;

	// 队形投射/重计算节流间隔（秒）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update")
	float ValidationUpdateInterval = 0.2f;

	// 是否允许队形更新流程运行。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update")
	bool bEnableFormationUpdates = true;

	// 触发队形重算的队长位移阈值（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update")
	float RecalcDistanceThreshold = 100.0f;

	// 触发队形重算的队长朝向变化阈值（deg）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update")
	float RecalcYawThresholdDeg = 10.0f;

	// 下发移动命令的距离阈值（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update")
	float MoveCommandDistanceThreshold = 75.0f;

	// 下发移动命令的时间阈值（秒）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update")
	float MoveCommandTimeThreshold = 0.35f;

	// 允许更新队形的成员行为状态集合（留空表示不限制）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update")
	TArray<ENeonAIBehaviorState> FormationUpdateStates { ENeonAIBehaviorState::Patrol };

	// 是否启用队形槽位重分配。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update")
	bool bEnableSlotReassignment = true;

	// 槽位重分配最大偏移步数。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update", meta = (ClampMin = "0"))
	int32 SlotReassignmentMaxShift = 2;

	// 是否启用队形中继锚点。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update")
	bool bEnableRelayAnchors = false;

	// 中继锚点插值系数（0~1）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Update", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RelayAnchorLerpAlpha = 0.5f;

	// 判定成员到位的默认距离阈值（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Ready")
	float FormationReadyDistance = 120.0f;

	// 判定成员到位的默认速度阈值（cm/s）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Formation|Ready")
	float FormationReadySpeedTolerance = 20.0f;

	// 进入追赶逻辑的距离阈值（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|CatchUp")
	float CatchUpThreshold = 300.0f;

	// 追赶状态速度倍率上限因子。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|CatchUp")
	float CatchUpSpeedMultiplier = 1.3f;

	// 是否启用追赶爆发窗口。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|CatchUp")
	bool bEnableCatchUpBoostWindow = false;

	// 追赶爆发窗口持续时间（秒）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|CatchUp")
	float CatchUpBoostDuration = 0.8f;

	// 追赶爆发窗口最大速度倍率。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|CatchUp")
	float CatchUpBoostMaxScale = 1.8f;

	// 预测时间换算基准速度（cm/s）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Predict", meta = (ClampMin = "1.0"))
	float LeaderPredictBaselineSpeed = 350.0f;

	// 预测时间最小值（秒）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Predict", meta = (ClampMin = "0.0"))
	float LeaderPredictTimeMin = 0.1f;

	// 预测时间最大值（秒）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Predict", meta = (ClampMin = "0.0"))
	float LeaderPredictTimeMax = 0.6f;

	// 队长速度平滑插值速度。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Predict", meta = (ClampMin = "0.0"))
	float LeaderPredictSmoothingInterpSpeed = 8.0f;

	// 预测点每帧最大前向跳变（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Predict", meta = (ClampMin = "0.0"))
	float LeaderPredictMaxJumpDistance = 250.0f;

	// 预测点每帧最大后撤（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Predict", meta = (ClampMin = "0.0"))
	float LeaderPredictMaxBackstepPerTick = 100.0f;

	// 速度突变触发预测抑制的加速度阈值（cm/s^2）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Predict", meta = (ClampMin = "0.0"))
	float LeaderPredictDampAccelThreshold = 800.0f;

	// 速度突变时预测抑制因子（0~1）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Predict", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LeaderPredictDampFactor = 0.5f;

	// 预测距离补偿基线（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Predict")
	float PredictiveDistancePadding = 100.0f;

	// 速度匹配倍率范围（Min/Max）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Clamp")
	FVector2D SpeedScaleRange = FVector2D(0.5f, 1.5f);

	// 停止距离容差（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Clamp")
	float StopDistanceTolerance = 100.0f;

	// 队长速度来源是否使用 SquadMemberInterface。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Clamp")
	bool bLeaderSpeedFromInterface = true;

	// 是否按队长 Mesh 缩放倒数归一化速度。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Clamp")
	bool bEnableLeaderMeshScaleInverse = true;

	// 队长判定为移动状态的速度阈值（cm/s）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Clamp")
	float LeaderMovingSpeedThreshold = 120.0f;

	// 成员超前减速判定距离（cm）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Clamp")
	float OvershootSlowDistance = 150.0f;

	// 超前减速最小倍率。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|SpeedMatch|Clamp")
	float OvershootMinScale = 0.6f;

	// 队伍仇恨广播冷却时间（秒）。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad|Combat|Broadcast", meta = (ClampMin = "0.0"))
	float CombatTeamNotifyCooldown = 10.0f;
};
