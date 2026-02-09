// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
#include "SlotInterruptEditorTabHost.h"
#include "SlotInterruptEditorWidget.h"
#include "NeonGame/Tools/MontageInterruptTool/MontageSlotInterruptDataAsset.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/AppStyle.h"
#include "Misc/MessageDialog.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Editor.h"
#include "PropertyCustomizationHelpers.h"

#define LOCTEXT_NAMESPACE "SlotInterruptEditorTabHost"

void SSlotInterruptEditorTabHost::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SVerticalBox)
		
		// 顶部工具栏
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5.0f)
		[
			CreateTopToolbar()
		]
		
		// 分隔线
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator)
		]
		
		// 主要内容区域（表格）
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(5.0f)
		[
			CreateTableArea()
		]
		
		// 分隔线
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator)
		]
		
		// 底部操作栏
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(5.0f)
		[
			CreateBottomToolbar()
		]
	];
}

// ========== UI构建 ==========

TSharedRef<SWidget> SSlotInterruptEditorTabHost::CreateTopToolbar()
{
	return SNew(SHorizontalBox)
	
		// DA选择标签
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.0f, 0.0f, 10.0f, 0.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("DataAssetLabel", "数据资产:"))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
		]
		
		// DA选择器 - 增加最小宽度确保浏览按钮显示
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.VAlign(VAlign_Center)
		.Padding(0.0f, 0.0f, 15.0f, 0.0f)
		[
			SNew(SBox)
			.MinDesiredWidth(500.0f)  // 增加宽度确保按钮显示
			[
				CreateDataAssetDropdown()
			]
		]
		
		// 状态信息
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(5.0f, 0.0f, 0.0f, 0.0f)
		[
			SNew(STextBlock)
			.Text(this, &SSlotInterruptEditorTabHost::GetCurrentDataAssetText)
			.Font(FCoreStyle::GetDefaultFontStyle("Italic", 9))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
		];
}

/** 创建DA选择器 使用原生ObjectPropertyEntryBox逻辑*/
TSharedRef<SWidget> SSlotInterruptEditorTabHost::CreateDataAssetDropdown()
{
	return SAssignNew(DataAssetSelector, SObjectPropertyEntryBox)
		.ObjectPath_Lambda([this]() -> FString {
			return SelectedDA ? SelectedDA->GetPathName() : FString();
		})
		.AllowedClass(UMontageSlotInterruptDataAsset::StaticClass())
		.OnObjectChanged_Lambda([this](const FAssetData& AssetData) {
			if (AssetData.IsValid())
			{
				SelectedDA = Cast<UMontageSlotInterruptDataAsset>(AssetData.GetAsset());
			}
			else
			{
				SelectedDA = nullptr;
			}
			
			// 更新编辑器控件
			if (EditorWidget.IsValid())
			{
				EditorWidget->SetDataAsset(SelectedDA.Get());
			}
		})
		.AllowClear(true)
		.DisplayUseSelected(true)
		.DisplayBrowse(true)
		.EnableContentPicker(true);
}

TSharedRef<SWidget> SSlotInterruptEditorTabHost::CreateTableArea()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(5.0f)
		[
			SNew(SBox)
			.MinDesiredHeight(400.0f)
			[
				SAssignNew(EditorWidget, SSlotInterruptEditorWidget)
				.DataAsset(SelectedDA.Get())
			]
		];
}

TSharedRef<SWidget> SSlotInterruptEditorTabHost::CreateBottomToolbar()
{
	return SNew(SHorizontalBox)
	
		// 左侧：操作按钮
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SHorizontalBox)
			
			// 保存按钮
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.0f, 0.0f, 5.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("SaveBtn", "保存"))
				.ToolTipText(LOCTEXT("SaveTooltip", "保存当前的打断规则配置"))
				.IsEnabled_Lambda([this]() { return SelectedDA != nullptr; })
				.OnClicked(this, &SSlotInterruptEditorTabHost::OnSaveClicked)
			]
			
			// 重置按钮
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.0f, 0.0f, 5.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("ResetBtn", "重置"))
				.ToolTipText(LOCTEXT("ResetTooltip", "重置为默认打断规则"))
				.IsEnabled_Lambda([this]() { return SelectedDA != nullptr; })
				.OnClicked(this, &SSlotInterruptEditorTabHost::OnResetClicked)
			]
		]
		
		// 中间：占位符
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		[
			SNew(SSpacer)
		]
		
		// 右侧：状态信息
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text_Lambda([this]()
			{
				if (SelectedDA)
				{
					int32 RuleCount = SelectedDA->InterruptRules.Num();
					return FText::Format(LOCTEXT("RuleCountFormat", "共 {0} 条打断规则"), FText::AsNumber(RuleCount));
				}
				return LOCTEXT("NoDataAsset", "未选择数据资产");
			})
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
		];
}

// ========== 事件处理 ==========

FText SSlotInterruptEditorTabHost::GetCurrentDataAssetText() const
{
	if (SelectedDA)
	{
		FString AssetName = SelectedDA->GetName();
		return FText::FromString(FString::Printf(TEXT("当前配置: %s"), *AssetName));
	}
	return LOCTEXT("NoSelection", "未选择配置");
}

FReply SSlotInterruptEditorTabHost::OnSaveClicked() const
{
	if (SelectedDA)
	{
		// 标记资产为脏数据，确保保存
		SelectedDA->MarkPackageDirty();
		
		// 显示保存成功消息
		FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("SaveSuccess", "打断规则配置已保存成功！"));
	}
	return FReply::Handled();
}

FReply SSlotInterruptEditorTabHost::OnResetClicked()
{
	if (SelectedDA)
	{
		// 弹出确认对话框
		EAppReturnType::Type Result = FMessageDialog::Open(EAppMsgType::YesNo, 
			LOCTEXT("ResetConfirm", "确定要重置所有打断规则吗？这将清空所有自定义规则。"));
		
		if (Result == EAppReturnType::Yes)
		{
			SelectedDA->ClearAllRules();
			
			// 刷新编辑器界面
			if (EditorWidget.IsValid())
			{
				EditorWidget->RefreshSlotGrid();
			}
			
			FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("ResetSuccess", "打断规则已重置！"));
		}
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE 