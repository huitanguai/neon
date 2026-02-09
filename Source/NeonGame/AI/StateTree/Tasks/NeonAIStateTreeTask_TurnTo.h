#pragma once

#include "AIHelpers.h"
#include "AI/StateTree/NeonAIStateTreeNodes.h"
#include "NeonAIStateTreeTask_TurnTo.generated.h"

class AAIController;

USTRUCT()
struct FNeonAIStateTreeTurnToInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	UPROPERTY(EditAnywhere, Category = Parameter)
	FVector TargetPoint = FAISystem::InvalidLocation;

	UPROPERTY(EditAnywhere, Category = Parameter)
	TWeakObjectPtr<AActor> TargetActor = nullptr;
	
	/** Success condition precision in degrees */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
	float Precision = 5.f;

	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bTurnInPlace = true;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.1",  EditCondition = "bTurnInPlace", EditConditionHides))
	float TurnRate = 10.f;

	float CachedTurnRate = 0.f;

	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bClearFocusOnExit = true;
};

USTRUCT(meta = (DisplayName = "Turn To", Category = "NeonAI"))
struct FNeonAIStateTreeTask_TurnTo : public FNeonAIStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonAIStateTreeTurnToInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonAIStateTreeTask_TurnTo();

	virtual  EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void StateCompleted(FStateTreeExecutionContext& Context, const EStateTreeRunStatus CompletionStatus, const FStateTreeActiveStates& CompletedActiveStates) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
	virtual FName GetIconName() const override
	{
		return FName("StateTreeEditorStyle|Node.Movement");
	}
	virtual FColor GetIconColor() const override
	{
		return UE::StateTree::Colors::Grey;
	}
#endif
};
