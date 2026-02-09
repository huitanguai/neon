// Neon Acceleration DA

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NeonSpeedScaleDataAsset.generated.h"

/**
 * Neon速度缩放配置数据资产
 */
UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UNeonSpeedScaleDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UNeonSpeedScaleDataAsset();

public:
	// === StrideScale配置（限制步幅，避免动画变形） ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stride Scale", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	float MinStrideScale;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stride Scale", meta = (ClampMin = "1.0", ClampMax = "3.0", UIMin = "1.0", UIMax = "3.0"))
	float MaxStrideScale;

	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};