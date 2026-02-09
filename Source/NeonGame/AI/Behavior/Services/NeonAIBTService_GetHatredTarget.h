#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "AI/Services/NeonBTService.h"
#include "GameplayTagContainer.h"
#include "NeonAIBTService_GetHatredTarget.generated.h"


UCLASS(DisplayName = "NeonAI_GetHatredTarget", Category="NeonAI")
class NEONGAME_API UNeonAIBTService_GetHatredTarget : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_GetHatredTarget();
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	
	// virtual void OnSearchStart(FBehaviorTreeSearchData& SearchData);
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	// 输出的对象Actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Hatred Target Actor"))
	FBlackboardKeySelector OutputTargetActor;
	

	// 输出的对象位置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Hatred Target Location"))
	FBlackboardKeySelector OutputTargetLocation;
};
