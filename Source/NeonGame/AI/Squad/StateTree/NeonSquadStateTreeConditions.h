#pragma once

#include "AI/Squad/StateTree/NeonSquadStateTreeNodes.h"
#include "NeonSquadStateTreeConditions.generated.h"

class UNeonSquadController;

USTRUCT()
struct FNeonSquadStateTreeConditionInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<UNeonSquadController> SquadController = nullptr;

	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

USTRUCT(meta = (DisplayName = "Has Valid Leader", Category = "NeonSquad"))
struct FNeonSquadStateTreeCondition_HasValidLeader : public FNeonSquadStateTreeConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeConditionInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT(meta = (DisplayName = "Can Update Formation (Legacy)", Category = "NeonSquad"))
struct FNeonSquadStateTreeCondition_CanUpdateFormation : public FNeonSquadStateTreeConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNeonSquadStateTreeConditionInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};
