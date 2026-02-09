#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "NeonAIBTDecorator_IsTargetChange.generated.h"

struct FNeonAIBTDecorator_IsTargetChangeMemory
{
	//uint8 bLastRawResult : 1;
};

UCLASS(DisplayName="Is Target Change", Category="NeonAI")
class UNeonAIBTDecorator_IsTargetChange : public UBTDecorator
{
	GENERATED_BODY()

public:
	UNeonAIBTDecorator_IsTargetChange();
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Target Actor"))
	FBlackboardKeySelector TargetActorKey;
	
};
