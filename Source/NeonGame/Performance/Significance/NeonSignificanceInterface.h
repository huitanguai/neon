#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NeonSignificanceInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UNeonSignificanceInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Significance适配接口，根据传入的Significance切换LOD实现
 */
class INeonSignificanceInterface
{
	GENERATED_BODY()

public:

	virtual void ApplySignificance() = 0;
	
};