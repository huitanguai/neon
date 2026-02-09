#pragma once
#include "CoreMinimal.h"
#include "AI/Condition/NeonAIInjuredCondition.h"
#include "AI/Decorators/NeonBTDecorator.h"
#include "BehaviorTree/ValueOrBBKey.h"
#include "NeonAIBTDecorator_IsInjured.generated.h"

struct FNeonAIBTDecorator_IsInjuredMemory
{
	uint8 bLastRawResult : 1;
};

UCLASS(DisplayName = "IsInjured", Category="NeonAI")
class UNeonAIBTDecorator_IsInjured : public UNeonBTDecorator
{
	GENERATED_BODY()

public:

	UNeonAIBTDecorator_IsInjured();

	//~ Begin UObject Interface
	virtual void PostLoad() override;
	//~ End UObject Interface

	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;
	virtual uint16 GetInstanceMemorySize() const override;
protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnNodeDeactivation(FBehaviorTreeSearchData& SearchData, EBTNodeResult::Type NodeResult) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	UPROPERTY(EditAnywhere)
	FNeonAIInjuredConditionQueryDefinition QueryDefinition;
};
