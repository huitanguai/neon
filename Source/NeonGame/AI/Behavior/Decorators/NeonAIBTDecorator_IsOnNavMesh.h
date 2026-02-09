#pragma once
#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "NeonAIBTDecorator_IsOnNavMesh.generated.h"

struct FNeonAIBTDecorator_IsOnNavMeshMemory
{
    uint8 bLastRawResult : 1;
};

class UBehaviorTreeComponent;
class AAIController;

UCLASS(DisplayName = "IsOnNavMesh", Category="NeonAI")
class NEONGAME_API UNeonAIBTDecorator_IsOnNavMesh : public UBTDecorator
{
    GENERATED_BODY()
    
public:
    UNeonAIBTDecorator_IsOnNavMesh();

protected:
    virtual void PostLoad() override;
    virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
    virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

    virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
    virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;
    virtual uint16 GetInstanceMemorySize() const override;

    UPROPERTY(Category=Decorator, EditAnywhere, meta=(EditCondition=bEnableTick, EditConditionHides, ClampMin = 0.f, ClampMax = 5.f, UIMin = 0.f, UIMax = 5.f))
    float TickInterval = 1.f;

    // 是否过滤掉掉AI在空中或下落状态时的导航网格检查
    UPROPERTY(Category=Decorator, EditAnywhere)
    uint8 bFilterFallingState : 1 = true;
};
