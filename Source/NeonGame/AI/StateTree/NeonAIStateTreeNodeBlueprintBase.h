#pragma once

#include "Blueprint/StateTreeConditionBlueprintBase.h"
#include "Blueprint/StateTreeConsiderationBlueprintBase.h"
#include "Blueprint/StateTreeEvaluatorBlueprintBase.h"
#include "Blueprint/StateTreeTaskBlueprintBase.h"
#include "NeonAIStateTreeNodeBlueprintBase.generated.h"


UCLASS(MinimalAPI, Abstract, Blueprintable)
class UNeonAIStateTreeTaskBlueprintBase : public UStateTreeTaskBlueprintBase
{
	GENERATED_BODY()
};

UCLASS(MinimalAPI, Abstract, Blueprintable)
class UNeonAIStateTreeConsiderationBlueprintBase : public UStateTreeConsiderationBlueprintBase 
{
	GENERATED_BODY()

public:
	
};

UCLASS(MinimalAPI, Abstract, Blueprintable)
class UNeonAIStateTreeConditionBlueprintBase : public UStateTreeConditionBlueprintBase
{
	GENERATED_BODY()

public:
	
};

UCLASS(MinimalAPI, Abstract, Blueprintable)
class UNeonAIStateTreeEvaluatorBlueprintBase : public UStateTreeEvaluatorBlueprintBase
{
	GENERATED_BODY()
};
