

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AngelscriptCode/Public/BaseClasses/ScriptWorldSubsystem.h"

#include "NeonAIDebugPatrolSubsystem.generated.h"


class UIndicatorDescriptor;
class UUserWidget;
/**
 * 
 */
UCLASS(Abstract, Blueprintable)
class NEONGAME_API UScriptNeonAIDebugPatrolSubsystem : public UScriptWorldSubsystem
{
	GENERATED_BODY()

public:

public:
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void OnDebugPatrol();

};
