// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Input/SComboBox.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"

class SAssetValidationResultEditor;

/**
 * 通用资产验证错误条目数据结构
 */
struct FAssetValidationError
{
	// 有问题的资产 (支持多种类型)
	TWeakObjectPtr<UObject> Asset;

	// 资产路径
	FString AssetPath;

	// 资产类型 ("Texture2D", "StaticMesh", etc.)
	FString AssetType;

	// 错误类型
	FString ErrorType;

	// 当前值描述
	FString CurrentValue;
	
	// 建议值描述
	FString RecommendedValue;

	// 是否可以自动修复 (类似PropertyMatrix可编辑)
	bool bCanAutoFix;

	// 优先级 (High, Medium, Low)
	FString Priority;

	// 详细错误描述
	FString ErrorDescription;

	FAssetValidationError()
		: bCanAutoFix(false)
		, Priority(TEXT("Medium"))
	{}
};

/**
 * 资产验证结果编辑器列表行UI (PropertyMatrix风格)
 */
class SAssetValidationErrorRow : public SMultiColumnTableRow<TSharedPtr<FAssetValidationError>>
{
public:
	SLATE_BEGIN_ARGS(SAssetValidationErrorRow) {}
		SLATE_ARGUMENT(TSharedPtr<FAssetValidationError>, ErrorItem)
		SLATE_ARGUMENT(SAssetValidationResultEditor*, ParentEditor)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& InOwnerTableView);

	virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& InColumnName) override;

private:
	TSharedPtr<FAssetValidationError> ErrorItem;
	SAssetValidationResultEditor* ParentEditor;

	// 按钮回调
	FReply OnApplyFixClicked();
	FReply OnEditManuallyClicked();
};

/**
 * 通用资产验证结果编辑器 - PropertyMatrix风格,支持多种资产类型的验证和快速修复
 */
class NEONEDITOR_API SAssetValidationResultEditor : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAssetValidationResultEditor)
		: _ValidationPath(TEXT("/Game"))
		, _AssetTypeFilter(TEXT("Texture"))
	{}
		SLATE_ARGUMENT(FString, ValidationPath)
		SLATE_ARGUMENT(FString, AssetTypeFilter)  // "Texture", "StaticMesh", "All"
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	// 执行验证并显示结果
	void ValidateAssetsInPath(const FString& AssetPath);

	// 设置资产类型过滤器
	void SetAssetTypeFilter(const FString& InAssetTypeFilter);

	// 应用单个修复
	void ApplyFixForError(TSharedPtr<FAssetValidationError> ErrorItem);

	// 批量应用所有可修复的错误
	void ApplyAllAutoFixes();

private:
	// 当前配置
	FString CurrentValidationPath;
	FString CurrentAssetTypeFilter;

	// UI组件
	TSharedPtr<SComboBox<TSharedPtr<FString>>> AssetTypeComboBox;
	TSharedPtr<SListView<TSharedPtr<FAssetValidationError>>> ErrorListView;
	TArray<TSharedPtr<FAssetValidationError>> ValidationErrors;

	// 统计信息
	TSharedPtr<class STextBlock> TotalErrorsText;
	TSharedPtr<class STextBlock> FixableErrorsText;
	TSharedPtr<class STextBlock> NonFixableErrorsText;
	TSharedPtr<class STextBlock> PathText;

	// 资产类型选项
	TArray<TSharedPtr<FString>> AssetTypeOptions;
	TSharedPtr<FString> SelectedAssetType;

	// 创建控制面板 (类似PropertyMatrix顶部)
	TSharedRef<SWidget> CreateControlPanel();

	// 创建资产类型选择器
	TSharedRef<SWidget> CreateAssetTypeSelector();

	// 资产类型选择回调
	void OnAssetTypeSelectionChanged(TSharedPtr<FString> SelectedItem, ESelectInfo::Type SelectInfo);
	TSharedRef<SWidget> MakeAssetTypeWidget(TSharedPtr<FString> InOption);
	FText GetCurrentAssetTypeText() const;

	// 创建表格列 (PropertyMatrix风格)
	TSharedRef<class SHeaderRow> CreateHeaderRow();

	// 列表视图回调
	TSharedRef<class ITableRow> OnGenerateRowForList(TSharedPtr<FAssetValidationError> InItem, const TSharedRef<class STableViewBase>& OwnerTable);

	// 收集验证错误
	void CollectValidationErrors(const FString& AssetPath, const FString& AssetTypeFilter);
	void CollectErrorsForTexture(UTexture2D* Texture, const FString& AssetPath);
	void CollectErrorsForStaticMesh(UStaticMesh* StaticMesh, const FString& AssetPath);

	// 更新统计信息
	void UpdateStatistics();

	// 按钮回调
	FReply OnRefreshClicked();
	FReply OnApplyAllFixesClicked();
	FReply OnExportNonFixableReportClicked();

	// 导出不可修复问题报告
	void ExportNonFixableIssuesReport();

	// 修复方法 - 纹理
	bool FixTextureStreamingError(UTexture2D* Texture);
	bool FixVirtualTextureStreamingError(UTexture2D* Texture);

	// 修复方法 - 静态网格
	bool FixNaniteError(UStaticMesh* StaticMesh);
};