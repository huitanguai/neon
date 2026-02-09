#pragma once

#include "UObject/Interface.h"
#include "NeonAIDebugInterface.generated.h"

UINTERFACE()
class UNeonAIDebugInterface : public UInterface
{
	GENERATED_BODY()
};

class INeonAIDebugInterface
{
	GENERATED_BODY()

public:
	virtual void DisplayDebug(class UCanvas* Canvas, const class FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) PURE_VIRTUAL(ThisClass::DisplayDebug, ); 
};
