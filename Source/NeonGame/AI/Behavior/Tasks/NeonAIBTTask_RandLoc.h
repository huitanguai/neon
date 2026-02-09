#pragma once

#include "CoreMinimal.h"
#include "AI/Tasks/NeonBTTaskNode.h"
#include "NeonAIBTTask_RandLoc.generated.h"

UENUM(BlueprintType)
enum class ENeonBTTaskRandLocType : uint8
{
	Default UMETA(DisplayName = "原地Idle"),
	RoamRange UMETA(DisplayName = "巡逻范围"),
};

UCLASS(DisplayName="RandLoc", Category="NeonAI")
class NEONGAME_API UNeonAIBTTask_RandLoc : public UNeonBTTaskNode
{
	GENERATED_BODY()

	UNeonAIBTTask_RandLoc();
public:
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	virtual FString GetStaticDescription() const override
	{
		return  FString::Printf(TEXT("Rd(%s, %.1f, %d) -> %s"), *Input.SelectedKeyName.ToString(),
			RandLocType == ENeonBTTaskRandLocType::Default ? Range : 0.f, RandLocType, *Output.SelectedKeyName.ToString());
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Input Original Loc"))
	FBlackboardKeySelector Input;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard, meta = (DisplayName = "Output Target Loc"))
	FBlackboardKeySelector Output;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Blackboard)
	ENeonBTTaskRandLocType RandLocType;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Range = 1000.f;
};
