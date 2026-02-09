#pragma once

#include "animation/AnimSequence.h"
#include "SingleAnimNormalization.generated.h"

UCLASS()
class USingleAnimNormalization : public UObject
{

	GENERATED_BODY()
	
public:
	/** 归一化单个动画序列的缩放速率 */
	static bool NormalizeDynamicRate(UAnimSequence* theAnimSequence);
	
private:
	struct FVirtualAssetTrackData
	{
		/** Animation asset track data name */
		FName TrackName;

		/** Animation asset track bone poses time data */
		TArray<float> PosesTime;

		/** Animation asset track bone poses transform data */
		TArray<FTransform> PosesTransform;

		FVirtualAssetTrackData()
			: TrackName(NAME_None)
		{}
	};
	
};
