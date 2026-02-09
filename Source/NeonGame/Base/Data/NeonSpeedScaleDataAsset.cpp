// Neon Acceleration DA

#include "NeonSpeedScaleDataAsset.h"
#include "Engine/Engine.h"

UNeonSpeedScaleDataAsset::UNeonSpeedScaleDataAsset()
{
	// 只构造StrideScale，目前playrate完全解锁上下限制
	MinStrideScale = 0.0f;
	MaxStrideScale = 1.5f;
}

void UNeonSpeedScaleDataAsset::PostLoad()
{
	Super::PostLoad();
}

#if WITH_EDITOR
void UNeonSpeedScaleDataAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	
}
#endif