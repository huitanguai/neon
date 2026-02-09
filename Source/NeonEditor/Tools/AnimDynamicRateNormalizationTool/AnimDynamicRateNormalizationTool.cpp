#include "AnimDynamicRateNormalizationTool.h"
#include "Animation/AnimSequence.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "NeonEditor.h"
#include "Editor.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "AssetRegistry/AssetData.h"
#include "Misc/FileHelper.h"
#include "ContentBrowserMenuContexts.h"
#include "SingleAnimNormalization.h"
#include "Library/VAT_Curve.h"

void UAnimDynamicRateNormalizationTool::ExecuteDynamicRateNormalization(bool ResampleSpeedCurve)
{
	UE_LOG(LogNeonEditor, Log, TEXT("[%s] ExecuteDynamicRateNormalization"), *ToolName);
	// 获取 Content Browser 中选中的资产
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	TArray<FAssetData> SelectedAssets;
	ContentBrowserModule.Get().GetSelectedAssets(SelectedAssets);

	if (SelectedAssets.Num() == 0)
	{
		return;
	}

	// 过滤出动画序列
	TArray<UAnimSequence*> AnimSequences;
	for (const FAssetData& AssetData : SelectedAssets)
	{
		if (UAnimSequence* AnimSeq = Cast<UAnimSequence>(AssetData.GetAsset()))
		{
			AnimSequences.Add(AnimSeq);
		}
	}
	
	if (AnimSequences.Num() == 0)
    	{
    		return;
    	}
	
	// 遍历所有选中动画序列并归一化速率
	int32 SuccessCount = 0;
	int32 FailCount = 0;
	for (UAnimSequence* AnimSequence : AnimSequences)
	{
		// 归一化动画速率
		bool bSuccess = PerformDynamicRateNormalization(AnimSequence, ResampleSpeedCurve);

		// 结果
		if (bSuccess)
		{
			SuccessCount++;
		}
		else
		{
			FailCount++;
		}
	}
	// 显示结果
	FString ResultText = FString::Printf(TEXT("成功归一化 %d 个动画序列，失败 %d 个"), SuccessCount, FailCount);
	ShowExportNotification(TEXT("批量操作"), ResultText, FailCount > 0);
}

bool UAnimDynamicRateNormalizationTool::PerformDynamicRateNormalization(UAnimSequence* AnimSequence, bool ResampleSpeedCurve)
{
	if (!AnimSequence)
	{
		UE_LOG(LogNeonEditor, Error, TEXT("[%s] PerformDynamicRateNormalization: AnimSequence is null"), *ToolName);
		return false;
	}
	// Check the animation asset is valid
	if (AnimSequence == nullptr)
	{
		UE_LOG(LogNeonEditor, Error, TEXT("[%s] PerformDynamicRateNormalization: AnimSequence is null"), *ToolName);
		return false;
	}

	// 执行归一化
	bool bSuccess = USingleAnimNormalization::NormalizeDynamicRate(AnimSequence);
	
	UE_LOG(LogNeonEditor, Log, TEXT("[%s] PerformDynamicRateNormalization: %s"), *ToolName, *AnimSequence->GetPathName());

	if (bSuccess and ResampleSpeedCurve)
	{
		FVirtualCurveAttributes InCurveAttributes = FVirtualCurveAttributes();
		TArray<EVirtualCurveType> InAnimCurvesType = {
			EVirtualCurveType::ForwardMovement,
			EVirtualCurveType::ForwardMovementAlpha,
			EVirtualCurveType::RightMovement,
			EVirtualCurveType::RightMovementAlpha,
			EVirtualCurveType::UpMovement,
			EVirtualCurveType::UpMovementAlpha,
			EVirtualCurveType::PitchRotation,
			EVirtualCurveType::PitchRotationAlpha,
			EVirtualCurveType::YawRotation,
			EVirtualCurveType::YawRotationAlpha,
			EVirtualCurveType::RollRotation,
			EVirtualCurveType::RollRotationAlpha,
			EVirtualCurveType::Speed,
		};  // VMR
		UVAT_Curve::SampleAnimationRootMotionCurves(AnimSequence, InCurveAttributes, InAnimCurvesType);
	}
	
	return bSuccess;

}

void UAnimDynamicRateNormalizationTool::ShowExportNotification(const FString& AnimName, const FString& Status, bool bIsWarning)
{
	// 创建通知信息
	FText NotificationText;
	if (AnimName.IsEmpty())
	{
		NotificationText = FText::FromString(FString::Printf(TEXT("%s"), *Status));
	}
	else
	{
		NotificationText = FText::FromString(FString::Printf(
			TEXT("动画缩放速率归一化处理\n\n")
			TEXT("动画: %s\n")
			TEXT("状态: %s"),
			*AnimName,
			*Status
		));
	}

	FNotificationInfo Info(NotificationText);

	// 设置通知样式
	Info.bFireAndForget = true;  // 自动消失
	Info.bUseLargeFont = false;  // 使用普通字体
	Info.bUseThrobber = false;   // 不显示加载动画
	Info.bUseSuccessFailIcons = false; // 不使用成功/失败图标

	// 设置通知类型图标
	if (bIsWarning)
	{
		Info.Image = FAppStyle::GetBrush(TEXT("NotificationList.WarningIcon"));
	}
	else
	{
		Info.Image = FAppStyle::GetBrush(TEXT("NotificationList.SuccessIcon"));
	}

	// 设置通知持续时间
	Info.FadeInDuration = 0.3f;
	Info.FadeOutDuration = 0.5f;
	Info.ExpireDuration = 3.0f; // 3秒后自动消失

	// 显示通知
	FSlateNotificationManager::Get().AddNotification(Info);
}
