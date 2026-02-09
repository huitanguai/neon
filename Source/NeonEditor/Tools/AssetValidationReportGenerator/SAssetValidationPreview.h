// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"

/**
 * 通用资产问题条目 - 支持多种资产类型
 */
struct FAssetIssueItem : public TSharedFromThis<FAssetIssueItem>
{
	// 资产引用 - 使用UObject*支持多种类型
	TWeakObjectPtr<UObject> Asset;
	FString AssetPath;
	FString AssetType;  // "Texture2D", "StaticMesh" etc.

	// 问题描述
	FString IssueType;
	FString CurrentValue;
	FString RecommendedValue;

	// 修复相关
	bool bCanAutoFix;
	bool bSelected;  // 是否选中修复

	// 显示信息
	FString Priority;
	FString Description;

	// 修复函数指针
	TFunction<bool()> FixFunction;

	FAssetIssueItem()
		: bCanAutoFix(false)
		, bSelected(true)
		, Priority(TEXT("Medium"))
	{}
};

/**
 * 通用资产验证预览窗口 - 支持多种资产类型
 */
class NEONEDITOR_API SAssetValidationPreview : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAssetValidationPreview)
		: _ValidationPath(TEXT("/Game"))
		, _AssetTypeFilter(TEXT("All"))  // "All", "Texture", "StaticMesh"
	{}
		SLATE_ARGUMENT(FString, ValidationPath)
		SLATE_ARGUMENT(FString, AssetTypeFilter)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	// 执行验证
	void RunValidation();

	// 获取选中的可修复项目
	TArray<TSharedPtr<FAssetIssueItem>> GetSelectedFixableItems() const;

	// 获取需要导出的问题
	TArray<TSharedPtr<FAssetIssueItem>> GetExportableIssues() const;

private:
	// 验证路径和过滤器
	FString ValidationPath;
	FString AssetTypeFilter;

	// 问题列表
	TArray<TSharedPtr<FAssetIssueItem>> FixableIssues;    // 可直接修复的
	TArray<TSharedPtr<FAssetIssueItem>> ExportableIssues; // 需要导出的

	// UI组件
	TSharedPtr<SListView<TSharedPtr<FAssetIssueItem>>> FixableListView;
	TSharedPtr<SListView<TSharedPtr<FAssetIssueItem>>> ExportableListView;

	// 统计文本
	TSharedPtr<class STextBlock> FixableCountText;
	TSharedPtr<class STextBlock> ExportableCountText;
	TSharedPtr<class STextBlock> AssetTypeText;

	// 生成列表行
	TSharedRef<ITableRow> OnGenerateFixableRow(TSharedPtr<FAssetIssueItem> InItem, const TSharedRef<STableViewBase>& OwnerTable);
	TSharedRef<ITableRow> OnGenerateExportableRow(TSharedPtr<FAssetIssueItem> InItem, const TSharedRef<STableViewBase>& OwnerTable);

	// 收集验证问题
	void CollectValidationIssues();

	// 处理不同类型的资产
	void ProcessTexture(UTexture2D* Texture, const FString& AssetPath);
	void ProcessStaticMesh(UStaticMesh* StaticMesh, const FString& AssetPath);
	
	// 按钮回调
	FReply OnApplyAndExportClicked();
	FReply OnCancelClicked();

	// 应用修复
	void ApplySelectedFixes();

	// 导出CSV
	void ExportIssuesToCSV();

	// 更新统计
	void UpdateStatistics();

	// 创建修复函数
	TFunction<bool()> CreateTextureStreamingFix(UTexture2D* Texture);
	TFunction<bool()> CreateNaniteFix(UStaticMesh* StaticMesh);
};