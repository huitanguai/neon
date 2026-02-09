// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "SAssetValidationReportGenerator.h"
#include "SAssetValidationPreview.h"
#include "SAssetValidationResultEditor.h"
#include "ValidationReportGenerator.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Framework/Application/SlateApplication.h"

void SAssetValidationReportGenerator::Construct(const FArguments& InArgs)
{
	SelectedPath = TEXT("/Game");

	// 创建路径选择器
	FPathPickerConfig PathConfig;
	PathConfig.DefaultPath = SelectedPath;
	PathConfig.OnPathSelected = FOnPathSelected::CreateLambda([this](const FString& Path)
	{
		SelectedPath = Path;
	});
	
	LeftPathWidget = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser")
		.Get().CreatePathPicker(PathConfig);

	ChildSlot
	[
		SNew(SVerticalBox)
		.AddMetaData<FTagMetaData>(FTagMetaData(TEXT("AssetValidationReportGenerator.MainContainer")))

		// 标题区域 - 简洁样式
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(15.0f, 15.0f, 15.0f, 20.0f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("存量引擎资产扫描&修复工具")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
			.ColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.9f, 1.0f))
			.Justification(ETextJustify::Center)
		]

		// 路径选择区域 - 现代化设计
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(15.0f, 0.0f, 15.0f, 20.0f)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
			.BorderBackgroundColor(FLinearColor(0.06f, 0.06f, 0.06f, 1.0f))
			.Padding(12.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 10.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("选择要验证的资产路径")))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
					.ColorAndOpacity(FLinearColor(0.8f, 0.8f, 0.8f, 1.0f))
				]
				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				[
					LeftPathWidget.ToSharedRef()
				]
			]
		]

		// 现代化导出按钮区域
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(15.0f, 0.0f, 15.0f, 15.0f)
		[
			SNew(SVerticalBox)

			// 导出标题 - 简洁设计
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 12.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("导出验证报告")))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.ColorAndOpacity(FLinearColor(0.85f, 0.85f, 0.85f, 1.0f))
				.Justification(ETextJustify::Center)
			]

			// 现代化按钮组 - 精致的设计
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SVerticalBox)

				// 第一行按钮
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 8.0f)
				[
					SNew(SHorizontalBox)

					// 静态网格按钮 - 简化样式
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.Padding(0.0f, 0.0f, 4.0f, 0.0f)
					[
						SAssignNew(StaticMeshReportButton, SButton)
						.Text(FText::FromString(TEXT("导出静态网格体报告")))
						.ToolTipText(FText::FromString(TEXT("生成静态网格体资产的验证报告并导出为CSV文件")))
						.OnClicked(this, &SAssetValidationReportGenerator::OnGenerateStaticMeshReport)
					]

					// 骨骼网格按钮 - 新增
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.Padding(4.0f, 0.0f, 4.0f, 0.0f)
					[
						SAssignNew(SkeletalMeshReportButton, SButton)
						.Text(FText::FromString(TEXT("导出骨骼网格体报告")))
						.ToolTipText(FText::FromString(TEXT("生成骨骼网格体资产的验证报告并导出为CSV文件")))
						.OnClicked(this, &SAssetValidationReportGenerator::OnGenerateSkeletalMeshReport)
					]

					// 纹理按钮 - 简化样式
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.Padding(4.0f, 0.0f, 0.0f, 0.0f)
					[
						SAssignNew(TextureReportButton, SButton)
						.Text(FText::FromString(TEXT("导出纹理报告")))
						.ToolTipText(FText::FromString(TEXT("生成纹理资产的验证报告并导出为CSV文件")))
						.OnClicked(this, &SAssetValidationReportGenerator::OnGenerateTextureReport)
					]
				]

				// 第二行按钮
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SAssignNew(UniversalValidationEditorButton, SButton)
					.Text(FText::FromString(TEXT("通用资产验证与修复编辑器")))
					.ToolTipText(FText::FromString(TEXT("打开通用验证编辑器，支持纹理、静态网格等所有资产类型的验证和修复")))
					.OnClicked(this, &SAssetValidationReportGenerator::OnOpenUniversalValidationEditor)
				]
			]

			// 精致的提示信息
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 15.0f, 0.0f, 0.0f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
				.BorderBackgroundColor(FLinearColor(0.05f, 0.05f, 0.05f, 0.6f))
				.Padding(FMargin(10.0f, 6.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("报告将导出到 Saved/ValidationReports/ 目录")))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
					.ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.7f, 1.0f))
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
				]
			]
		]
	];
}

FReply SAssetValidationReportGenerator::OnGenerateStaticMeshReport()
{
	EAssetValidationExportResult Result = UValidationReportGenerator::ExportStaticMeshValidationReport(SelectedPath);
	ShowExportNotification(Result, TEXT("静态网格体"));
	ShowValidationPreview(TEXT("StaticMesh"), TEXT("静态网格体验证预览"));
	return FReply::Handled();
}

FReply SAssetValidationReportGenerator::OnGenerateTextureReport()
{
	EAssetValidationExportResult Result = UValidationReportGenerator::ExportTextureValidationReport(SelectedPath);
	ShowExportNotification(Result, TEXT("纹理"));
	ShowValidationPreview(TEXT("Texture"), TEXT("纹理验证预览"));
	return FReply::Handled();
}

FReply SAssetValidationReportGenerator::OnGenerateSkeletalMeshReport()
{
	EAssetValidationExportResult Result = UValidationReportGenerator::ExportSkeletalMeshValidationReport(SelectedPath);
	ShowExportNotification(Result, TEXT("骨骼网格体"));
	ShowValidationPreview(TEXT("SkeletalMesh"), TEXT("骨骼网格体验证预览"));
	return FReply::Handled();
}

FReply SAssetValidationReportGenerator::OnOpenUniversalValidationEditor()
{
	ShowAssetValidationEditor(TEXT("All"));
	return FReply::Handled();
}

void SAssetValidationReportGenerator::ShowAssetValidationEditor(const FString& AssetTypeFilter)
{
	// 创建通用资产验证编辑器窗口
	TSharedPtr<SWindow> EditorWindow = SNew(SWindow)
		.Title(FText::FromString(TEXT("存量资产验证与修复编辑器")))
		.SizingRule(ESizingRule::UserSized)
		.ClientSize(FVector2D(1200, 800))
		.SupportsMaximize(true)
		.SupportsMinimize(false);

	// 创建编辑器内容
	TSharedPtr<SAssetValidationResultEditor> EditorWidget = SNew(SAssetValidationResultEditor)
		.ValidationPath(SelectedPath)
		.AssetTypeFilter(AssetTypeFilter);  // 使用传入的参数而不是硬编码"All"

	EditorWindow->SetContent(EditorWidget.ToSharedRef());

	// 显示非模态窗口，避免与资产编辑器冲突
	FSlateApplication::Get().AddWindow(EditorWindow.ToSharedRef());
}

void SAssetValidationReportGenerator::ShowValidationPreview(const FString& AssetType, const FString& WindowTitle)
{
	// 创建预览窗口
	TSharedPtr<SWindow> PreviewWindow = SNew(SWindow)
		.Title(FText::FromString(WindowTitle))
		.SizingRule(ESizingRule::UserSized)
		.ClientSize(FVector2D(1000, 700))
		.SupportsMaximize(true)
		.SupportsMinimize(false);

	// 创建预览内容
	TSharedPtr<SAssetValidationPreview> PreviewWidget = SNew(SAssetValidationPreview)
		.ValidationPath(SelectedPath)
		.AssetTypeFilter(AssetType);

	PreviewWindow->SetContent(PreviewWidget.ToSharedRef());

	// 显示非模态窗口
	FSlateApplication::Get().AddWindow(PreviewWindow.ToSharedRef());
}

void SAssetValidationReportGenerator::ShowExportNotification(EAssetValidationExportResult Result, const FString& AssetTypeName)
{
	FString NotificationText;
	switch (Result)
	{
	case EAssetValidationExportResult::Success:
		NotificationText = FString::Printf(TEXT("%s验证报告导出成功!"), *AssetTypeName);
		break;
	case EAssetValidationExportResult::NoAssetsFound:
		NotificationText = FString::Printf(TEXT("指定路径下未找到%s资产"), *AssetTypeName);
		break;
	case EAssetValidationExportResult::ExportFailed:
		NotificationText = FString::Printf(TEXT("%s验证报告导出失败"), *AssetTypeName);
		break;
	}

	FNotificationInfo NotificationInfo(FText::FromString(NotificationText));
	NotificationInfo.ExpireDuration = 3.0f;
	FSlateNotificationManager::Get().AddNotification(NotificationInfo);
}