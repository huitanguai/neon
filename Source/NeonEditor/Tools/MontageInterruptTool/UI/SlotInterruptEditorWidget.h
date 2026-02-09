// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Layout/SBox.h"

class UMontageSlotInterruptDataAsset;
class SGridPanel;
class SScrollBox;

/** 插槽分组数据结构 */
struct FSlotGroup
{
	/** 分组名称 */
	FName GroupName;

	/** 分组内的插槽名称列表 */
	TArray<FName> SlotNames;

	FSlotGroup()
		: GroupName(NAME_None)
	{
	}

	FSlotGroup(FName InGroupName, const TArray<FName>& InSlotNames)
		: GroupName(InGroupName) 
		, SlotNames(InSlotNames)
	{
	}
};

/**
 * 插槽打断规则表格编辑器控件
 * 以矩阵表格形式显示和编辑插槽间的打断关系
 */
class NEONEDITOR_API SSlotInterruptEditorWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSlotInterruptEditorWidget) {}
		SLATE_ARGUMENT(UMontageSlotInterruptDataAsset*, DataAsset)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	
	/** 设置数据资产 */
	void SetDataAsset(UMontageSlotInterruptDataAsset* InDataAsset);
	
	/** 刷新表格显示 */
	void RefreshSlotGrid();

private:
	// ========== UI构建 ==========
	/** 创建表格内容区域 */
	TSharedRef<SWidget> CreateTableContent();
	
	/** 创建空状态提示 */
	TSharedRef<SWidget> CreateEmptyStateWidget();
	
	/** 创建矩阵单元格复选框 */
	TSharedRef<SWidget> CreateMatrixCell(FName SourceSlot, FName TargetSlot);

	// ========== 表格逻辑 ==========
	/** 从骨架获取插槽分组信息 */
	TArray<FSlotGroup> GetSlotGroupsFromSkeleton() const;
	
	/** 获取所有可用插槽名称 */
	TArray<FName> GetAllSlotNames() const;
	
	/** 创建分组表格布局 */
	void CreateGroupedTableLayout();

	// ========== 数据交互 ==========
	/** 获取复选框状态 */
	ECheckBoxState GetCheckBoxState(FName SourceSlot, FName TargetSlot) const;
	
	/** 复选框状态变更回调 */
	void OnCheckBoxStateChanged(ECheckBoxState NewState, FName SourceSlot, FName TargetSlot);

	// ========== 显示控制 ==========
	/** 获取插槽显示名称 */
	FText GetSlotDisplayText(FName SlotName) const;
	
	/** 获取分组显示名称 */
	FText GetGroupDisplayText(FName GroupName) const;
	
	/** 获取单元格工具提示 */
	FText GetCellTooltip(FName SourceSlot, FName TargetSlot) const;
	
	/** 获取表格可见性 */
	EVisibility GetTableVisibility() const;
	
	/** 获取空状态可见性 */
	EVisibility GetEmptyStateVisibility() const;

	// ========== 数据成员 ==========
	/** 当前的数据资产 */
	UMontageSlotInterruptDataAsset* DataAsset = nullptr;
	
	/** 表格网格控件 */
	TSharedPtr<SGridPanel> SlotGrid;
	
	/** 滚动容器 */
	TSharedPtr<SScrollBox> ScrollBox;
	
	/** 缓存的插槽名称列表 */
	TArray<FName> CachedSlotNames;
	
	/** 缓存的插槽分组列表 */
	TArray<FSlotGroup> CachedSlotGroups;
}; 