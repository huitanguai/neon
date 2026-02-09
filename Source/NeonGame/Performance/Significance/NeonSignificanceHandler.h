#pragma once
#include "CoreMinimal.h"
#include "NeonSignificanceTypes.h"
#include "NeonSignificanceHandler.generated.h"

class INeonSignificanceInterface;

UCLASS()
class UNeonSignificanceHandlerBase : public UNeonSignificanceProfileObjectBase
{
	GENERATED_BODY()

public:
	
};

UCLASS(Abstract)
class UNeonSignificanceEventHandler : public UNeonSignificanceHandlerBase
{
	GENERATED_BODY()

public:

	UNeonSignificanceEventHandler()
	{
		bApplyProfileOnInitialization = false;
		bRevertProfileOnDeInitialization = true;
	}
};


UCLASS()
class UNeonSignificanceDisableOverlapHandler : public UNeonSignificanceHandlerBase
{
	GENERATED_BODY()

public:

	virtual void ApplyProfile() override;
	virtual void RevertProfile() override;
};

UCLASS()
class UNeonSignificanceInterfaceHandler : public UNeonSignificanceHandlerBase
{
	GENERATED_BODY()

public:

	TScriptInterface<INeonSignificanceInterface> SignificanceInterface;
};