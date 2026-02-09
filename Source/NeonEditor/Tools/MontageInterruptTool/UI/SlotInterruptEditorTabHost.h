// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "PropertyCustomizationHelpers.h"

class UMontageSlotInterruptDataAsset;
class SSlotInterruptEditorWidget;

/**
 * 插槽打断规则编辑器主界面
 * 包含DA选择器和下方的编辑表格
 */
class NEONEDITOR_API SSlotInterruptEditorTabHost : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSlotInterruptEditorTabHost) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	// ========== UI构建 ==========
	/** 创建顶部工具栏（包含DA选择器） */
	TSharedRef<SWidget> CreateTopToolbar();
	
	/** 创建DA选择下拉菜单 */
	TSharedRef<SWidget> CreateDataAssetDropdown();
	
	/** 创建主要编辑区域 */
	TSharedRef<SWidget> CreateTableArea();
	
	/** 创建底部操作栏 */
	TSharedRef<SWidget> CreateBottomToolbar();

	// ========== 事件处理 ==========
	/** 获取当前DA状态文本 */
	FText GetCurrentDataAssetText() const;
	
	/** 保存按钮点击 */
	FReply OnSaveClicked() const;
	
	/** 重置按钮点击 */
	FReply OnResetClicked();

	// ========== 数据成员 ==========
	/** 当前选中的DA */
	TObjectPtr<UMontageSlotInterruptDataAsset> SelectedDA = nullptr;
	
	/** 编辑器主控件 */
	TSharedPtr<SSlotInterruptEditorWidget> EditorWidget;
	
	/** DA资产选择器控件 */
	TSharedPtr<SObjectPropertyEntryBox> DataAssetSelector;
}; 