#pragma once
#include "Character/LyraCharacterMovementComponent.h"
#include "NeonAIBotCharacterMovementComponentBase.generated.h"

UCLASS()
class UNeonAIBotCharacterMovementComponentBase : public ULyraCharacterMovementComponent
{
	GENERATED_BODY()

public:
	virtual bool CanPerformRotation() override;
};
