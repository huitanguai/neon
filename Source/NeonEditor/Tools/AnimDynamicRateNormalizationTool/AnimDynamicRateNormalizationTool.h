// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"
#include "Animation/AnimTypes.h"
#include "Editor/Blutility/Classes/AssetActionUtility.h"
#include "AnimDynamicRateNormalizationTool.generated.h"

class UAnimSequence;
/**
 * 动画动态速率归一化工具
 */
UCLASS(Blueprintable)
class UAnimDynamicRateNormalizationTool: public UAssetActionUtility
{
	GENERATED_BODY()
public:

	/** 执行动态速率归一化 */
	UFUNCTION(BlueprintCallable)
	void ExecuteDynamicRateNormalization(bool ResampleSpeedCurve = true);

private:
	FString ToolName = TEXT("AnimDynamicRateNormalizationTool");

	/** 执行实际的动态速率归一化操作 */
	bool PerformDynamicRateNormalization(UAnimSequence* AnimSequence, bool ResampleSpeedCurve);

	/** 骨骼轨道备份结构 */
	struct FBoneTrackBackup
	{
		FName BoneName;
		FRawAnimSequenceTrack OriginalTrack;
	};

	/** 通知导出结果 */
	void ShowExportNotification(const FString& AnimName, const FString& Status, bool bIsWarning);
};
