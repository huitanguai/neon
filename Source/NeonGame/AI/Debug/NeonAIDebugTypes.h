#pragma once

#include "Templates/SubclassOf.h"
#include "NeonAIDebugTypes.generated.h"

USTRUCT(BlueprintType)
struct FNeonAIDebugActorClassConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<class UNeonDebugImGuiBase> DebuggerClass;
};
