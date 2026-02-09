#pragma once

#include "AI/Squad/StateTree/NeonSquadStateTreeNodes.h"
#include "NeonSquadStateTreeTasks.generated.h"

class UNeonSquadController;

USTRUCT()
struct FNeonSquadStateTreeTaskInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<UNeonSquadController> SquadController = nullptr;
};

USTRUCT()
struct FNeonSquadStateTreeTaskIntervalInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<UNeonSquadController> SquadController = nullptr;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TickInterval = 0.0f;

	UPROPERTY(Transient)
	float TimeSinceLastRun = 0.0f;
};

UENUM(BlueprintType)
enum class ENeonSquadHatredBroadcastMode : uint8
{
	MembersOnly UMETA(DisplayName = "Members Only"),
	DistanceGlobal UMETA(DisplayName = "Distance Global")
};

USTRUCT()
struct FNeonSquadStateTreeTaskBroadcastHatredInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<UNeonSquadController> SquadController = nullptr;

	UPROPERTY(EditAnywhere, Category = Parameter)
	ENeonSquadHatredBroadcastMode BroadcastMode = ENeonSquadHatredBroadcastMode::MembersOnly;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ToolTip = "-1 means broadcast once on enter, >=0 means loop on interval"))
	float BroadcastInterval = -1.0f;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
	float DistanceBroadcastRange = 3000.0f;

	UPROPERTY(Transient)
	float TimeSinceLastBroadcast = 0.0f;
};

USTRUCT()
struct FNeonSquadStateTreeTaskCheckFormationInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<UNeonSquadController> SquadController = nullptr;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
	float AcceptanceRadius = 120.0f;
};

USTRUCT(meta = (DisplayName = "Squad Ensure Leader", Category = "NeonSquad"))
struct FNeonSquadStateTreeTask_EnsureLeader : public FNeonSquadStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeTaskInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonSquadStateTreeTask_EnsureLeader();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

USTRUCT(meta = (DisplayName = "Squad Log Snapshot", Category = "NeonSquad"))
struct FNeonSquadStateTreeTask_LogSnapshot : public FNeonSquadStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeTaskInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonSquadStateTreeTask_LogSnapshot();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT(meta = (DisplayName = "Squad Refresh Behavior States", Category = "NeonSquad"))
struct FNeonSquadStateTreeTask_RefreshBehaviorStates : public FNeonSquadStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeTaskInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonSquadStateTreeTask_RefreshBehaviorStates();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

USTRUCT(meta = (DisplayName = "Squad Update Formation Targets", Category = "NeonSquad"))
struct FNeonSquadStateTreeTask_UpdateFormation : public FNeonSquadStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeTaskIntervalInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonSquadStateTreeTask_UpdateFormation();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

#if WITH_EDITOR
	virtual FName GetIconName() const override
	{
		return FName("StateTreeEditorStyle|Node.Logic");
	}
	virtual FColor GetIconColor() const override
	{
		return UE::StateTree::Colors::Grey;
	}
#endif
};

USTRUCT(meta = (DisplayName = "Squad Apply Speed Match", Category = "NeonSquad"))
struct FNeonSquadStateTreeTask_ApplySpeedMatch : public FNeonSquadStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeTaskIntervalInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonSquadStateTreeTask_ApplySpeedMatch();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

USTRUCT(meta = (DisplayName = "Squad Broadcast Hatred", Category = "NeonSquad"))
struct FNeonSquadStateTreeTask_BroadcastHatred : public FNeonSquadStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeTaskBroadcastHatredInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonSquadStateTreeTask_BroadcastHatred();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

USTRUCT(meta = (DisplayName = "Squad Check Formation Ready", Category = "NeonSquad"))
struct FNeonSquadStateTreeTask_CheckFormationReady : public FNeonSquadStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeTaskCheckFormationInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonSquadStateTreeTask_CheckFormationReady();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

USTRUCT(meta = (DisplayName = "Squad Reset Formation Runtime Info", Category = "NeonSquad"))
struct FNeonSquadStateTreeTask_ResetFormationRuntimeInfo : public FNeonSquadStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeTaskInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonSquadStateTreeTask_ResetFormationRuntimeInfo();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
