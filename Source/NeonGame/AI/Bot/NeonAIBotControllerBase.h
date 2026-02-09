#pragma once

#include "CoreMinimal.h"
#include "AI/Character/NeonAIController.h"
#include "Player/LyraPlayerBotController.h"
#include "NeonAIBotControllerBase.generated.h"

UCLASS()
class ANeonAIBotControllerBase : public ALyraPlayerBotController
{
	GENERATED_BODY()

public:
	ANeonAIBotControllerBase(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void PostInitializeComponents() override;
};
