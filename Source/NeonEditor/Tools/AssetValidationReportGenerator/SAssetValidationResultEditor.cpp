// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "SAssetValidationResultEditor.h"
#include "ValidationReportGenerator.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"
#include "Styling/CoreStyle.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetData.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "../Utilities/TextureValidationLibrary.h"
#include "../Validation/TextureValidationSettings.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Editor.h"
#include "HAL/PlatformFilemanager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#define LOCTEXT_NAMESPACE "AssetValidationResultEditor"

void SAssetValidationErrorRow::Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& InOwnerTableView)
{
	ErrorItem = InArgs._ErrorItem;
	ParentEditor = InArgs._ParentEditor;

	SMultiColumnTableRow<TSharedPtr<FAssetValidationError>>::Construct(
		SMultiColumnTableRow<TSharedPtr<FAssetValidationError>>::FArguments(),
		InOwnerTableView
	);
}

TSharedRef<SWidget> SAssetValidationErrorRow::GenerateWidgetForColumn(const FName& InColumnName)
{
	if (InColumnName == TEXT("AssetType"))
	{
		return SNew(STextBlock)
			.Text(FText::FromString(ErrorItem->AssetType))
			.ColorAndOpacity(FLinearColor(0.8f, 0.8f, 1.0f));
	}
	else if (InColumnName == TEXT("AssetPath"))
	{
		return SNew(STextBlock)
			.Text(FText::FromString(ErrorItem->AssetPath))
			.ToolTipText(FText::FromString(ErrorItem->ErrorDescription));
	}
	else if (InColumnName == TEXT("ErrorType"))
	{
		return SNew(STextBlock)
			.Text(FText::FromString(ErrorItem->ErrorType));
	}
	else if (InColumnName == TEXT("CurrentValue"))
	{
		return SNew(STextBlock)
			.Text(FText::FromString(ErrorItem->CurrentValue));
	}
	else if (InColumnName == TEXT("RecommendedValue"))
	{
		return SNew(STextBlock)
			.Text(FText::FromString(ErrorItem->RecommendedValue));
	}
	else if (InColumnName == TEXT("Priority"))
	{
		FLinearColor PriorityColor = FLinearColor::White;
		if (ErrorItem->Priority == TEXT("High"))
			PriorityColor = FLinearColor::Red;
		else if (ErrorItem->Priority == TEXT("Medium"))
			PriorityColor = FLinearColor::Yellow;
		else if (ErrorItem->Priority == TEXT("Low"))
			PriorityColor = FLinearColor::Green;

		return SNew(STextBlock)
			.Text(FText::FromString(ErrorItem->Priority))
			.ColorAndOpacity(PriorityColor);
	}
	else if (InColumnName == TEXT("Actions"))
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2.0f)
			[
				SNew(SButton)
				.Text(ErrorItem->bCanAutoFix ? LOCTEXT("ApplyFix", "应用修复") : LOCTEXT("EditManually", "手动编辑"))
				.IsEnabled(ErrorItem->Asset.IsValid())
				.OnClicked(this, ErrorItem->bCanAutoFix ? &SAssetValidationErrorRow::OnApplyFixClicked : &SAssetValidationErrorRow::OnEditManuallyClicked)
			];
	}

	return SNullWidget::NullWidget;
}

FReply SAssetValidationErrorRow::OnApplyFixClicked()
{
	if (ParentEditor)
	{
		ParentEditor->ApplyFixForError(ErrorItem);
	}
	return FReply::Handled();
}

FReply SAssetValidationErrorRow::OnEditManuallyClicked()
{
	// 打开资产编辑器
	if (ErrorItem->Asset.IsValid())
	{
		// 使用AssetEditorSubsystem打开资产编辑器
		// 这不应该影响父窗口的显示状态
		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(ErrorItem->Asset.Get());
	}
	// 返回Unhandled让事件继续传递，避免窗口关闭
	return FReply::Unhandled();
}

void SAssetValidationResultEditor::Construct(const FArguments& InArgs)
{
	CurrentValidationPath = InArgs._ValidationPath;
	CurrentAssetTypeFilter = InArgs._AssetTypeFilter;

	// 初始化资产类型选项 - 支持扩展更多类型
	AssetTypeOptions.Add(MakeShared<FString>(TEXT("All")));
	AssetTypeOptions.Add(MakeShared<FString>(TEXT("Texture")));
	AssetTypeOptions.Add(MakeShared<FString>(TEXT("StaticMesh")));
	// TODO: 后续可以添加更多类型
	// AssetTypeOptions.Add(MakeShared<FString>(TEXT("Material")));
	// AssetTypeOptions.Add(MakeShared<FString>(TEXT("Animation")));
	// AssetTypeOptions.Add(MakeShared<FString>(TEXT("SkeletalMesh")));

	// 设置默认选择
	for (auto& Option : AssetTypeOptions)
	{
		if (*Option == CurrentAssetTypeFilter)
		{
			SelectedAssetType = Option;
			break;
		}
	}
	if (!SelectedAssetType.IsValid())
	{
		SelectedAssetType = AssetTypeOptions[0];
	}

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
		.Padding(8.0f)
		[
			SNew(SVerticalBox)

			// 控制面板 - PropertyMatrix风格
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				CreateControlPanel()
			]

			// 问题列表
			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
			[
				SAssignNew(ErrorListView, SListView<TSharedPtr<FAssetValidationError>>)
				.ListItemsSource(&ValidationErrors)
				.OnGenerateRow(this, &SAssetValidationResultEditor::OnGenerateRowForList)
				.HeaderRow(CreateHeaderRow())
			]
		]
	];

	// 执行初始验证
	ValidateAssetsInPath(CurrentValidationPath);
}

TSharedRef<SWidget> SAssetValidationResultEditor::CreateControlPanel()
{
	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("DetailsView.CategoryTop"))
		.Padding(8.0f)
		[
			SNew(SVerticalBox)

			// 标题和统计信息
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("EditorTitle", "存量资产验证与修复"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(10.0f, 0.0f, 0.0f, 0.0f)
				[
					SAssignNew(TotalErrorsText, STextBlock)
					.Text(LOCTEXT("NoErrors", "总问题: 0"))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(10.0f, 0.0f, 0.0f, 0.0f)
				[
					SAssignNew(FixableErrorsText, STextBlock)
					.Text(LOCTEXT("NoFixable", "可修复: 0"))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(10.0f, 0.0f, 0.0f, 0.0f)
				[
					SAssignNew(NonFixableErrorsText, STextBlock)
					.Text(LOCTEXT("NoNonFixable", "需导出: 0"))
				]
			]

			// 资产类型选择和操作按钮
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)

				// 资产类型选择
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0.0f, 0.0f, 10.0f, 0.0f)
				[
					CreateAssetTypeSelector()
				]

				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				[
					SNullWidget::NullWidget
				]

				// 操作按钮
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(5.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.Text(LOCTEXT("Refresh", "刷新"))
					.OnClicked(this, &SAssetValidationResultEditor::OnRefreshClicked)
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(5.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.Text(LOCTEXT("ApplyAllFixes", "应用所有修复"))
					.OnClicked(this, &SAssetValidationResultEditor::OnApplyAllFixesClicked)
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(5.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.Text(LOCTEXT("ExportReport", "导出不可修复问题"))
					.OnClicked(this, &SAssetValidationResultEditor::OnExportNonFixableReportClicked)
				]
			]

			// 路径信息
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 8.0f, 0.0f, 0.0f)
			[
				SAssignNew(PathText, STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("验证路径: %s"), *CurrentValidationPath)))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))
				.ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.7f, 1.0f))
			]
		];
}

TSharedRef<SWidget> SAssetValidationResultEditor::CreateAssetTypeSelector()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.0f, 0.0f, 5.0f, 0.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("AssetTypeLabel", "资产类型:"))
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SAssignNew(AssetTypeComboBox, SComboBox<TSharedPtr<FString>>)
			.OptionsSource(&AssetTypeOptions)
			.OnGenerateWidget(this, &SAssetValidationResultEditor::MakeAssetTypeWidget)
			.OnSelectionChanged(this, &SAssetValidationResultEditor::OnAssetTypeSelectionChanged)
			[
				SNew(STextBlock)
				.Text(this, &SAssetValidationResultEditor::GetCurrentAssetTypeText)
			]
		];
}

void SAssetValidationResultEditor::OnAssetTypeSelectionChanged(TSharedPtr<FString> SelectedItem, ESelectInfo::Type SelectInfo)
{
	SelectedAssetType = SelectedItem;
	if (SelectedAssetType.IsValid())
	{
		SetAssetTypeFilter(*SelectedAssetType);
	}
}

TSharedRef<SWidget> SAssetValidationResultEditor::MakeAssetTypeWidget(TSharedPtr<FString> InOption)
{
	return SNew(STextBlock).Text(FText::FromString(*InOption));
}

FText SAssetValidationResultEditor::GetCurrentAssetTypeText() const
{
	return SelectedAssetType.IsValid() ? FText::FromString(*SelectedAssetType) : FText::FromString(TEXT("All"));
}

TSharedRef<SHeaderRow> SAssetValidationResultEditor::CreateHeaderRow()
{
	return SNew(SHeaderRow)
		+ SHeaderRow::Column(TEXT("AssetType"))
		.DefaultLabel(LOCTEXT("AssetTypeColumn", "类型"))
		.FixedWidth(80.0f)

		+ SHeaderRow::Column(TEXT("AssetPath"))
		.DefaultLabel(LOCTEXT("AssetPathColumn", "资产路径"))
		.FillWidth(0.35f)

		+ SHeaderRow::Column(TEXT("ErrorType"))
		.DefaultLabel(LOCTEXT("ErrorTypeColumn", "问题类型"))
		.FillWidth(0.15f)

		+ SHeaderRow::Column(TEXT("CurrentValue"))
		.DefaultLabel(LOCTEXT("CurrentValueColumn", "当前值"))
		.FillWidth(0.15f)

		+ SHeaderRow::Column(TEXT("RecommendedValue"))
		.DefaultLabel(LOCTEXT("RecommendedValueColumn", "建议值"))
		.FillWidth(0.15f)

		+ SHeaderRow::Column(TEXT("Priority"))
		.DefaultLabel(LOCTEXT("PriorityColumn", "优先级"))
		.FillWidth(0.1f)

		+ SHeaderRow::Column(TEXT("Actions"))
		.DefaultLabel(LOCTEXT("ActionsColumn", "操作"))
		.FillWidth(0.1f);
}

TSharedRef<ITableRow> SAssetValidationResultEditor::OnGenerateRowForList(TSharedPtr<FAssetValidationError> InItem, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(SAssetValidationErrorRow, OwnerTable)
		.ErrorItem(InItem)
		.ParentEditor(this);
}

void SAssetValidationResultEditor::ValidateAssetsInPath(const FString& AssetPath)
{
	CurrentValidationPath = AssetPath;
	CollectValidationErrors(AssetPath, CurrentAssetTypeFilter);
	UpdateStatistics();

	if (ErrorListView.IsValid())
	{
		ErrorListView->RequestListRefresh();
	}

	if (PathText.IsValid())
	{
		PathText->SetText(FText::FromString(FString::Printf(TEXT("验证路径: %s"), *CurrentValidationPath)));
	}
}

void SAssetValidationResultEditor::SetAssetTypeFilter(const FString& InAssetTypeFilter)
{
	CurrentAssetTypeFilter = InAssetTypeFilter;
	ValidateAssetsInPath(CurrentValidationPath);
}

void SAssetValidationResultEditor::CollectValidationErrors(const FString& AssetPath, const FString& AssetTypeFilter)
{
	ValidationErrors.Empty();

	// 获取AssetRegistry
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	// 查找指定路径下的所有资产
	TArray<FAssetData> AllAssets;
	AssetRegistry.GetAssetsByPath(FName(*AssetPath), AllAssets, true);

	for (const FAssetData& AssetData : AllAssets)
	{
		// 纹理验证
		if (AssetTypeFilter == TEXT("All") || AssetTypeFilter == TEXT("Texture"))
		{
			if (AssetData.AssetClassPath == UTexture2D::StaticClass()->GetClassPathName())
			{
				UTexture2D* Texture = Cast<UTexture2D>(AssetData.GetAsset());
				if (Texture)
				{
					CollectErrorsForTexture(Texture, AssetData.PackageName.ToString());
				}
			}
		}

		// 静态网格验证
		if (AssetTypeFilter == TEXT("All") || AssetTypeFilter == TEXT("StaticMesh"))
		{
			if (AssetData.AssetClassPath == UStaticMesh::StaticClass()->GetClassPathName())
			{
				UStaticMesh* StaticMesh = Cast<UStaticMesh>(AssetData.GetAsset());
				if (StaticMesh)
				{
					CollectErrorsForStaticMesh(StaticMesh, AssetData.PackageName.ToString());
				}
			}
		}

		// TODO: 为未来的资产类型预留扩展点
		// 材质验证
		// if (AssetTypeFilter == TEXT("All") || AssetTypeFilter == TEXT("Material"))
		// {
		//     if (AssetData.AssetClassPath == UMaterial::StaticClass()->GetClassPathName())
		//     {
		//         UMaterial* Material = Cast<UMaterial>(AssetData.GetAsset());
		//         if (Material)
		//         {
		//             CollectErrorsForMaterial(Material, AssetData.PackageName.ToString());
		//         }
		//     }
		// }

		// 骨骼网格验证
		// if (AssetTypeFilter == TEXT("All") || AssetTypeFilter == TEXT("SkeletalMesh"))
		// {
		//     if (AssetData.AssetClassPath == USkeletalMesh::StaticClass()->GetClassPathName())
		//     {
		//         USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(AssetData.GetAsset());
		//         if (SkeletalMesh)
		//         {
		//             CollectErrorsForSkeletalMesh(SkeletalMesh, AssetData.PackageName.ToString());
		//         }
		//     }
		// }
	}
}

void SAssetValidationResultEditor::CollectErrorsForTexture(UTexture2D* Texture, const FString& AssetPath)
{
	const UTextureValidationSettings* Settings = GetDefault<UTextureValidationSettings>();
	if (!Settings) return;

	// 检查TextureStreaming - 可修复
	if (Settings->bEnableTextureStreamingCheck)
	{
		bool bStreamingExcluded = Settings->IsTextureGroupExcludedFromStreaming(Texture->LODGroup);
		if (!bStreamingExcluded && !UTextureValidationLibrary::IsTextureStreamingEnabled(Texture))
		{
			auto ErrorItem = MakeShared<FAssetValidationError>();
			ErrorItem->Asset = Texture;
			ErrorItem->AssetPath = AssetPath;
			ErrorItem->AssetType = TEXT("Texture2D");
			ErrorItem->ErrorType = TEXT("TextureStreaming");
			ErrorItem->CurrentValue = TEXT("关闭");
			ErrorItem->RecommendedValue = TEXT("开启");
			ErrorItem->bCanAutoFix = true;
			ErrorItem->Priority = Settings->bTextureStreamingAsError ? TEXT("High") : TEXT("Medium");
			ErrorItem->ErrorDescription = TEXT("纹理流送未开启，可能影响内存使用");

			ValidationErrors.Add(ErrorItem);
		}
	}

	// 检查2的幂次 - 不可修复
	if (Settings->bEnablePowerOfTwoCheck)
	{
		bool bPowerOfTwoExcluded = Settings->IsTextureGroupExcludedFromPowerOfTwo(Texture->LODGroup) ||
								   Settings->IsAssetPathInPowerOfTwoWhitelist(AssetPath);
		if (!bPowerOfTwoExcluded && !UTextureValidationLibrary::IsPowerOfTwo(Texture))
		{
			auto ErrorItem = MakeShared<FAssetValidationError>();
			ErrorItem->Asset = Texture;
			ErrorItem->AssetPath = AssetPath;
			ErrorItem->AssetType = TEXT("Texture2D");
			ErrorItem->ErrorType = TEXT("PowerOfTwo");
			ErrorItem->CurrentValue = FString::Printf(TEXT("%dx%d"), Texture->GetSizeX(), Texture->GetSizeY());

			int32 NewWidth = FMath::RoundUpToPowerOfTwo(Texture->GetSizeX());
			int32 NewHeight = FMath::RoundUpToPowerOfTwo(Texture->GetSizeY());
			ErrorItem->RecommendedValue = FString::Printf(TEXT("%dx%d"), NewWidth, NewHeight);

			ErrorItem->bCanAutoFix = false;
			ErrorItem->Priority = Settings->bPowerOfTwoAsError ? TEXT("High") : TEXT("Medium");
			ErrorItem->ErrorDescription = TEXT("纹理尺寸不是2的幂次，需要重新导入");

			ValidationErrors.Add(ErrorItem);
		}
	}
}

void SAssetValidationResultEditor::CollectErrorsForStaticMesh(UStaticMesh* StaticMesh, const FString& AssetPath)
{
	// 使用统一的验证函数，避免重复读取INI和验证逻辑
	FString Status, Message, Category;
	int32 TriangleCount, MaxTriangles;
	bool bNaniteEnabled, bNaniteRequired;

	bool bAllPass = UValidationReportGenerator::ValidateSingleStaticMesh(StaticMesh, AssetPath,
		Status, Message, Category, TriangleCount, MaxTriangles, bNaniteEnabled, bNaniteRequired);

	// 根据验证结果创建Error项
	if (!bAllPass)
	{
		// 如果有面数问题，创建面数Error
		if (TriangleCount > MaxTriangles)
		{
			auto ErrorItem = MakeShared<FAssetValidationError>();
			ErrorItem->Asset = StaticMesh;
			ErrorItem->AssetPath = AssetPath;
			ErrorItem->AssetType = TEXT("StaticMesh");
			ErrorItem->ErrorType = TEXT("TriangleCount");
			ErrorItem->CurrentValue = FString::Printf(TEXT("%d"), TriangleCount);
			ErrorItem->RecommendedValue = FString::Printf(TEXT("%d"), MaxTriangles);
			ErrorItem->bCanAutoFix = false;
			ErrorItem->Priority = Status == TEXT("Error") ? TEXT("High") : TEXT("Medium");
			ErrorItem->ErrorDescription = FString::Printf(TEXT("面数超过%s限制 (%d > %d)"), *Category, TriangleCount, MaxTriangles);

			ValidationErrors.Add(ErrorItem);
		}

		// 如果有Nanite问题，创建Nanite Error
		if (bNaniteRequired && !bNaniteEnabled)
		{
			auto ErrorItem = MakeShared<FAssetValidationError>();
			ErrorItem->Asset = StaticMesh;
			ErrorItem->AssetPath = AssetPath;
			ErrorItem->AssetType = TEXT("StaticMesh");
			ErrorItem->ErrorType = TEXT("Nanite");
			ErrorItem->CurrentValue = TEXT("关闭");
			ErrorItem->RecommendedValue = TEXT("开启");
			ErrorItem->bCanAutoFix = true;
			ErrorItem->Priority = Status == TEXT("Error") ? TEXT("High") : TEXT("Medium");
			ErrorItem->ErrorDescription = TEXT("静态网格必须开启Nanite");

			ValidationErrors.Add(ErrorItem);
		}
	}
}

void SAssetValidationResultEditor::UpdateStatistics()
{
	int32 TotalErrors = ValidationErrors.Num();
	int32 FixableErrors = 0;
	int32 NonFixableErrors = 0;

	for (const auto& Error : ValidationErrors)
	{
		if (Error->bCanAutoFix)
		{
			FixableErrors++;
		}
		else
		{
			NonFixableErrors++;
		}
	}

	if (TotalErrorsText.IsValid())
	{
		TotalErrorsText->SetText(FText::FromString(FString::Printf(TEXT("总问题: %d"), TotalErrors)));
	}

	if (FixableErrorsText.IsValid())
	{
		FixableErrorsText->SetText(FText::FromString(FString::Printf(TEXT("可修复: %d"), FixableErrors)));
	}

	if (NonFixableErrorsText.IsValid())
	{
		NonFixableErrorsText->SetText(FText::FromString(FString::Printf(TEXT("需导出: %d"), NonFixableErrors)));
	}
}

FReply SAssetValidationResultEditor::OnRefreshClicked()
{
	ValidateAssetsInPath(CurrentValidationPath);
	return FReply::Handled();
}

FReply SAssetValidationResultEditor::OnApplyAllFixesClicked()
{
	ApplyAllAutoFixes();
	return FReply::Handled();
}

FReply SAssetValidationResultEditor::OnExportNonFixableReportClicked()
{
	ExportNonFixableIssuesReport();
	return FReply::Handled();
}

void SAssetValidationResultEditor::ApplyFixForError(TSharedPtr<FAssetValidationError> ErrorItem)
{
	if (!ErrorItem->Asset.IsValid())
		return;

	bool bFixApplied = false;
	FString FixResultMessage;

	// 纹理修复
	if (ErrorItem->AssetType == TEXT("Texture2D"))
	{
		UTexture2D* Texture = Cast<UTexture2D>(ErrorItem->Asset.Get());
		if (Texture)
		{
			if (ErrorItem->ErrorType == TEXT("TextureStreaming"))
			{
				bFixApplied = FixTextureStreamingError(Texture);
				FixResultMessage = bFixApplied ? TEXT("已开启纹理流送") : TEXT("开启纹理流送失败");
			}
			else if (ErrorItem->ErrorType == TEXT("VirtualTextureStreaming"))
			{
				bFixApplied = FixVirtualTextureStreamingError(Texture);
				FixResultMessage = bFixApplied ? TEXT("已开启虚拟纹理流送") : TEXT("开启虚拟纹理流送失败");
			}
		}
	}
	// 静态网格修复
	else if (ErrorItem->AssetType == TEXT("StaticMesh"))
	{
		UStaticMesh* StaticMesh = Cast<UStaticMesh>(ErrorItem->Asset.Get());
		if (StaticMesh)
		{
			if (ErrorItem->ErrorType == TEXT("Nanite"))
			{
				bFixApplied = FixNaniteError(StaticMesh);
				FixResultMessage = bFixApplied ? TEXT("已开启Nanite") : TEXT("开启Nanite失败");
			}
		}
	}

	// 显示结果通知
	FNotificationInfo NotificationInfo(FText::FromString(FixResultMessage));
	NotificationInfo.ExpireDuration = 3.0f;
	NotificationInfo.Image = bFixApplied ? FCoreStyle::Get().GetBrush("Icons.SuccessWithColor") : FCoreStyle::Get().GetBrush("Icons.ErrorWithColor");
	FSlateNotificationManager::Get().AddNotification(NotificationInfo);

	// 如果修复成功，从列表中移除该错误
	if (bFixApplied)
	{
		ValidationErrors.Remove(ErrorItem);
		ErrorListView->RequestListRefresh();
		UpdateStatistics();
	}
}

void SAssetValidationResultEditor::ApplyAllAutoFixes()
{
	int32 FixedCount = 0;

	// 从后往前遍历，这样移除元素时不会影响索引
	for (int32 i = ValidationErrors.Num() - 1; i >= 0; i--)
	{
		auto ErrorItem = ValidationErrors[i];
		if (ErrorItem->bCanAutoFix && ErrorItem->Asset.IsValid())
		{
			bool bFixed = false;

			// 纹理修复
			if (ErrorItem->AssetType == TEXT("Texture2D"))
			{
				UTexture2D* Texture = Cast<UTexture2D>(ErrorItem->Asset.Get());
				if (Texture)
				{
					if (ErrorItem->ErrorType == TEXT("TextureStreaming"))
					{
						bFixed = FixTextureStreamingError(Texture);
					}
					else if (ErrorItem->ErrorType == TEXT("VirtualTextureStreaming"))
					{
						bFixed = FixVirtualTextureStreamingError(Texture);
					}
				}
			}
			// 静态网格修复
			else if (ErrorItem->AssetType == TEXT("StaticMesh"))
			{
				UStaticMesh* StaticMesh = Cast<UStaticMesh>(ErrorItem->Asset.Get());
				if (StaticMesh)
				{
					if (ErrorItem->ErrorType == TEXT("Nanite"))
					{
						bFixed = FixNaniteError(StaticMesh);
					}
				}
			}

			if (bFixed)
			{
				ValidationErrors.RemoveAt(i);
				FixedCount++;
			}
		}
	}

	// 刷新UI
	ErrorListView->RequestListRefresh();
	UpdateStatistics();

	// 显示结果
	FString ResultMessage = FString::Printf(TEXT("成功修复 %d 个问题"), FixedCount);
	FNotificationInfo NotificationInfo(FText::FromString(ResultMessage));
	NotificationInfo.ExpireDuration = 3.0f;
	NotificationInfo.Image = FCoreStyle::Get().GetBrush("Icons.SuccessWithColor");
	FSlateNotificationManager::Get().AddNotification(NotificationInfo);
}

void SAssetValidationResultEditor::ExportNonFixableIssuesReport()
{
	// 收集不可修复的问题
	TArray<TSharedPtr<FAssetValidationError>> NonFixableIssues;
	for (const auto& Issue : ValidationErrors)
	{
		if (!Issue->bCanAutoFix)
		{
			NonFixableIssues.Add(Issue);
		}
	}

	if (NonFixableIssues.Num() == 0)
	{
		FNotificationInfo NotificationInfo(FText::FromString(TEXT("没有需要导出的问题")));
		NotificationInfo.ExpireDuration = 2.0f;
		FSlateNotificationManager::Get().AddNotification(NotificationInfo);
		return;
	}

	// 构建CSV内容
	FString CSVContent = TEXT("AssetType,AssetPath,ErrorType,CurrentValue,RecommendedValue,Priority,Description\n");

	for (const auto& Issue : NonFixableIssues)
	{
		FString Line = FString::Printf(TEXT("%s,%s,%s,%s,%s,%s,%s\n"),
			*Issue->AssetType,
			*Issue->AssetPath,
			*Issue->ErrorType,
			*Issue->CurrentValue,
			*Issue->RecommendedValue,
			*Issue->Priority,
			*Issue->ErrorDescription
		);

		CSVContent += Line;
	}

	// 生成文件路径
	FString ProjectDir = FPaths::ProjectDir();
	FString SavedDir = ProjectDir / TEXT("Saved/ValidationReports/");

	// 确保目录存在
	IFileManager::Get().MakeDirectory(*SavedDir, true);

	// 生成文件名（带时间戳）
	FDateTime Now = FDateTime::Now();
	FString FileName = FString::Printf(TEXT("NonFixableIssues_%s_%s.csv"),
		*CurrentAssetTypeFilter, *Now.ToString(TEXT("%Y%m%d_%H%M%S")));
	FString FilePath = SavedDir / FileName;

	// 写入文件
	if (FFileHelper::SaveStringToFile(CSVContent, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		FText NotificationText = FText::FromString(FString::Printf(TEXT("报告已导出到: %s"), *FilePath));
		FNotificationInfo NotificationInfo(NotificationText);
		NotificationInfo.ExpireDuration = 5.0f;
		FSlateNotificationManager::Get().AddNotification(NotificationInfo);
	}
}

bool SAssetValidationResultEditor::FixTextureStreamingError(UTexture2D* Texture)
{
	Texture->NeverStream = false;
	Texture->MarkPackageDirty();
	return true;
}

bool SAssetValidationResultEditor::FixVirtualTextureStreamingError(UTexture2D* Texture)
{
	Texture->VirtualTextureStreaming = 1;
	Texture->MarkPackageDirty();
	return true;
}

bool SAssetValidationResultEditor::FixNaniteError(UStaticMesh* StaticMesh)
{
	StaticMesh->NaniteSettings.bEnabled = true;
	StaticMesh->MarkPackageDirty();
	return true;
}

#undef LOCTEXT_NAMESPACE