#pragma once
#include "CoreMinimal.h"
#include "NeonAIPerformanceCommon.generated.h"

UENUM(Blueprintable)
enum class ENeonAILOD : uint8
{
	High = 0,
	Medium = 1,
	Low = 2,
	Off = 3,
	Max
};

UENUM(Blueprintable)
enum class ENeonAIVisibility : uint8
{
	CanBeSeen,
	CulledByFrustum,
	CulledByDistance,
	Max
};

