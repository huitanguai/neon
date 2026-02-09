// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
#include "SlotInterruptEditorWidget.h"
#include "NeonGame/Tools/MontageInterruptTool/MontageSlotInterruptDataAsset.h"
#include "NeonGame/Tools/MontageInterruptTool/MontageInterruptEditorLibrary.h"
#include "Animation/Skeleton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Images/SImage.h"
#include "Styling/AppStyle.h"
#include "Styling/SlateColor.h"
#include "Brushes/SlateColorBrush.h"

#define LOCTEXT_NAMESPACE "SlotInterruptEditorWidget"

void SSlotInterruptEditorWidget::Construct(const FArguments& InArgs)
{
	DataAsset = InArgs._DataAsset;

	ChildSlot
	[
		SNew(SBox)
		.MinDesiredWidth(2400.0f) 
		.MinDesiredHeight(1500.0f)  
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Panel"))
			.Padding(12.0f)
			[
				SNew(SVerticalBox)
				
				// 表格标题
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 15.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("TableTitle", "蒙太奇打断功能编辑器"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
					.Justification(ETextJustify::Center)
				]
				
				// 说明文字
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 15.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("TableDescription", "行插槽 → 列插槽：勾选表示打断，不勾选表示共存"))
					.Font(FCoreStyle::GetDefaultFontStyle("Italic", 11))
					.ColorAndOpacity(FSlateColor::UseSubduedForeground())
					.Justification(ETextJustify::Center)
				]
				
				// 分隔线
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 15.0f)
				[
					SNew(SSeparator)
				]
				
				// 主要内容区域
				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				[
					SNew(SBorder)
					.BorderImage(FAppStyle::GetBrush("DetailsView.CategoryTop"))
					.Padding(5.0f)
					[
						SNew(SOverlay)
						
						// 表格内容
						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SSlotInterruptEditorWidget::GetTableVisibility)
							[
								CreateTableContent()
							]
						]
						
						// 空状态提示
						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SSlotInterruptEditorWidget::GetEmptyStateVisibility)
							[
								CreateEmptyStateWidget()
							]
						]
					]
				]
			]
		]
	];
	
	// 初始刷新
	RefreshSlotGrid();
}

void SSlotInterruptEditorWidget::SetDataAsset(UMontageSlotInterruptDataAsset* InDataAsset)
{
	DataAsset = InDataAsset;
	RefreshSlotGrid();
}

void SSlotInterruptEditorWidget::RefreshSlotGrid()
{
	if (!SlotGrid.IsValid())
	{
		return;
	}
	
	// 清空现有内容
	SlotGrid->ClearChildren();
	CachedSlotNames.Empty();
	CachedSlotGroups.Empty();
	
	if (!DataAsset || !DataAsset->TargetSkeleton)
	{
		return;
	}
	
	// 从骨架动态获取分组信息
	CachedSlotGroups = GetSlotGroupsFromSkeleton();
	
	if (CachedSlotGroups.Num() == 0)
	{
		return;
	}
	
	// 重新构建扁平化的插槽列表
	for (const FSlotGroup& Group : CachedSlotGroups)
	{
		for (const FName& SlotName : Group.SlotNames)
		{
			CachedSlotNames.AddUnique(SlotName);
		}
	}
	
	if (CachedSlotNames.Num() == 0)
	{
		return;
	}
	
	// 创建分组表格布局
	CreateGroupedTableLayout();
}

// ========== UI构建 ==========

TSharedRef<SWidget> SSlotInterruptEditorWidget::CreateTableContent()
{
	return SAssignNew(ScrollBox, SScrollBox)
		.Orientation(Orient_Horizontal)
		.ScrollBarAlwaysVisible(true)
		+SScrollBox::Slot()
		[
			SNew(SScrollBox)
			.Orientation(Orient_Vertical)
			.ScrollBarAlwaysVisible(true)
			+SScrollBox::Slot()
			[
				SAssignNew(SlotGrid, SGridPanel)
			]
		];
}

TSharedRef<SWidget> SSlotInterruptEditorWidget::CreateEmptyStateWidget()
{
	return SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(SImage)
				.Image(FAppStyle::GetBrush("Icons.Warning"))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			]
			
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					if (!DataAsset)
					{
						return LOCTEXT("NoDataAssetSelected", "未选择数据资产");
					}
					else if (!DataAsset->TargetSkeleton)
					{
						return LOCTEXT("NoSkeletonConfigured", "数据资产未配置骨架");
					}
					else
					{
						return LOCTEXT("NoSlotsFound", "未找到可用插槽");
					}
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.Justification(ETextJustify::Center)
			]
		];
}

TSharedRef<SWidget> SSlotInterruptEditorWidget::CreateMatrixCell(FName SourceSlot, FName TargetSlot)
{
	bool bIsDiagonal = (SourceSlot == TargetSlot);
	
	// 创建背景颜色
	FLinearColor CellBackgroundColor = bIsDiagonal ?
		FLinearColor(0.4f, 0.8f, 0.4f, 1.0f) :  // 对角线：浅绿色
		FLinearColor(0.08f, 0.08f, 0.08f, 1.0f);   // 普通：深灰色
	
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("DetailsView.CategoryBottom"))
		.Padding(0.0f)
		[
			SNew(SOverlay)
			
			// 背景色层
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				SNew(SImage)
				.Image(FAppStyle::GetBrush("WhiteBrush"))
				.ColorAndOpacity(CellBackgroundColor)
			]
			
			// 内容层
			+ SOverlay::Slot()
			.Padding(8.0f)
			[
				SNew(SBox)
				.WidthOverride(160.0f)
				.HeightOverride(60.0f)
				[
					SNew(SCheckBox)
					.IsChecked(this, &SSlotInterruptEditorWidget::GetCheckBoxState, SourceSlot, TargetSlot)
					.OnCheckStateChanged(this, &SSlotInterruptEditorWidget::OnCheckBoxStateChanged, SourceSlot, TargetSlot)
					.ToolTipText_Lambda([this, SourceSlot, TargetSlot]()
					{
						return GetCellTooltip(SourceSlot, TargetSlot);
					})
					.HAlign(HAlign_Center)
				]
			]
		];
}

// ========== 表格逻辑 ==========

TArray<FSlotGroup> SSlotInterruptEditorWidget::GetSlotGroupsFromSkeleton() const
{
	TArray<FSlotGroup> SlotGroups;
	
	if (!DataAsset || !DataAsset->TargetSkeleton)
	{
		return SlotGroups;
	}
	
	// 使用库函数获取所有组名
	TArray<FName> AllGroupNames;
	UMontageInterruptEditorLibrary::GetAllMontageFromSkeleton(DataAsset->TargetSkeleton, AllGroupNames);
	
	// 为每个组获取插槽名称
	for (const FName& GroupName : AllGroupNames)
	{
		TArray<FName> SlotsInGroup;
		UMontageInterruptEditorLibrary::GetMontageSlotNamesFromGroup(DataAsset->TargetSkeleton, GroupName, SlotsInGroup);
		
		if (SlotsInGroup.Num() > 0)
		{
			SlotGroups.Add(FSlotGroup(GroupName, SlotsInGroup));
		}
	}
	
	return SlotGroups;
}

TArray<FName> SSlotInterruptEditorWidget::GetAllSlotNames() const
{
	if (!DataAsset || !DataAsset->TargetSkeleton)
	{
		return TArray<FName>();
	}
	
	return UMontageInterruptEditorLibrary::GetAllSlotNamesFromSkeleton(DataAsset->TargetSkeleton);
}

void SSlotInterruptEditorWidget::CreateGroupedTableLayout()
{
	int32 CurrentCol = 2;
	int32 CurrentRow = 2;

	// 计算分组分割列索引
	TArray<int32> GroupColStart;
	int32 col = 2;
	for (const FSlotGroup& Group : CachedSlotGroups) {
		GroupColStart.Add(col);
		col += Group.SlotNames.Num();
		// 纵向分割线改为SBorder细线
		SlotGrid->AddSlot(col, 0)
		.ColumnSpan(1)
		.RowSpan(999)
		.Padding(0)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.18f,0.18f,0.18f,1.0f))
			.Padding(0)
			[
				SNew(SBox)
				.WidthOverride(2.0f)
			]
		];
		col += 1;
	}

	// 计算分组分割行索引
	TArray<int32> GroupRowStart;
	int32 row = 2;
	for (const FSlotGroup& Group : CachedSlotGroups) {
		GroupRowStart.Add(row);
		row += Group.SlotNames.Num();
		// 横向分割线改为SBorder细线
		SlotGrid->AddSlot(0, row)
		.ColumnSpan(999)
		.RowSpan(1)
		.Padding(0)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.18f,0.18f,0.18f,1.0f))
			.Padding(0)
			[
				SNew(SBox)
				.HeightOverride(2.0f)
			]
		];
		row += 1;
	}

	// 顶部组名行
	CurrentCol = 2;
	for (int32 GroupIndex = 0; GroupIndex < CachedSlotGroups.Num(); ++GroupIndex) {
		const FSlotGroup& Group = CachedSlotGroups[GroupIndex];
		if (GroupIndex > 0) {
			// 插入分割线列
			SlotGrid->AddSlot(CurrentCol, 0)
			.ColumnSpan(1)
			.Padding(0)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.18f,0.18f,0.18f,1.0f))
				.Padding(0)
			];
			CurrentCol++;
		}
		SlotGrid->AddSlot(CurrentCol, 0)
		.ColumnSpan(Group.SlotNames.Num())
		.Padding(0)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Header"))
			.Padding(2.0f)
			[
				SNew(STextBlock)
				.Text(GetGroupDisplayText(Group.GroupName))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				.Justification(ETextJustify::Center)
				.ColorAndOpacity(FLinearColor(1.0f, 0.9f, 0.5f, 1.0f))
			]
		];
		CurrentCol += Group.SlotNames.Num();
	}

	// 顶部插槽名行
	CurrentCol = 2;
	for (int32 GroupIndex = 0; GroupIndex < CachedSlotGroups.Num(); ++GroupIndex) {
		const FSlotGroup& Group = CachedSlotGroups[GroupIndex];
		if (GroupIndex > 0) {
			// 分割线列
			SlotGrid->AddSlot(CurrentCol, 1)
			.Padding(0)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.18f,0.18f,0.18f,1.0f))
				.Padding(0)
			];
			CurrentCol++;
		}
		for (const FName& SlotName : Group.SlotNames) {
			SlotGrid->AddSlot(CurrentCol, 1)
			.Padding(0)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Header"))
				.Padding(2.0f)
				[
					SNew(STextBlock)
					.Text(GetSlotDisplayText(SlotName))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
					.MinDesiredWidth(0)
					.ToolTipText(FText::FromName(SlotName))
				]
			];
			CurrentCol++;
		}
	}

	// 左侧组名和插槽名
	CurrentRow = 2;
	for (int32 GroupIndex = 0; GroupIndex < CachedSlotGroups.Num(); ++GroupIndex) {
		const FSlotGroup& Group = CachedSlotGroups[GroupIndex];
		if (GroupIndex > 0) {
			// 分割线行
			SlotGrid->AddSlot(0, CurrentRow)
			.RowSpan(1)
			.Padding(0)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.18f,0.18f,0.18f,1.0f))
				.Padding(0)
			];
			CurrentRow++;
		}
		SlotGrid->AddSlot(0, CurrentRow)
		.RowSpan(Group.SlotNames.Num())
		.Padding(0)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Header"))
			.Padding(2.0f)
			[
				SNew(STextBlock)
				.Text(GetGroupDisplayText(Group.GroupName))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				.Justification(ETextJustify::Center)
				.ColorAndOpacity(FLinearColor(1.0f, 0.9f, 0.5f, 1.0f))
			]
		];
		for (const FName& SlotName : Group.SlotNames) {
			SlotGrid->AddSlot(1, CurrentRow)
			.Padding(0)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Header"))
				.Padding(2.0f)
				[
					SNew(STextBlock)
					.Text(GetSlotDisplayText(SlotName))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					.AutoWrapText(true)
					.MinDesiredWidth(0)
					.Justification(ETextJustify::Center)
					.ToolTipText(FText::FromName(SlotName))
				]
			];
			CurrentRow++;
		}
	}

	// 左上角区域
	SlotGrid->AddSlot(0, 0)
	.ColumnSpan(2)
	.RowSpan(2)
	.Padding(0)
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FAppStyle::Get().GetSlateColor("Colors.Header"))
		.Padding(2.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("MatrixHeader", "源 \\ 目标"))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			.Justification(ETextJustify::Center)
			.AutoWrapText(true)
			.MinDesiredWidth(0)
		]
	];

	// 数据矩阵区域
	int32 RowIndex = 2;
	int32 SourceGroupIndex = 0;
	int32 SourceSlotIndex = 0;
	for (const FName& SourceSlot : CachedSlotNames) {
		int32 ColIndex = 2;
		int32 TargetGroupIndex = 0;
		int32 TargetSlotIndex = 0;
		for (const FName& TargetSlot : CachedSlotNames) {
			// 分割线列
			if (TargetGroupIndex > 0 && TargetSlotIndex == 0) {
				SlotGrid->AddSlot(ColIndex, RowIndex)
				.Padding(0)
				[
					SNew(SBorder)
					.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(0.18f,0.18f,0.18f,1.0f))
					.Padding(0)
				];
				ColIndex++;
			}
			SlotGrid->AddSlot(ColIndex, RowIndex)
			.Padding(0)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.06f,0.06f,0.06f,1.0f))
				.Padding(1.0f)
				[
					SNew(SBox)
					.WidthOverride(160.0f)
					.HeightOverride(60.0f)
					[
						CreateMatrixCell(SourceSlot, TargetSlot)
					]
				]
			];
			ColIndex++;
			TargetSlotIndex++;
			if (TargetGroupIndex < CachedSlotGroups.Num() && TargetSlotIndex >= CachedSlotGroups[TargetGroupIndex].SlotNames.Num()) {
				TargetGroupIndex++;
				TargetSlotIndex = 0;
			}
		}
		RowIndex++;
		// 分割线行
		if (SourceGroupIndex < CachedSlotGroups.Num() && SourceSlotIndex+1 == CachedSlotGroups[SourceGroupIndex].SlotNames.Num()) {
			SlotGrid->AddSlot(1, RowIndex)
			.Padding(0)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.18f,0.18f,0.18f,1.0f))
				.Padding(0)
			];
			RowIndex++;
			SourceGroupIndex++;
			SourceSlotIndex = 0;
		} else {
			SourceSlotIndex++;
		}
	}
}

// ========== 数据交互 ==========

ECheckBoxState SSlotInterruptEditorWidget::GetCheckBoxState(FName SourceSlot, FName TargetSlot) const
{
	if (!DataAsset)
	{
		return ECheckBoxState::Unchecked;
	}
	
	// 对角线（打断自身）的特殊处理
	if (SourceSlot == TargetSlot)
	{
		// 检查是否有自定义规则
		if (DataAsset->HasCustomRule(SourceSlot, TargetSlot))
		{
			const FSlotInterruptRule* Rule = DataAsset->FindRule(SourceSlot, TargetSlot);
			return Rule && Rule->bShouldInterrupt ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
		}
		// 对角线默认是打勾的（打断自身）
		return ECheckBoxState::Checked;
	}
	
	// 非对角线的正常逻辑
	return DataAsset->ShouldSlotInterrupt(SourceSlot, TargetSlot) ? 
		ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

void SSlotInterruptEditorWidget::OnCheckBoxStateChanged(ECheckBoxState NewState, FName SourceSlot, FName TargetSlot)
{
	if (!DataAsset)
	{
		return;
	}
	
	bool bShouldInterrupt = (NewState == ECheckBoxState::Checked);
	
	// 对角线（打断自身）的特殊处理
	if (SourceSlot == TargetSlot)
	{
		// 对角线也可以添加自定义规则
		FString Description = bShouldInterrupt ? 
			TEXT("打断自身（引擎默认）") : 
			TEXT("自身共存（自定义）");
		DataAsset->AddInterruptRule(SourceSlot, TargetSlot, bShouldInterrupt, Description);
	}
	else
	{
		// 非对角线的正常逻辑
		FString Description = FString::Printf(TEXT("%s -> %s: %s"), 
			*SourceSlot.ToString(), 
			*TargetSlot.ToString(),
			bShouldInterrupt ? TEXT("打断") : TEXT("共存"));
		DataAsset->AddInterruptRule(SourceSlot, TargetSlot, bShouldInterrupt, Description);
	}
	
	DataAsset->MarkPackageDirty();
}

// ========== 显示控制 ==========

FText SSlotInterruptEditorWidget::GetSlotDisplayText(FName SlotName) const
{
	if (!DataAsset || !DataAsset->TargetSkeleton)
	{
		return FText::FromName(SlotName);
	}
	
	FString DisplayName = UMontageInterruptEditorLibrary::GetSlotDisplayName(SlotName, DataAsset->TargetSkeleton);
	return FText::FromString(DisplayName);
}

FText SSlotInterruptEditorWidget::GetGroupDisplayText(FName GroupName) const
{
	FString DisplayName = UMontageInterruptEditorLibrary::GetGroupDisplayName(GroupName);
	return FText::FromString(DisplayName);
}

FText SSlotInterruptEditorWidget::GetCellTooltip(FName SourceSlot, FName TargetSlot) const
{
	if (!DataAsset)
	{
		return LOCTEXT("NoDataAsset", "无数据资产");
	}
	
	// 对角线特殊提示
	if (SourceSlot == TargetSlot)
	{
		bool bHasCustomRule = DataAsset->HasCustomRule(SourceSlot, TargetSlot);
		bool bShouldInterrupt = DataAsset->ShouldSlotInterrupt(SourceSlot, TargetSlot);
		
		FString TooltipText = FString::Printf(TEXT("【对角线单元格】\n插槽: %s\n当前状态: %s\n说明: %s\n\n点击可修改默认行为"),
			*SourceSlot.ToString(),
			bShouldInterrupt ? TEXT("✓ 打断自身（引擎默认）") : TEXT("✗ 自身共存（自定义）"),
			bHasCustomRule ? TEXT("已自定义") : TEXT("使用引擎默认")
		);
		
		return FText::FromString(TooltipText);
	}
	
	// 非对角线的正常提示
	bool bHasCustomRule = DataAsset->HasCustomRule(SourceSlot, TargetSlot);
	bool bShouldInterrupt = DataAsset->ShouldSlotInterrupt(SourceSlot, TargetSlot);
	
	FString TooltipText = FString::Printf(TEXT("源插槽: %s\n目标插槽: %s\n结果: %s\n规则来源: %s"),
		*SourceSlot.ToString(),
		*TargetSlot.ToString(),
		bShouldInterrupt ? TEXT("打断") : TEXT("共存"),
		bHasCustomRule ? TEXT("自定义规则") : TEXT("默认组规则")
	);
	
	return FText::FromString(TooltipText);
}

EVisibility SSlotInterruptEditorWidget::GetTableVisibility() const
{
	return (DataAsset && DataAsset->TargetSkeleton && CachedSlotGroups.Num() > 0) ? 
		EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SSlotInterruptEditorWidget::GetEmptyStateVisibility() const
{
	return (DataAsset && DataAsset->TargetSkeleton && CachedSlotGroups.Num() > 0) ? 
		EVisibility::Collapsed : EVisibility::Visible;
}

#undef LOCTEXT_NAMESPACE 