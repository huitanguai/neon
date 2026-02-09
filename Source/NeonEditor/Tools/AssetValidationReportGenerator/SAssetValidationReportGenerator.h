// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"

class SButton;
enum class EAssetValidationExportResult : uint8;

/**
 * 资产验证报告生成器UI界面
 */
class NEONEDITOR_API SAssetValidationReportGenerator : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAssetValidationReportGenerator) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	// UI组件
	TSharedPtr<class SWidget> LeftPathWidget;
	TSharedPtr<SButton> StaticMeshReportButton;
	TSharedPtr<SButton> TextureReportButton;
	TSharedPtr<SButton> SkeletalMeshReportButton;
	TSharedPtr<SButton> UniversalValidationEditorButton;

	// 路径
	FString SelectedPath;

	// 回调函数
	FReply OnGenerateStaticMeshReport();
	FReply OnGenerateTextureReport();
	FReply OnGenerateSkeletalMeshReport();
	FReply OnOpenUniversalValidationEditor();

	// 验证编辑器窗口
	void ShowValidationPreview(const FString& AssetType, const FString& WindowTitle);
	void ShowAssetValidationEditor(const FString& AssetTypeFilter);

	// 辅助函数
	void ShowExportNotification(EAssetValidationExportResult Result, const FString& AssetTypeName);
};