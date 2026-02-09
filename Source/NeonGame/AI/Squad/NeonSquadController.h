#pragma once

#include "CoreMinimal.h"
#include "Containers/Set.h"
#include "NeonSquadMemberInterface.h"
#include "NeonSquadTypes.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "StateTreeInstanceData.h"
#include "StateTreeReference.h"
#include "UObject/NoExportTypes.h"
#include "NeonSquadController.generated.h"

class UNeonAISquadConfigDataAsset;

/**
 * 单个小队的控制器类。
 * 管理成员、状态和命令。
 */
UCLASS()
class NEONGAME_API UNeonSquadController : public UObject
{
	GENERATED_BODY()

public:
	// 使用 ID 和成员进行初始化
	void Init(int32 InSquadID, const TArray<AActor*>& InMembers);

	// 应用 Squad 配置资产
	void ApplyConfigDataAsset(const UNeonAISquadConfigDataAsset* InConfigAsset);

	// 由 Manager 调用的 Tick 逻辑 (或通过 FTickableGameObject 继承)
	void Tick(float DeltaTime);

	// 控制后端切换
	void SetControlBackend(ENeonSquadControlBackend InBackend);
	ENeonSquadControlBackend GetControlBackend() const { return ControlBackend; }

	// StateTree 控制入口
	void SetSquadStateTreeReference(FStateTreeReference NewStateTreeReference);
	void StartSquadStateTree();
	void StopSquadStateTree();
	void TickSquadStateTree(float DeltaTime);
	void TickCoreStateTree(float DeltaTime);

	// StateTree 任务辅助接口
	bool EnsureLeaderForStateTree();
	void LogSquadSnapshotForStateTree() const;
	void RefreshMemberBehaviorStatesForStateTree();
	void UpdateFormationTargetsForStateTree(float DeltaTime);
	void ApplySpeedMatchForStateTree(float DeltaTime);
	void HandleFormationUpdateEnabled(float DeltaTime);
	void HandleFormationUpdateDisabled();
	bool BroadcastCombatHatredForStateTree(bool bMembersOnly, float DistanceBroadcastRange);
	bool AreMembersAtAssignedFormationForStateTree(float AcceptanceRadius) const;

	// 查询接口
	bool HasValidLeader() const;
	bool IsFormationUpdateAllowedLegacy() const;
	UE_DEPRECATED(5.4, "Legacy branch only. StateTree should not call this.")
	bool IsFormationUpdateAllowed() const;

	// 队形设置
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad")
	void SetFormationType(ENeonFormationType NewType);

	UFUNCTION(BlueprintCallable, Category = "Neon|Squad")
	void SetFormationSpacing(float NewSpacing);

	// ----------------------------------------------------
	// Configuration (Optimization & Speed)
	// ----------------------------------------------------

	// 更新频率 (秒)，避免每帧执行昂贵的导航投射
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float ValidationUpdateInterval = 0.2f;

	// 是否允许自由行动 (暂停队形更新)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	bool bEnableFormationUpdates = true;

	// 追赶阈值 (距离队长目标点多远时开始加速)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float CatchUpThreshold = 300.0f;

	// 追赶速度倍率 (相对于队长速度)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float CatchUpSpeedMultiplier = 1.3f;

	// 触发重新计算队形的最小队长位移（cm）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float RecalcDistanceThreshold = 100.0f;

	// 触发重新计算队形的最小队长朝向变化（度）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float RecalcYawThresholdDeg = 10.0f;

	// 下发移动指令的距离死区（cm）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float MoveCommandDistanceThreshold = 75.0f;

	// 下发移动指令的时间节流（秒）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float MoveCommandTimeThreshold = 0.35f;

	// 长方形阵每行默认数量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "1"))
	int32 RectangleFormationRowSize = 4;

	// 队长预测时间：用于换算预测时间的速度基准（cm/s），参考跑步速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "1.0"))
	float LeaderPredictBaselineSpeed = 350.0f;

	// 队长预测时间：最小值（秒），防止停顿时预测为 0
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "0.0"))
	float LeaderPredictTimeMin = 0.1f;

	// 队长预测时间：最大值（秒），避免预测过远导致鞭子效应
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "0.0"))
	float LeaderPredictTimeMax = 0.6f;

	// 队长预测平滑插值速度（越大越快贴合瞬时速度）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "0.0"))
	float LeaderPredictSmoothingInterpSpeed = 8.0f;

	// 预测点每帧允许的最大位移（cm），防止前向跳变过大
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "0.0"))
	float LeaderPredictMaxJumpDistance = 250.0f;

	// 预测点每帧允许的最大“向后”退让（cm），防止锚点突然回撤到队员身后
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "0.0"))
	float LeaderPredictMaxBackstepPerTick = 100.0f;

	// 队长速度突变时降低预测时间的加速度阈值（cm/s^2），超过则启用降尺度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "0.0"))
	float LeaderPredictDampAccelThreshold = 800.0f;

	// 速度突变时预测时间的缩放因子（0~1）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LeaderPredictDampFactor = 0.5f;

	// 配速放缩的最小/最大倍率（基于成员自身正常速度）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	FVector2D SpeedScaleRange = FVector2D(0.5f, 1.5f);

	// 允许停止/保持静止的距离容差（cm）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float StopDistanceTolerance = 100.0f;

	// 预测距离的最小基准（cm），避免静止时除零
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float PredictiveDistancePadding = 100.0f;

	// 在这些行为状态下才进行位置/速度同步，留空则全状态更新
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	TArray<ENeonAIBehaviorState> FormationUpdateStates { ENeonAIBehaviorState::Patrol };

	// 队伍战斗通知的触发冷却（秒）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Combat", meta = (ClampMin = "0.0"))
	float CombatTeamNotifyCooldown = 10.0f;

	// 行为树初始收拢判定：距离/速度阈值（使用默认值时传入负数即可）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float FormationReadyDistance = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float FormationReadySpeedTolerance = 20.0f;

	// 追赶加速窗口
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	bool bEnableCatchUpBoostWindow = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float CatchUpBoostDuration = 0.8f;

	// 追赶窗口内的最大倍率上限
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float CatchUpBoostMaxScale = 1.8f;

	// 槽位重分配（投射失败时寻找邻近槽位）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	bool bEnableSlotReassignment = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "0"))
	int32 SlotReassignmentMaxShift = 2;

	// 中继锚点：在预测路径间插值，降低转向/拥挤
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	bool bEnableRelayAnchors = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RelayAnchorLerpAlpha = 0.5f;

	// 队长速度来源：使用物理速度还是接口返回的移动速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	bool bLeaderSpeedFromInterface = true;

	// 是否对队长速度按 Mesh 缩放的倒数做归一化（体型越大移动越慢时可打开）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	bool bEnableLeaderMeshScaleInverse = true;

	// 认定队长仍在移动的速度阈值（用于超前减速判定）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float LeaderMovingSpeedThreshold = 120.0f;

	// 队员超前距离阈值（cm），队长仍在移动时在此范围内会额外减速
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float OvershootSlowDistance = 150.0f;

	// 超前时的最小缩放系数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Squad|Config")
	float OvershootMinScale = 0.6f;

	// ----------------------------------------------------

	// 选举新队长
	void ElectNewLeader();

	// 刷新队长速度倍率：默认按 Mesh 缩放的倒数设置
	void UpdateLeaderSpeedScale();

	// 成员销毁回调
	UFUNCTION()
	void OnMemberDestroyed(AActor* DestroyedActor);

	// 成员死亡回调 (对象池复用) - 使用基类 ACharacter 匹配父类代理签名
	UFUNCTION()
	void OnMemberDead(ACharacter* DeadCharacter);

	// 成员进入对象池回调
	UFUNCTION()
	void OnMemberPooled(AActor* PooledActor, ENeonPoolingRequestType PoolingRequestType);

	// 仅用于调试/日志
	const TArray<FNeonSquadMemberInfo>& GetMembers() const { return Members; }

	// 对 SquadManager 暴露的成员管理接口
	void AddMembers(const TArray<AActor*>& InMembers);
	void RemoveMember(AActor* Member, bool bNotifyManager = true);

	UFUNCTION(BlueprintCallable)
	AActor* GetLeader() const { return CurrentLeader; }

	// 判断当前成员是否基本到位，供外部初始化收拢使用
	UFUNCTION(BlueprintCallable)
	bool AreMembersInFormation(float DistanceTolerance = -1.0f, float SpeedTolerance = -1.0f) const;

protected:
	int32 SquadID = InvalidSquadID;

	UPROPERTY()
	TArray<FNeonSquadMemberInfo> Members;

	UPROPERTY()
	TObjectPtr<AActor> CurrentLeader = nullptr;

	// 队形状态
	ENeonFormationType CurrentFormation = ENeonFormationType::Wedge;
	float FormationSpacing = 200.0f;

	float LastValidationTime = 0.0f;
	FVector LastLeaderCalcLocation = FVector::ZeroVector;
	FRotator LastLeaderCalcRotation = FRotator::ZeroRotator;
	bool bHasLeaderHistory = false;
	bool bHasWarnedNoLeader = false;
	bool bFormationUpdatesActive = false;
	float SmoothedLeaderSpeed = 0.0f;
	FVector SmoothedPredictedLeaderLoc = FVector::ZeroVector;
	bool bHasPredictedLeaderLoc = false;
	float LastCombatTeamEventTime = -1.0f;
	TWeakObjectPtr<AActor> LastCombatTeamTargetActor;
	FVector LastCombatTeamTargetLocation = FVector::ZeroVector;
	TSet<TWeakObjectPtr<AActor>> CombatTeamNotifiedMembers;
	uint64 LastFormationUpdateFrame = TNumericLimits<uint64>::Max();
	uint64 LastSpeedMatchFrame = TNumericLimits<uint64>::Max();

	// StateTree 控制
	UPROPERTY(EditAnywhere, Category = "Neon|Squad|StateTree", meta = (Schema = "/Script/NeonGame.NeonSquadStateTreeSchema", SchemaCanBeOverriden))
	FStateTreeReference SquadStateTreeRef;

	UPROPERTY(Transient)
	FStateTreeInstanceData SquadStateTreeInstanceData;

	UPROPERTY(EditAnywhere, Category = "Neon|Squad|StateTree")
	ENeonSquadControlBackend ControlBackend = ENeonSquadControlBackend::LegacyCpp;

	uint8 bIsRunningSquadStateTree : 1 = false;
	uint8 bIsPausedSquadStateTree : 1 = false;
	uint8 bHasWarnedInvalidStateTree : 1 = false;

	// 更新逻辑
	void TickLegacy(float DeltaTime);
	void TickCoreLogic(float DeltaTime);
	void TickLegacyFormationAndSpeed(float DeltaTime);
	FVector CalculateFormationOffset(int32 MemberIndex, int32 TotalMembers);
	bool ProjectToNavMesh(const FVector& Origin, FVector& OutProjected);

	void UpdateMemberSpeed(FNeonSquadMemberInfo& MemberInfo, const FVector& GoalLocation, float LeaderSpeed, float LeaderPredictedDistance);

	bool RefreshMemberBehaviorState(FNeonSquadMemberInfo& MemberInfo, bool bDetectCombatTransition);
	void RefreshAllMemberBehaviorStates();
	bool ShouldUpdateFormationByBehaviorState() const;
	bool IsBehaviorStateAllowed(ENeonAIBehaviorState InState) const;
	void TryBroadcastCombatTeamEvent(AActor* TriggerActor);
	void TryBroadcastCombatTeamEventToNewMembers(const TArray<AActor*>& NewMembers);
	bool BuildCombatTeamBroadcastInfo(AActor*& OutBroadcaster, float& OutRange) const;
	bool FindCombatTargetFromSquad(AActor*& OutTargetActor, FVector& OutTargetLocation) const;
	bool BroadcastCombatTarget(AActor* TargetActor, const FVector& TargetLocation, bool bMembersOnly, float DistanceBroadcastRange, bool bUpdateRecentCache);
	bool TryGetCombatTargetFromMember(AActor* MemberActor, AActor*& OutTargetActor, FVector& OutTargetLocation) const;
	int32 GetMemberAuthorityPriority(AActor* Member) const;
	void BindAuthorityPriorityDelegate(FNeonSquadMemberInfo& MemberInfo);
	void UnbindAuthorityPriorityDelegate(FNeonSquadMemberInfo& MemberInfo);
	void BindBehaviorStateDelegate(FNeonSquadMemberInfo& MemberInfo);
	void UnbindBehaviorStateDelegate(FNeonSquadMemberInfo& MemberInfo);
	void ResetMemberSpeedsToBaseline();
	float GetLeaderSpeed(const FVector& LeaderVelocity) const;
	float CalculateLeaderMeshScaleInverse() const;
	static float CalculateMemberMeshScaleInverse(const AActor* Member);
	FColor GetSquadDebugColor() const;
	void LogSquadSnapshot(const FVector& LeaderLoc) const;

	UFUNCTION()
	void OnSquadMemberBehaviorStateChanged(ENeonAIBehaviorState NewState, ENeonAIBehaviorState OldState);

	UFUNCTION()
	void OnSquadMemberAuthorityPriorityChanged(int32 NewPriority, int32 OldPriority);
};
