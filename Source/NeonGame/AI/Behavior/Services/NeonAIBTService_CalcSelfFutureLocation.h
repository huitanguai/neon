#pragma once

#include "CoreMinimal.h"
#include "AI/Services/NeonBTService.h"
#include "NeonAIBTService_CalcSelfFutureLocation.generated.h"

class UCurveFloat;

UENUM(BlueprintType)
enum class ENeonAICalcSelfFutureLocationStrategy : uint8
{
	CopyTargetLateralMove UMETA(DisplayTime = "复制目标侧向移动"),
};

struct FNeonAIBTCalcSelfFutureLocationMemory
{
	FVector LastTargetLocation = FAISystem::InvalidLocation;

	//TObjectPtr<AActor> TargetActor;

	void Reset()
	{
		LastTargetLocation = FAISystem::InvalidLocation;
		//TargetActor = nullptr;
	}
};

/**
 * 行为树服务：预测自身未来移动点，基于目标侧向移动方向与速度。
 * 输出黑板键为 FutureLocationKey。
 */
UCLASS(DisplayName = "PredictSelfFutureLocation", Category="NeonAI")
class UNeonAIBTService_CalcSelfFutureLocation : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_CalcSelfFutureLocation();

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

	void CalcFutureLocation(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) const;

	/** 目标 Actor 黑板键 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Target Actor", ToolTip = "用于预测的目标 Actor Blackboard Key"))
	FBlackboardKeySelector TargetActorKey;

	/** 未来位置输出黑板键 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Future Location", ToolTip = "输出预测结果的 Blackboard Key"))
	FBlackboardKeySelector FutureLocationKey;

	/** 预测策略 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "预测自身移动点的策略"))
	ENeonAICalcSelfFutureLocationStrategy PredictStrategy = ENeonAICalcSelfFutureLocationStrategy::CopyTargetLateralMove;

	/** 预测时间（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node,  meta = (ClampMin = 0.1, UIMin = 0.1, ClampMax = 5, UIMax = 3, ToolTip = "预测目标未来位置的时间"))
	float PredictTime = 2.f;

	/** 预测时间随机偏差 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 5, UIMax = 3, ToolTip = "预测时间的随机偏差"))
	float PredictTimeDeviation = 0.5f;

	/** AI 与目标 Z 轴差超过阈值时直接返回目标位置 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node,  meta = (ClampMin = 0, UIMin = 0, ClampMax = 500, UIMax = 500, ToolTip = "Z 轴差过大时直接使用目标位置"))
	float ZThreshold = 100.f;

	/** 侧向检测视锥半角 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = CopyTargetLateralMove, meta=(ClampMin = "10", UIMin="10", ClampMax = "90", UIMax = "90", ToolTip = "用于判断目标侧向移动的视锥半角"))
	float TargetConeCheckAngle = 15.f;

	/** 视锥角度随机偏差 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = CopyTargetLateralMove, meta=(ClampMin = "10", UIMin="10", ClampMax = "90", UIMax = "90", ToolTip = "侧向检测视锥角度的随机偏差"))
	float TargetConeCheckAngleDeviation = 5.f;

	/** 侧向移动角度阈值 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = CopyTargetLateralMove, meta=(ClampMin = "10", UIMin="10", ClampMax = "90", UIMax = "90", ToolTip = "判断侧向移动的角度阈值"))
	float TargetLateralCheckAngle = 30.f;

	/** 目标速度阈值（低于则视为静止） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta=(ClampMin = "10", UIMin="10", ClampMax = "500", UIMax = "100", ToolTip = "低于该速度视为静止"))
	float TargetSpeedAsStill = 50.f;

	/** 目标位置变化阈值（低于则视为静止） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta=(ClampMin = "10", UIMin="10", ClampMax = "500", UIMax = "100", ToolTip = "位置变化小于该值视为静止"))
	float TargetMoveRangeAsStill = 20.f;

	/** 侧向移动时的前向修正角度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = CopyTargetLateralMove, meta=(ClampMin = "10", UIMin="10", ClampMax = "90", UIMax = "90", EditCondition="ForwardAngleWhenLateralMoveCurve==nullptr", ToolTip = "侧向移动时附加的前向角度"))
	float ForwardAngleWhenLateralMove = 20.f;

	/** 基于距离调整前向角度的曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = CopyTargetLateralMove, meta = (ToolTip = "按距离调整前向角度"))
	TObjectPtr<UCurveFloat> ForwardAngleWhenLateralMoveCurve;

	/** 使用 PlayerController 朝向作为目标方向 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "优先使用 PlayerController 方向"))
	uint8 bUsePlayerControllerDirection : 1;
	
	/** 是否允许返回无效位置 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "失败时是否返回 InvalidLocation"))
	uint8 bCanReturnInvalidLocation : 1;

	/** 是否将预测位置投射到导航网格 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "将预测位置投射到 NavMesh"))
	uint8 bCheckPositionNavigable : 1;

	/** 开启 Visual Log 调试输出 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Debug, meta = (ToolTip = "启用 Visual Log 输出预测过程"))
	uint8 bDebug : 1;

	/** Debug 图形持续时间（Visual Log 不使用） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Debug, meta = (ToolTip = "保留字段，Visual Log 不使用"))
	float DebugTime = 2.f;
};
