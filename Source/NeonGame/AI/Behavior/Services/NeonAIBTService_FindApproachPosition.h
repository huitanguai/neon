#pragma once

#include "CoreMinimal.h"
#include "AI/NeonAICommon.h"
#include "AI/Services/NeonBTService.h"
#include "NeonAIBTService_FindApproachPosition.generated.h"

class UCurveFloat;

UENUM(BlueprintType)
enum class ENeonAIFindApproachPositionType : uint8
{
	Default = 0 UMETA(DisplayName = "默认径直向目标移动"),
	ZigZag = 1 UMETA(DisplayName = "Z字型移动"),
	Lateral = 2 UMETA(DisplayName = "侧向移动"),
	Bezier = 3 UMETA(DisplayName = "曲线移动"),
};

/**
 * 寻点服务内存：记录上次计算状态，支持追踪与间隔更新。
 * 多人游戏需要关注 TargetActor 切换时的内存复用。
 */
struct FNeonAIBTService_FindApproachPositionMemory
{
	/** 上次寻点时的自身位置 */
	FVector StartLocation;

	/** 上次寻点时间戳 */
	float StartTimeStamp;

	/** 上次写入的目标点 */
	FVector TargetLocation;

	/** 上次记录的目标 Actor 位置 */
	FVector TargetActorLocation;

	/** 上次选择的移动方向 */
	ENeonAIMoveDirection LastDirection;

	void Reset()
	{
		StartLocation = FAISystem::InvalidLocation;
		StartTimeStamp = 0.f;
		TargetLocation = FAISystem::InvalidLocation;
		LastDirection = ENeonAIMoveDirection::Forward;
		TargetActorLocation = FAISystem::InvalidLocation;
	}
};

/**
 * 行为树服务：为 AI 计算接近目标的移动点，支持直线、ZigZag、侧向与曲线等策略。
 * 输出黑板键为 OutPosition。
 */
UCLASS(DisplayName = "NeonAI_FindApproachPosition", Category="NeonAI")
class UNeonAIBTService_FindApproachPosition : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_FindApproachPosition();

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	virtual uint16 GetInstanceMemorySize() const override;

	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;

	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

	FVector CalcApproachPosition(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const;

	/** 攻击目标 Actor 黑板键 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Attack Target", ToolTip = "攻击目标 Actor 的 Blackboard Key"))
	FBlackboardKeySelector TargetToAttack;

	/** 输出位置黑板键 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Attack Position", ToolTip = "输出的接近位置 Blackboard Key"))
	FBlackboardKeySelector OutPosition;

	/** 寻点策略 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node", meta = (ToolTip = "选择接近目标的寻点策略"))
	ENeonAIFindApproachPositionType FindApproachPositionType;

	/** 近距离 ZigZag 角度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (ClampMin = 5, UIMin = 5, ClampMax = 90, UIMax = 90, EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides, ToolTip = "靠近目标时使用的 ZigZag 角度"))
	float NearZigZagMoveAngle = 30.f;

	/** 远距离 ZigZag 角度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (ClampMin = 5, UIMin = 5, ClampMax = 90, UIMax = 90, EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides, ToolTip = "远离目标时使用的 ZigZag 角度"))
	float FarZigZagMoveAngle = 10.f;

	/** 目标视角大小 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Lateral", meta = (ClampMin = 5, UIMin = 5, ClampMax = 90, UIMax = 90, EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::Lateral", EditConditionHides, ToolTip = "用于计算侧向接近的目标视野角度"))
	float TargetFOV;

	/** 目标视野大小与距离的曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Lateral", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::Lateral", EditConditionHides, ToolTip = "距离越远视野越大可用曲线调整"))
	TObjectPtr<UCurveFloat> TargetFOVToDistanceCurve;

	/** 侧向移动时的前向夹角（0 表示纯侧向） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Lateral", meta = (ClampMin = -30, UIMin = -30, ClampMax = 80, UIMax = 80, EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::Lateral", EditConditionHides, ToolTip = "数值越大，前向分量越大"))
	float ForwardAngle;

	/** 单次移动时长（无曲线时生效） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Frequency", meta = (ClampMin = 0.1, UIMin = 0.1, ClampMax = 10, UIMax = 20, EditCondition="MoveTimeToDistanceCurve==nullptr", DisplayName = "Move Time (Fixed)", ToolTip = "未设置曲线时的寻点间隔"))
	float MoveTime;

	/** 距离到寻点间隔的曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Frequency", meta = (DisplayName = "Move Time By Distance", ToolTip = "根据 2D 距离计算寻点间隔"))
	TObjectPtr<UCurveFloat> MoveTimeToDistanceCurve;

	/** 距离到寻点间隔的运行时曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Frequency", meta = (EditCondition = "MoveTimeToDistanceCurve == nullptr", EditConditionHides, ToolTip = "不引用曲线资产的备用曲线"))
	FRuntimeFloatCurve MoveTimeToDistanceRuntimeCurve;

	/** 开启目标追踪（目标移动超过阈值立即重新寻点） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Frequency", meta = (ToolTip = "目标移动超过阈值时立即重新寻点"))
	uint32 bTrackGoal : 1;

	/** 目标移动阈值（触发立即寻点） */
	UPROPERTY(EditAnywhere, Category = "Node | Find Point Frequency", meta=(ClampMin = 10, UIMin = 10, ClampMax = 1000, UIMax = 1000, EditCondition = bTrackGoal, EditConditionHides, ToolTip = "目标位置变化超过该值时重新寻点"))
	float TrackRange;

	/** 单次寻点最大距离 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (DisplayName = "Max Move Distance", ToolTip = "单次寻点最大距离"))
	float MoveDistance;

	/** 单次寻点最小距离 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (DisplayName = "Min Move Distance", ToolTip = "单次寻点最小距离"))
	float MinMoveDistance = 500.f;

	/** 寻点距离随机比例范围 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (DisplayName = "Random Distance Ratio", ToolTip = "随机距离比例范围"))
	FVector2D DistanceRange = FVector2D(0.3, 0.6);

	/** 到达目标点后是否重新寻点 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (ToolTip = "达到旧目标点后是否立即寻新点"))
	uint8 bFindNewLocationWhenReachedLastPoint : 1 = true;

	/** 判定到达目标点的距离阈值 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta=(EditCondition = "bFindNewLocationWhenReachedLastPoint", EditConditionHides, DisplayName = "Acceptable Radius", ToolTip = "达到目标点的距离阈值"))
	float AcceptableDistance = 100.f;

	/** 选择特殊点的概率-距离曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (ToolTip = "概率随距离变化的曲线"))
	TObjectPtr<UCurveFloat> ProbabilityToDistanceCurve;

	/** 选择特殊点的概率-距离运行时曲线 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta=(EditCondition = "ProbabilityToDistanceCurve == nullptr", EditConditionHides, ToolTip = "不引用资产的运行时曲线"))
	FRuntimeFloatCurve ProbabilityToDistanceRuntimeCurve;

	/** Z 轴阈值，超过则直接返回目标位置 */
	UPROPERTY(EditAnywhere, Category = "Node | Find Point Control", meta=(ClampMin = 10, UIMin = 10, ClampMax = 1000, UIMax = 1000, ToolTip = "Z 轴差过大时直接使用目标位置"))
	float ZThreshold;

	/** 最终方向角度随机偏移 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (ClampMin = 0, UIMin = 0, ClampMax = 30, UIMax = 30, ToolTip = "对移动方向添加随机角度偏移"))
	float AngleDeviation;

	/** 开启目标移动预测 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (ToolTip = "预测目标未来位置用于寻点"))
	uint32 bPredictTargetLocation : 1;

	/** 最大预测时间 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (ClampMin = 0, UIMin = 0, ClampMax = 5, UIMax = 5, EditCondition = bPredictTargetLocation, EditConditionHides, ToolTip = "预测目标位置的最大时间"))
	float MaxPredictTime;

	// UPROPERTY(EditAnywhere, Category = "Node | CheckThreshold", meta=(ClampMin = 10, UIMin = 10, ClampMax = 1000, UIMax = 1000, EditCondition = bCheckTooFastTargetSpeed))
	// float TooFastTargetSpeed;

	// 在目标视锥外时，使用默认移动方向
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	// uint32 bUseDefaultPositionWhenOutOfFrustum : 1;

	/** 开启过近检测 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control | Advaned", meta = (EditCondition = "ProbabilityToDistanceCurve == nullptr", ToolTip = "过近时直接使用目标位置"))
	uint32 bCheckTooClose : 1;

	/** 过近距离阈值 */
	UPROPERTY(EditAnywhere, Category = "Node | Find Point Control | Advaned", meta=(EditCondition = bCheckTooClose, EditConditionHides, ClampMin = 10, UIMin = 10, ClampMax = 1000, UIMax = 1000, ToolTip = "距离过近时直接返回目标位置"))
	float TooCloseDistance;

	/** 开启过远检测 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control | Advaned", meta = (EditCondition = "ProbabilityToDistanceCurve == nullptr", ToolTip = "过远时直接使用目标位置"))
	uint32 bCheckTooFar : 1;

	/** 过远距离阈值 */
	UPROPERTY(EditAnywhere, Category = "Node | Find Point Control | Advaned", meta=(EditCondition = bCheckTooFar, EditConditionHides, ClampMin = 500, UIMin = 500, ClampMax = 10000, UIMax = 10000, ToolTip = "距离过远时直接返回目标位置"))
	float TooFarDistance;

	/** 射线检测通道（目前保留配置） */
	UPROPERTY(EditAnywhere, Category = "Node | New Point Test", meta=(EditCondition = bTraceCollision, EditConditionHides, ToolTip = "射线检测通道（当前逻辑未使用）"))
	TEnumAsByte<ECollisionChannel> TraceCollisionChannel;

	/** 是否将位置投射到导航网格 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | New Point Test", meta = (ToolTip = "将候选点投射到 NavMesh 进行修正"))
	uint8 bCheckPositionNavigable : 1;

	/** 开启 Visual Log 调试输出 */
	UPROPERTY(Category = Debug, EditAnywhere, meta = (ToolTip = "启用 Visual Log 输出寻点过程"))
	uint32 bDebug : 1;

	/** Debug 图形持续时间（Visual Log 不受此影响） */
	UPROPERTY(Category = Debug, EditAnywhere, meta = (EditCondition = bDebug, ToolTip = "保留字段；Visual Log 不使用持续时间"))
	float DebugTime;
};
