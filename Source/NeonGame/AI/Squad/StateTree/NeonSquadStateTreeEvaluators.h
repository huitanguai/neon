#pragma once

#include "AI/Squad/StateTree/NeonSquadStateTreeNodes.h"
#include "AI/StateManage/NeonAIStateDefine.h"
#include "NeonSquadStateTreeEvaluators.generated.h"

class UNeonSquadController;
class AActor;

USTRUCT()
struct FNeonSquadStateTreeEvaluatorInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<UNeonSquadController> SquadController = nullptr;

	UPROPERTY(VisibleAnywhere, Category = Output)
	TObjectPtr<AActor> LeaderActor = nullptr;

	UPROPERTY(VisibleAnywhere, Category = Output)
	ENeonAIBehaviorState LeaderBehaviorState = ENeonAIBehaviorState::Idle;

	UPROPERTY(VisibleAnywhere, Category = Output)
	ENeonAIBehaviorStateGroup LeaderBehaviorGroup = ENeonAIBehaviorStateGroup::Relax;
};

USTRUCT(meta = (DisplayName = "Squad Runtime Evaluator", Category = "NeonSquad"))
struct FNeonSquadStateTreeEvaluator_Runtime : public FNeonSquadStateTreeEvaluatorBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeEvaluatorInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	FNeonSquadStateTreeEvaluator_Runtime();

	virtual void Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};
