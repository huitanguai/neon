// NeonAIBTService_LittleJump.h
#pragma once

#include "CoreMinimal.h"
#include "AI/NeonAICommon.h"
#include "AI/Services/NeonBTService.h"
#include "Animation/AnimMontage.h"
#include "NeonAIBTService_LittleJump.generated.h"

USTRUCT(BlueprintType)
struct FNeonAILittleJumpData
{
    GENERATED_BODY()

	/** 跳跃方向 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "对应的跳跃方向"))
    ENeonAIMoveDirection Direction = ENeonAIMoveDirection::Forward;

	/** 方向概率倍率 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "该方向的概率倍率"))
    float ProbabilityScale = 1.f;

	/** 方向对应的蒙太奇集合 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "该方向可用的跳跃蒙太奇"))
    TArray<TObjectPtr<UAnimMontage>> Montages;
};

struct FNeonAIBTService_LittleJumpMemory
{
    FVector StartLocation;
    float StartTimeStamp;
    bool bIsJumping;
    bool bChangedFocusState;
};

/**
 * 行为树服务：按概率进行小跳，支持方向蒙太奇与跳跃距离配置。
 */
UCLASS(DisplayName = "NeonAI_LittleJump", Category="NeonAI")
class UNeonAIBTService_LittleJump : public UNeonBTService
{
    GENERATED_BODY()

public:
    UNeonAIBTService_LittleJump();

    virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
    virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

    virtual uint16 GetInstanceMemorySize() const override;
    virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
    virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

protected:
    void ProbabilityPerformJump(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory);
    void PerformJump(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory);
    UAnimMontage* SelectMontage(ENeonAIMoveDirection Direction) const;

	/** 跳跃目标位置黑板键 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (ToolTip = "跳跃目标位置 Blackboard Key"))
    FBlackboardKeySelector JumpTargetLocation;

	/** 跳跃目标 Actor 黑板键 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (ToolTip = "跳跃目标 Actor Blackboard Key"))
    FBlackboardKeySelector JumpTargetActor;

	/** 跳跃概率（0-1），无曲线时生效 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ClampMin = 0.0f, ClampMax=1.f, UIMin = 0.f, UIMax = 1.f, EditCondition = "JumpProbabilityCurve == nullptr", ToolTip = "未设置曲线时的跳跃概率"))
    float JumpProbability;

	/** 跳跃概率随距离变化的曲线 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "按距离调整跳跃概率"))
    TObjectPtr<UCurveFloat> JumpProbabilityCurve;

	/** 跳跃速度 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ClampMin = 0.0f, ToolTip = "水平跳跃速度"))
    float JumpVelocity;

	/** 跳跃距离 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ClampMin = 0.0f, ToolTip = "期望跳跃距离"))
    float JumpDistance;

	/** 跳跃距离随机偏差 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ClampMin = 0.0f, ToolTip = "跳跃距离的随机偏差"))
    float DistanceDeviation;

	/** 各方向跳跃数据 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Animation, meta = (ToolTip = "按方向配置蒙太奇和概率倍率"))
    TArray<FNeonAILittleJumpData> JumpDataArray;

	/** 蒙太奇时间扩展倍率 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ClampMin = 1.f, ClampMax=1.5f, UIMin = 1.f, UIMax = 1.5f, ToolTip = "蒙太奇播放时间延长倍率"))
    float MontageTimeExtensionFactor;

	/** 服务生效后的首次跳跃延迟 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ClampMin = 0.0f, ClampMax=5.f, UIMin = 0.f, UIMax = 5.f, ToolTip = "服务生效后延迟多久开始第一次跳跃"))
    float FirstPerformJumpDelayTime;

	/** Debug 图形持续时间（Visual Log 不使用） */
    UPROPERTY(EditAnywhere, Category = Debug, meta=(EditCondition = bDebug, ToolTip = "保留字段，Visual Log 不使用"))
    float DebugTime;

	/** 跳跃时关闭 Focus */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "跳跃过程中关闭 Focus"))
    uint32 bDisableFocusWhenJump : 1;

	/** 允许跳出目标位置 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (ToolTip = "允许跳出目标位置之外"))
    uint32 bCanJumpOutOfTarget : 1;

	/** 使用可靠网络蒙太奇 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Animation, meta = (ToolTip = "使用 Reliable 的蒙太奇广播"))
    uint32 bUseReliableMontage : 1;

	/** 是否在服务器上播放蒙太奇 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Animation, meta = (ToolTip = "在服务器上播放蒙太奇"))
    uint8 bPlayMontageOnServer : 1 = true;

	/** 开启 Visual Log 调试输出 */
    UPROPERTY(EditAnywhere, Category = Debug, meta = (ToolTip = "启用 Visual Log 输出跳跃过程"))
    uint32 bDebug : 1;
};
