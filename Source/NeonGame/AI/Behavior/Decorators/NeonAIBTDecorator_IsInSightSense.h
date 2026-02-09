#pragma once
#include "CoreMinimal.h"
#include "AI/Decorators/NeonBTDecorator.h"
#include "NeonAIBTDecorator_IsInSightSense.generated.h"

struct FNeonAibtDecorator_IsInSightSenseMemory
{
	uint8 bLastRawResult : 1;
};

UCLASS(DisplayName="Is In Sight Sense", Category="NeonAI")
class UNeonAIBTDecorator_IsInSightSense : public UNeonBTDecorator
{
	GENERATED_BODY()

public:
	UNeonAIBTDecorator_IsInSightSense();

	//~ Begin UObject Interface
	virtual void PostLoad() override;
	//~ End UObject Interface

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;
	virtual uint16 GetInstanceMemorySize() const override;
protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnNodeDeactivation(FBehaviorTreeSearchData& SearchData, EBTNodeResult::Type NodeResult) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual FString GetStaticDescription() const override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Target Actor"))
	FBlackboardKeySelector TargetActorKey;

	// 开启TimeWindow后，会检测视觉感知信息的触发时间是否在TimeWindow内，不在则返回false
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (EditCondition = "bUseTimeWindow", ClampMin = 0.f, ClampMax = 5.f, UIMin = 0.f, UIMax = 2.f))
	float TimeWindow = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node, meta = (InlineEditConditionToggle))
	uint8 bUseTimeWindow : 1;

	// 是否使用视觉感知信息的触发时间，使用感知信息的触发时间将会过滤掉感知信息残留的影响，只检测感知触发时间与当前时间的插值
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	uint8 bUseStimulusTime : 1 = true;
};
