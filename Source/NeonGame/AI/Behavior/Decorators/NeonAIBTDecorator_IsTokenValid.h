#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "NeonAIBTDecorator_IsTokenValid.generated.h"

struct FNeonAIBTDecorator_IsTokenValidMemory
{
	uint8 bLastRawResult : 1;
};

UCLASS(DisplayName="Is Token Valid", Category="NeonAI")
class UNeonAIBTDecorator_IsTokenValid : public UBTDecorator
{
	GENERATED_BODY()

public:
	UNeonAIBTDecorator_IsTokenValid();

	virtual void PostLoad() override;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;
	virtual uint16 GetInstanceMemorySize() const override;
protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Target Actor"))
	FBlackboardKeySelector TargetActorKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Node)
	FGameplayTagContainer CheckTokens;
};
