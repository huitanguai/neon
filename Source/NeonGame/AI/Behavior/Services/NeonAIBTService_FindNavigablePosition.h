#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "NeonAIBTService_FindNavigablePosition.generated.h"

/**
 * 寻点服务内存：记录上次搜索角度与结果。
 */
struct FNeonAIBTService_FindNavPosMemory
{
	/** 上次尝试的角度 */
	float LastTestAngle;
	/** 尝试次数，用于调整搜索策略 */
	int32 TestCount;
	/** 上次搜索的点位置 */
	FVector LastSearchPoint;
	/** 上次搜索是否成功 */
	bool bLastSearchSucceeded;
};

/**
 * 行为树服务：为不在 NavMesh 上的 AI 寻找附近可导航点。
 */
UCLASS(DisplayName = "Find Navigable Position", Category="NeonAI")
class NEONGAME_API UNeonAIBTService_FindNavigablePosition : public UBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_FindNavigablePosition();

	/** 最小搜索距离 */
	UPROPERTY(EditAnywhere, Category = "Navigation", meta = (ToolTip = "搜索的最小距离"))
	float MinSearchDistance;

	/** 每次搜索的距离增量基础值 */
	UPROPERTY(EditAnywhere, Category = "Navigation", meta = (ToolTip = "搜索距离的增量步长"))
	float DistanceIncrement;

	/** 每次搜索的角度增量基础值 */
	UPROPERTY(EditAnywhere, Category = "Navigation", meta = (ToolTip = "搜索角度的增量步长"))
	float AngleIncrement;

	/** 角度增量的随机范围 */
	UPROPERTY(EditAnywhere, Category = "Navigation", meta = (ToolTip = "角度增量的随机扰动范围"))
	float RandomAngleVariance;

	/** 最大可接受的高度差，AI 能够攀爬的最大高度 */
	UPROPERTY(EditAnywhere, Category = "Navigation", meta = (ToolTip = "可接受的最大高度差"))
	float MaxHeightDifference;

	/** 是否优先搜索 AI 背后的位置 */
	UPROPERTY(EditAnywhere, Category = "Search Strategy", meta = (ToolTip = "优先在背后扇形内搜索"))
	bool bPrioritizeBackPositions;

	/** 初始搜索角度（相对于 AI 朝向的偏移），180 为正后方 */
	UPROPERTY(EditAnywhere, Category = "Search Strategy", meta = (EditCondition = "bPrioritizeBackPositions", ClampMin = "0.0", ClampMax = "360.0", ToolTip = "背后优先时的初始偏移角"))
	float InitialSearchAngleOffset;
	
	/** 背后优先搜索的角度范围（以正后方为中心的夹角） */
	UPROPERTY(EditAnywhere, Category = "Search Strategy", meta = (EditCondition = "bPrioritizeBackPositions", ClampMin = "0.0", ClampMax = "360.0", ToolTip = "背后搜索扇形角度"))
	float BackSearchAngleRange;
	
	/** 在背后搜索失败后的最大尝试次数，超过后扩展到全方位 */
	UPROPERTY(EditAnywhere, Category = "Search Strategy", meta = (EditCondition = "bPrioritizeBackPositions", ClampMin = "1", ToolTip = "背后搜索失败后转为全向搜索的阈值"))
	int32 MaxBackSearchAttempts;

	/** 是否启用射线检测验证路径可达性 */
	UPROPERTY(EditAnywhere, Category = "Ray Trace", meta = (ToolTip = "启用射线检测验证路径是否被遮挡"))
	bool bEnableRayTrace;
	
	/** 射线检测使用的碰撞通道 */
	UPROPERTY(EditAnywhere, Category = "Ray Trace", meta = (EditCondition = "bEnableRayTrace", ToolTip = "射线检测的碰撞通道"))
	TEnumAsByte<ECollisionChannel> RayTraceChannel;
	
	/** 射线检测时是否考虑角色高度 */
	UPROPERTY(EditAnywhere, Category = "Ray Trace", meta = (EditCondition = "bEnableRayTrace", ToolTip = "考虑角色高度进行射线检测"))
	bool bConsiderCharacterHeight;
	
	/** 射线检测的垂直偏移（相对于 AI 中心点） */
	UPROPERTY(EditAnywhere, Category = "Ray Trace", meta = (EditCondition = "bEnableRayTrace && bConsiderCharacterHeight", ToolTip = "射线检测高度偏移"))
	float RayTraceHeightOffset;
	
	/** 射线检测失败后是否继续尝试其他点 */
	UPROPERTY(EditAnywhere, Category = "Ray Trace", meta = (EditCondition = "bEnableRayTrace", ToolTip = "射线失败时是否继续搜索"))
	bool bContinueAfterRayTraceFail;

	/** 存储找到的位置的黑板键 */
	UPROPERTY(EditAnywhere, Category = "Blackboard", meta = (ToolTip = "输出可导航位置的 Blackboard Key"))
	FBlackboardKeySelector TargetLocationKey;
	
	/** 是否启用 Visual Log 调试 */
	UPROPERTY(EditAnywhere, Category = "Debug", meta = (ToolTip = "启用 Visual Log 输出搜索过程"))
	bool bDebug;
	
	/** Debug 绘制持续时间（Visual Log 不使用） */
	UPROPERTY(EditAnywhere, Category = "Debug", meta = (EditCondition = "bDebug", ToolTip = "保留字段，Visual Log 不使用"))
	float DebugDrawDuration;

protected:
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual uint16 GetInstanceMemorySize() const override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

private:
	/** 尝试在给定角度和距离处寻找导航点 */
	bool TryFindNavigablePoint(UBehaviorTreeComponent& OwnerComp, const FVector& StartLocation, float Angle, float Distance, FVector& OutLocation) const;
	
	/** 通过射线检测验证到目标点的路径是否可用 */
	bool IsPathClearByRayTrace(UBehaviorTreeComponent& OwnerComp, const FVector& StartLocation, const FVector& EndLocation) const;
	
	/** 输出 Debug 信息 */
	void DrawDebugInfo(UBehaviorTreeComponent& OwnerComp, const FVector& StartLocation, const FVector& TargetPoint,
		const FVector& ProjectedLocation, bool bSuccess, float Angle, float Distance) const;
		
	/** 计算基于 AI 朝向的搜索角度 */
	float CalculateSearchAngle(const APawn* ControlledPawn, FNeonAIBTService_FindNavPosMemory* InstanceMemory) const;
};
