#pragma once

#include "CoreMinimal.h"
#include "AI/Services/NeonBTService.h"
#include "NeonAIBTService_FindAttackPosition.generated.h"

/**
 * 行为树服务：根据目标与自身位置选择攻击点，优先脱离目标视锥或在过近时后退。
 * 输出黑板键为 OutPosition，适用于近战/远程移动换位。
 */
UCLASS(DisplayName = "FindAttackPosition", Category="NeonAI")
class UNeonAIBTService_FindAttackPosition : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_FindAttackPosition();

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	bool AdjustAttackPosition(const AActor* CurrentActor, const AActor* TargetActor, FVector& Position) const;

	/** 攻击目标 Actor 黑板键 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Attack Target", ToolTip = "攻击目标 Actor 的 Blackboard Key"))
	FBlackboardKeySelector TargetToAttack;

	/** 输出攻击位置黑板键 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Attack Position", ToolTip = "输出的攻击位置 Blackboard Key"))
	FBlackboardKeySelector OutPosition;

	/** 单次脱离目标视锥的移动距离 */
	UPROPERTY(EditAnywhere, Category = AI, meta=(ClampMin = "10", UIMin="10", ClampMax = "10000", UIMax = "1000", ToolTip = "脱离目标视锥时的移动距离"))
	float EscapeFrustumDistance;

	/** 过近距离阈值（触发后退） */
	UPROPERTY(EditAnywhere, Category = AI, meta=(ClampMin = "10", UIMin="10", ClampMax = "1000", UIMax = "1000", EditCondition=bBackwardWhenTooClose, DisplayName="TooCloseDistanceThreshold", ToolTip = "与目标过近时触发后退的距离阈值"))
	float DistanceThresholdToBackward;

	/** 单次后退距离 */
	UPROPERTY(EditAnywhere, Category = AI, meta=(ClampMin = "10", UIMin="10", ClampMax = "1000", UIMax = "1000", EditCondition=bBackwardWhenTooClose, ToolTip = "过近后退时的移动距离"))
	float BackwardDistance;

	/** 侧向随机移动距离 */
	UPROPERTY(EditAnywhere, Category = AI, meta=(ClampMin = "10", UIMin="10", ClampMax = "1000", UIMax = "1000", ToolTip = "随机侧向移动的距离"))
	float RandomMoveDistance;

	/** 目标视锥大小（度） */
	UPROPERTY(EditAnywhere, Category = AI, meta=(ClampMin = "5", UIMin="5", ClampMax = "180", UIMax = "180", ToolTip = "用于计算目标视锥大小"))
	float OverrideFOV;

	/** Z 轴距离阈值，超过则直接使用目标位置 */
	UPROPERTY(EditAnywhere, Category = AI, meta=(ClampMin = "50", UIMin="50", ClampMax = "500", UIMax = "500", ToolTip = "与目标 Z 轴差超过该值时直接使用目标位置"))
	float ZThreshold;

	// UPROPERTY(EditAnywhere, Category = AI, meta=(ClampMin = "0.0", UIMin="0.0", ClampMax = "180.0", UIMax = "180.0", EditCondition = bUseAngleDetection))
	// float AcceptableAngle;

	/** 射线检测碰撞通道 */
	UPROPERTY(EditAnywhere, Category = AI, meta=(EditCondition = bTraceCollision, ToolTip = "射线检测使用的碰撞通道"))
	TEnumAsByte<ECollisionChannel> TraceCollisionChannel;

	/** 是否启用射线检测以修正最终位置 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = AI, meta=(ToolTip = "启用后会进行射线检测修正位置"))
	uint32 bTraceCollision : 1;

	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = AI)
	// uint32 bUseAngleDetection : 1;

	/** 是否启用过近检测并触发后退 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = AI, meta=(ToolTip = "启用后在过近距离时后退"))
	uint32 bBackwardWhenTooClose : 1;

	/** 是否启用随机左右移动（脱离视锥失败或不在视锥内时） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = AI, meta=(ToolTip = "启用后在侧向移动时随机左右方向"))
	uint32 bRandomChooseEscapeDirection : 1;

	/** 开启 Visual Log 调试输出 */
	UPROPERTY(Category = Debug, EditAnywhere, meta=(ToolTip = "启用 Visual Log 输出选点过程"))
	uint32 bDebug : 1;
};
