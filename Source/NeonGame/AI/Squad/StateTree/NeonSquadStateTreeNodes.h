#pragma once

#include "StateTreeConditionBase.h"
#include "StateTreeEvaluatorBase.h"
#include "StateTreeTaskBase.h"
#include "NeonSquadStateTreeNodes.generated.h"

USTRUCT(meta = (Hidden))
struct FNeonSquadStateTreeTaskBase : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()
};

USTRUCT(meta = (Hidden))
struct FNeonSquadStateTreeEvaluatorBase : public FStateTreeEvaluatorCommonBase
{
	GENERATED_BODY()
};

USTRUCT(meta = (Hidden))
struct FNeonSquadStateTreeConditionBase : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()
};
