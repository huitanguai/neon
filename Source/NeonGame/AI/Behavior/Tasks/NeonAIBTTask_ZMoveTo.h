#pragma once

#include "BehaviorTree/Tasks/BTTask_MoveTo.h"
#include "AI/NeonAICommon.h"
#include "AI/Behavior/Services/NeonAIBTService_FindApproachPosition.h"
#include "NeonAIBTTask_ZMoveTo.generated.h"

#define POINTS_MAX_NUM 20
struct FBTZMoveToTaskMemory
{
	/** Move request ID */
	FAIRequestID MoveRequestID;

	//上次查询的起点
	FVector LastStartLocation;

	//上次查询的终点
	FVector LastDestLocation;

	//上次查询的算完之后决定去的中间点
	FVector PreviousGoalLocation;

	FVector LastCalcPoints[POINTS_MAX_NUM];

	TWeakObjectPtr<UAITask_MoveTo> Task;

	//float LastLateralTime;

	//是否已经计算过绕行策略
	uint8 bHasCalcAroundState : 1;

	ENeonAIMoveDirection CachedDirection;

	float LastCalcDirTime;

	uint8 bNeedReExecuteMoveTask : 1;

	uint8 bObserverCanFinishTask : 1;

};


UCLASS(DisplayName = "Neon ZMoveTo", Category = "NeonAI")
class UNeonAIBTTask_ZMoveTo : public UBTTask_MoveTo
{
	GENERATED_BODY()

	UNeonAIBTTask_ZMoveTo();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type PerformMoveTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;
	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;
	virtual void OnGameplayTaskDeactivated(UGameplayTask& Task) override;
public:
	// 攻击目标
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Attack Target"))
	//FBlackboardKeySelector TargetToAttack;

		// 查找点方式
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node")
	ENeonAIFindApproachPositionType FindApproachPositionType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node")
	float ReclacNextPointRadius = 60.f;
	
#pragma region ZigZag
	// 横轴为与目标点的距离，纵轴为每次折线的移动距离 如果距离目标的距离小于折线距离，则直接朝目标移动
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	FRuntimeFloatCurve ZigZagDistanceCurve;

	// Z字形 移动角度  距离范围
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	FVector2D NearFarZigZagDistance = FVector2D(1000.f, 2000.f);

	// Z字形 远距离移动角度 每次在里面随机
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	FVector2D FarZigZagMoveAngle = FVector2D(0.f, 22.5f);

	// Z字形 近距离移动角度 每次在里面随机
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	FVector2D NearZigZagMoveAngle = FVector2D(30.f,55.f);

	// Z字形移动 每次移动会进行一次高角度随机，直接90度横移，之后就进入cd，一段时间不进行横移
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	float LateralCoolDown = 5.f;

	//小于这个距离才会分左，中，右三种移动方式，否则远距离直接进行foward
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	float MaxRandomDirectionAngleDistance = 4000.f;

	//大于这个距离才会分左，中，右三种移动方式
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	float RandomDirectionAngleDistance = 2000.f;

	//如果主角移动超过这个距离，就可以重新计算绕行策略
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	float ReCalcAroundDistance = 1000.f;

	//当横移大于一定角度就开始逼近
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	float EndAroundCosAngle = 0.717f;
	//距离目标点可以跳跃的范围
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	FVector2D AllowJumpDistanceRange = FVector2D(300,800.f);

	//在这个cd内，左右策略不会改变
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	float ReCalcDirectionCoolDown = 15.f;

	//跳跃的概率
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | ZigZag", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::ZigZag", EditConditionHides))
	float JumpChance = 0.4f;
#pragma endregion

#pragma region Bezier
	//贝塞尔曲线的点 = 距离/PerCurveNumDist，点越多越精准，但是消耗越高(最多20个点)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::Bezier", EditConditionHides))
	float	PerCurveNumDist = 100.f;

	// 目标距离一开始的位置 超过这个距离就会以 一开始 的位置再算一次
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::Bezier", EditConditionHides))
	float ReCalcDistance1 = 200.f;

	//  目标距离一开始的位置 超过这个距离就会以 当前的 位置再算一次
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::Bezier", EditConditionHides))
	float ReCalcDistance2 = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::Bezier", EditConditionHides))
	bool bIsNeedSecondPoint;

	// 第一个点的垂直距离计算曲线，横轴是距离目标点的位置，纵轴是距离起始点的距离,一般第一个点的距离数值要大于第二个点，这样才能让
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::Bezier", EditConditionHides))
	FRuntimeFloatCurve ControlPoint1VerticalDistCurve;

	// 第一个点的水平方向距离计算曲线
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (EditCondition = "FindApproachPositionType == ENeonAIFindApproachPositionType::Bezier", EditConditionHides))
	FRuntimeFloatCurve ControlPoint1HorizonalDistCurve;

	// 超过这个距离就会再选点
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (EditCondition = "bIsNeedSecondPoint", EditConditionHides))
	FRuntimeFloatCurve ControlPoint2VerticalDistCurve;

	// 超过这个距离就会再选点
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | Find Point Control", meta = (EditCondition = "bIsNeedSecondPoint", EditConditionHides))
	FRuntimeFloatCurve ControlPoint2HorizonalDistCurve;

#pragma endregion

	/** Whether to validate predicted location against navmesh */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Node | New Point Test")
	uint8 bCheckPositionNavigable : 1;

	// 开启Debug显示选点
	UPROPERTY(Category = Debug, EditAnywhere)
	uint32 bDebug : 1;

	// Debug绘制图形存在时长
	UPROPERTY(Category = Debug, EditAnywhere, meta = (EditCondition = bDebug))
	float DebugTime;




protected:
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds);

	void ReExectueMoveTask(UBehaviorTreeComponent& OwnerComp, FBTZMoveToTaskMemory* MyMemory);

	FVector CalcApproachPosition(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory);

};
