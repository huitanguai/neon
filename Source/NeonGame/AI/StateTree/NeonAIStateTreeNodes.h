#pragma once

#include "StateTreeConditionBase.h"
#include "StateTreeEvaluatorBase.h"
#include "StateTreeTaskBase.h"
#include "NeonAIStateTreeNodes.generated.h"

USTRUCT(meta = (Hidden))
struct FNeonAIStateTreeTaskBase : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()
	
};

USTRUCT(meta = (Hidden))
struct FNeonAIStateTreeEvaluatorBase : public  FStateTreeEvaluatorCommonBase
{
	GENERATED_BODY()
	
};

USTRUCT(meta = (Hidden))
struct FNeonAIStateTreeConditionBase : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()
	
};

