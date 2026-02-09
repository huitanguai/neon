#pragma once

#include "CoreMinimal.h"
#include "AI/NeonAICommon.h"
#include "AI/Services/NeonBTService.h"
#include "Curves/CurveFloat.h"
#include "NeonAIBTService_CalcTargetFutureLocation.generated.h"

UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy : uint8
{
	None = 0 UMETA(Hidden),
	ClosestPoint = 1 << 0 UMETA(DisplayName = "检测侧向移动路径上的最近点"),
	FixDistance = 1 << 1 UMETA(DisplayName = "检测侧向移动过程固定距离"),
	OutOfFrustum = 1 << 2 UMETA(DisplayName = "检测侧向移动是否超出了目标视角圆锥"),
};

ENUM_CLASS_FLAGS(ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy);

/** Memory structure to store calculation state between ticks */
struct FNeonAIBTService_CalcTargetFutureLocationMemory
{
	FNeonAIBTService_CalcTargetFutureLocationMemory()
	{
		Reset();
	}
	
	/** Last known location of the target actor */
	FVector LastTargetLocation ;

	/** Last known velocity of the target actor */
	FVector LastTargetVelocity;

	/** Time until next forced location update */
	float ForceUpdateTime;

	//float LastDistanceToTarget;

	/** Starting location for current prediction */
	FVector StartLocation;

	/** Closest valid point to predicted location */
	FVector ClosestLocation;

	void Reset()
	{
		LastTargetLocation = FAISystem::InvalidLocation;
		LastTargetVelocity = FVector::ZeroVector;
		ForceUpdateTime = 0.f;
		StartLocation = FAISystem::InvalidLocation;
		ClosestLocation = FAISystem::InvalidLocation;
	}
};

/**
 * 行为树服务：预测目标未来位置并写入黑板。
 * 支持基于速度/距离的更新策略与侧向移动检测。
 */
UCLASS(DisplayName = "PredictTargetFutureLocation", Category="NeonAI")
class UNeonAIBTService_ClacTargetFutureLocation : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_ClacTargetFutureLocation();
	
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	/** Handle service tick updates */
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

	/** Calculate future location and update blackboard */
	void CalcFutureLocation(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const;

	bool IsLateralMoveRequestUpdatePath(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const;

	/** 目标 Actor 黑板键 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Target Actor", ToolTip = "需要预测的目标 Actor Blackboard Key"))
	FBlackboardKeySelector TargetActorKey;

	/** 未来位置输出黑板键 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Future Location", ToolTip = "输出预测位置的 Blackboard Key"))
	FBlackboardKeySelector FutureLocation;

	/** 预测时间（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node,  meta = (ClampMin = 0.1, UIMin = 0.1, ClampMax = 5, UIMax = 3, EditCondition = "!bConsiderSelfVelocity", ToolTip = "预测目标未来位置的时间"))
	float PredictTime = 2.f;

	/** 预测时间随机偏差 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 5, UIMax = 3, EditCondition = "!bConsiderSelfVelocity", ToolTip = "预测时间的随机偏差"))
	float PredictTimeDeviation = 0.5f;

	/** AI 与目标 Z 轴差超过阈值时直接返回目标位置 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 500, UIMax = 500, ToolTip = "Z 轴差过大时直接使用目标位置"))
	float ZThreshold = 100.f;
	
	/** 是否考虑自身速度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "考虑自身速度进行预测"))
	uint8 bConsiderSelfVelocity : 1;

	// /** 使用相遇点预测 */
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	// uint8 bPredictInterceptPoint : 1;

	/** 是否预测 Z 轴移动 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "预测 Z 轴位移"))
	uint8 bPredictionZ : 1;

	/** 使用 PlayerController 朝向作为目标方向 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "优先使用 PlayerController 方向"))
	uint8 bUsePlayerControllerDirection : 1;

	/** 是否将预测位置投射到导航网格 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "将预测位置投射到 NavMesh"))
	uint8 bCheckPositionNavigable : 1;

	/** 目标静止时是否保持上一次预测位置 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "目标静止时保持上次预测"))
	uint8 bKeepLastFutureLocationWhenTargetStill : 1;

	/** 目标静止的距离阈值 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta=(ClampMin = "10", UIMin="10", ClampMax = "10000", UIMax = "1000", EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "目标移动距离小于该值视为静止"))
	float TargetMoveRangeAsStill = 100.f;

	/** 静止阈值随距离变化的曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta=(EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "按距离调整静止阈值"))
	TObjectPtr<UCurveFloat> TargetMoveRangeAsStillCurve;

	/** 目标静止速度阈值 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta=(ClampMin = "10", UIMin="10", ClampMax = "500", UIMax = "100", EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "速度低于该值视为静止"))
	float TargetSpeedAsStill = 30.f;

	/** 目标速度方向变化阈值 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta=(ClampMin = "10", UIMin="10", ClampMax = "180", UIMax = "180", EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "方向变化超过该角度则更新"))
	float TargetVelocityChangeAngleAsStill = 90.f;

	/** 强制更新间隔 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta=(ClampMin = 1, UIMin = 1, ClampMax = 10, UIMax = 10, EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "强制更新预测位置的间隔"))
	float ForceUpdateInterval = 5.f;

	/** 侧向移动提前终止策略 */
	UPROPERTY(EditAnywhere, Category = RequestUpdateStrategy, Meta = (Bitmask, BitmaskEnum = "/Script/NeonGame.ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy", EditCondition = bKeepLastFutureLocationWhenTargetStill))
	uint8 RequestUpdateStrategy;

	/** 最近点有效路径比例 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RequestUpdateStrategy,  meta = (ClampMin = 0.1, UIMin = 0.1, ClampMax = 1, UIMax = 1, EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "路径比例小于该值则视为无效"))
	float ClosestPointValidPathRatio = 0.25f;

	/** 无效最近点的默认比例 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RequestUpdateStrategy,  meta = (ClampMin = 0.1, UIMin = 0.1, ClampMax = 1, UIMax = 1, EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "最近点无效时使用的比例"))
	float ClosestPointDefaultRatio = 0.5f;

	/** 触发更新的移动距离 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RequestUpdateStrategy,  meta=(ClampMin = "100", UIMin="100", ClampMax = "1000", UIMax = "1000", EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "移动超过该距离则更新预测"))
	float FixedRequestUpdateDistance = 500.f;

	/** 移动距离阈值曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RequestUpdateStrategy, meta=(EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "按距离调整更新阈值"))
	TObjectPtr<UCurveFloat> FixedRequestUpdateDistanceCurve;

	/** 目标视角圆锥半角 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RequestUpdateStrategy, meta=(ClampMin = "10", UIMin="10", ClampMax = "90", UIMax = "90", EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "目标视锥半角"))
	float ConeAngle = 40.f;

	/** 目标视锥角度曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RequestUpdateStrategy, meta=(EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "按距离调整视锥角度"))
	TObjectPtr<UCurveFloat> ConeAngleCurve;

	/** 预测位置接受距离 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = RequestUpdateStrategy, meta=(ClampMin = "10", UIMin="10", ClampMax = "1000", UIMax = "500", EditCondition = bKeepLastFutureLocationWhenTargetStill, ToolTip = "满足该距离后重新预测"))
	float FutureLocationAcceptanceRadius = 100.f;

	/** 开启 Visual Log 调试输出 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Debug, meta = (ToolTip = "启用 Visual Log 输出预测过程"))
	uint8 bDebug : 1;

	/** Debug 图形持续时间（Visual Log 不使用） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Debug, meta = (ToolTip = "保留字段，Visual Log 不使用"))
	float DrawDebugTime = 2.f;

	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = OutputCheck, meta = (EditCondition = bCheckOutPositionNavigable))
	// uint8 bProjectOutPosition : 1;

	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = OutputCheck, meta = (EditCondition = "bCheckOutPositionNavigable"))
	// float CheckNavigableZOffset = 20.f;
};
