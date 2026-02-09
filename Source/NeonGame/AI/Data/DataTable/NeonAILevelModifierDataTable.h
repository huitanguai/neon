#pragma once

#include "Engine/DataTable.h"
#include "NeonAILevelModifierDataTable.generated.h"

USTRUCT(BlueprintType, DisplayName = "AI等级修正表")
struct FNeonAILevelModifierDataTable : public FTableRowBase
{
	GENERATED_BODY()

	// //等级
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Leveling", meta = (ClampMin = "1"))
	// int32 Level = 1;

	//生命值倍率
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0.1"))
	float HealthMultiplier = 1.f;
};
