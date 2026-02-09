// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "SAssetValidationPreview.h"
#include "ValidationReportGenerator.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"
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
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformFilemanager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#define LOCTEXT_NAMESPACE "AssetValidationPreview"

// 可修复项目的行UI
class SFixableAssetRow : public SMultiColumnTableRow<TSharedPtr<FAssetIssueItem>>
{
public:
	SLATE_BEGIN_ARGS(SFixableAssetRow) {}
		SLATE_ARGUMENT(TSharedPtr<FAssetIssueItem>, Item)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& InOwnerTableView)
	{
		Item = InArgs._Item;
		SMultiColumnTableRow<TSharedPtr<FAssetIssueItem>>::Construct(
			SMultiColumnTableRow<TSharedPtr<FAssetIssueItem>>::FArguments(),
			InOwnerTableView
		);
	}

	virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& InColumnName) override
	{
		if (InColumnName == TEXT("Fix"))
		{
			return SNew(SCheckBox)
				.IsChecked_Lambda([this]() { return Item->bSelected ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([this](ECheckBoxState NewState) { Item->bSelected = (NewState == ECheckBoxState::Checked); });
		}
		else if (InColumnName == TEXT("AssetType"))
		{
			return SNew(STextBlock).Text(FText::FromString(Item->AssetType));
		}
		else if (InColumnName == TEXT("Asset"))
		{
			return SNew(STextBlock).Text(FText::FromString(Item->AssetPath));
		}
		else if (InColumnName == TEXT("Issue"))
		{
			return SNew(STextBlock).Text(FText::FromString(Item->IssueType));
		}
		else if (InColumnName == TEXT("Current"))
		{
			return SNew(STextBlock).Text(FText::FromString(Item->CurrentValue));
		}
		else if (InColumnName == TEXT("Recommended"))
		{
			return SNew(STextBlock).Text(FText::FromString(Item->RecommendedValue));
		}

		return SNullWidget::NullWidget;
	}

private:
	TSharedPtr<FAssetIssueItem> Item;
};

// 不可修复项目的行UI
class SExportableAssetRow : public SMultiColumnTableRow<TSharedPtr<FAssetIssueItem>>
{
public:
	SLATE_BEGIN_ARGS(SExportableAssetRow) {}
		SLATE_ARGUMENT(TSharedPtr<FAssetIssueItem>, Item)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& InOwnerTableView)
	{
		Item = InArgs._Item;
		SMultiColumnTableRow<TSharedPtr<FAssetIssueItem>>::Construct(
			SMultiColumnTableRow<TSharedPtr<FAssetIssueItem>>::FArguments(),
			InOwnerTableView
		);
	}

	virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& InColumnName) override
	{
		if (InColumnName == TEXT("AssetType"))
		{
			return SNew(STextBlock).Text(FText::FromString(Item->AssetType));
		}
		else if (InColumnName == TEXT("Asset"))
		{
			return SNew(STextBlock).Text(FText::FromString(Item->AssetPath));
		}
		else if (InColumnName == TEXT("Issue"))
		{
			return SNew(STextBlock).Text(FText::FromString(Item->IssueType));
		}
		else if (InColumnName == TEXT("Description"))
		{
			return SNew(STextBlock).Text(FText::FromString(Item->Description));
		}
		else if (InColumnName == TEXT("Priority"))
		{
			FLinearColor PriorityColor = FLinearColor::White;
			if (Item->Priority == TEXT("High"))
				PriorityColor = FLinearColor::Red;
			else if (Item->Priority == TEXT("Medium"))
				PriorityColor = FLinearColor::Yellow;
			else if (Item->Priority == TEXT("Low"))
				PriorityColor = FLinearColor::Green;

			return SNew(STextBlock)
				.Text(FText::FromString(Item->Priority))
				.ColorAndOpacity(PriorityColor);
		}

		return SNullWidget::NullWidget;
	}

private:
	TSharedPtr<FAssetIssueItem> Item;
};

void SAssetValidationPreview::Construct(const FArguments& InArgs)
{
	ValidationPath = InArgs._ValidationPath;
	AssetTypeFilter = InArgs._AssetTypeFilter;

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
		.Padding(10.0f)
		[
			SNew(SVerticalBox)

			// 标题和资产类型信息
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("PreviewTitle", "资产验证预览"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
					.Justification(ETextJustify::Center)
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SAssignNew(AssetTypeText, STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("类型: %s"), *AssetTypeFilter)))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				]
			]

			// 分隔线
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SNew(SSeparator)
			]

			// 可修复问题区域
			+ SVerticalBox::Slot()
			.FillHeight(0.5f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("DetailsView.CategoryTop"))
				.Padding(5.0f)
				[
					SNew(SVerticalBox)

					// 标题行
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 0.0f, 0.0f, 5.0f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.FillWidth(1.0f)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("FixableIssues", "可直接修复的问题"))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						[
							SAssignNew(FixableCountText, STextBlock)
							.Text(LOCTEXT("NoFixableIssues", "数量: 0"))
						]
					]

					// 可修复列表
					+ SVerticalBox::Slot()
					.FillHeight(1.0f)
					[
						SAssignNew(FixableListView, SListView<TSharedPtr<FAssetIssueItem>>)
						.ListItemsSource(&FixableIssues)
						.OnGenerateRow(this, &SAssetValidationPreview::OnGenerateFixableRow)
						.HeaderRow(
							SNew(SHeaderRow)
							+ SHeaderRow::Column(TEXT("Fix"))
							.DefaultLabel(LOCTEXT("FixColumn", "修复"))
							.FixedWidth(50.0f)

							+ SHeaderRow::Column(TEXT("AssetType"))
							.DefaultLabel(LOCTEXT("AssetTypeColumn", "类型"))
							.FixedWidth(80.0f)

							+ SHeaderRow::Column(TEXT("Asset"))
							.DefaultLabel(LOCTEXT("AssetColumn", "资产路径"))
							.FillWidth(0.35f)

							+ SHeaderRow::Column(TEXT("Issue"))
							.DefaultLabel(LOCTEXT("IssueColumn", "问题"))
							.FillWidth(0.2f)

							+ SHeaderRow::Column(TEXT("Current"))
							.DefaultLabel(LOCTEXT("CurrentColumn", "当前值"))
							.FillWidth(0.2f)

							+ SHeaderRow::Column(TEXT("Recommended"))
							.DefaultLabel(LOCTEXT("RecommendedColumn", "建议值"))
							.FillWidth(0.15f)
						)
					]
				]
			]

			// 需导出问题区域
			+ SVerticalBox::Slot()
			.FillHeight(0.5f)
			.Padding(0.0f, 10.0f, 0.0f, 0.0f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("DetailsView.CategoryTop"))
				.Padding(5.0f)
				[
					SNew(SVerticalBox)

					// 标题行
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 0.0f, 0.0f, 5.0f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.FillWidth(1.0f)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("ExportableIssues", "需要手动处理的问题（将导出到CSV）"))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						[
							SAssignNew(ExportableCountText, STextBlock)
							.Text(LOCTEXT("NoExportableIssues", "数量: 0"))
						]
					]

					// 导出列表
					+ SVerticalBox::Slot()
					.FillHeight(1.0f)
					[
						SAssignNew(ExportableListView, SListView<TSharedPtr<FAssetIssueItem>>)
						.ListItemsSource(&ExportableIssues)
						.OnGenerateRow(this, &SAssetValidationPreview::OnGenerateExportableRow)
						.HeaderRow(
							SNew(SHeaderRow)
							+ SHeaderRow::Column(TEXT("AssetType"))
							.DefaultLabel(LOCTEXT("AssetTypeColumn", "类型"))
							.FixedWidth(80.0f)

							+ SHeaderRow::Column(TEXT("Asset"))
							.DefaultLabel(LOCTEXT("AssetColumn", "资产路径"))
							.FillWidth(0.35f)

							+ SHeaderRow::Column(TEXT("Issue"))
							.DefaultLabel(LOCTEXT("IssueColumn", "问题"))
							.FillWidth(0.2f)

							+ SHeaderRow::Column(TEXT("Description"))
							.DefaultLabel(LOCTEXT("DescriptionColumn", "描述"))
							.FillWidth(0.35f)

							+ SHeaderRow::Column(TEXT("Priority"))
							.DefaultLabel(LOCTEXT("PriorityColumn", "优先级"))
							.FillWidth(0.1f)
						)
					]
				]
			]

			// 按钮区域
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 10.0f, 0.0f, 0.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				[
					SNullWidget::NullWidget
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0.0f, 0.0f, 5.0f, 0.0f)
				[
					SNew(SButton)
					.Text(LOCTEXT("Cancel", "取消"))
					.OnClicked(this, &SAssetValidationPreview::OnCancelClicked)
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SButton)
					.Text(LOCTEXT("ApplyAndExport", "应用修复并导出"))
					.OnClicked(this, &SAssetValidationPreview::OnApplyAndExportClicked)
				]
			]
		]
	];

	// 执行验证
	RunValidation();
}

void SAssetValidationPreview::RunValidation()
{
	CollectValidationIssues();
	UpdateStatistics();

	// 刷新列表
	if (FixableListView.IsValid())
		FixableListView->RequestListRefresh();
	if (ExportableListView.IsValid())
		ExportableListView->RequestListRefresh();
}

void SAssetValidationPreview::CollectValidationIssues()
{
	FixableIssues.Empty();
	ExportableIssues.Empty();

	// 获取AssetRegistry
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	// 查找指定路径下的所有资产
	TArray<FAssetData> AllAssets;
	AssetRegistry.GetAssetsByPath(FName(*ValidationPath), AllAssets, true);

	for (const FAssetData& AssetData : AllAssets)
	{
		if (AssetTypeFilter == TEXT("All") || AssetTypeFilter == TEXT("Texture"))
		{
			if (AssetData.AssetClassPath == UTexture2D::StaticClass()->GetClassPathName())
			{
				UTexture2D* Texture = Cast<UTexture2D>(AssetData.GetAsset());
				if (Texture)
				{
					ProcessTexture(Texture, AssetData.PackageName.ToString());
				}
			}
		}

		if (AssetTypeFilter == TEXT("All") || AssetTypeFilter == TEXT("StaticMesh"))
		{
			if (AssetData.AssetClassPath == UStaticMesh::StaticClass()->GetClassPathName())
			{
				UStaticMesh* StaticMesh = Cast<UStaticMesh>(AssetData.GetAsset());
				if (StaticMesh)
				{
					ProcessStaticMesh(StaticMesh, AssetData.PackageName.ToString());
				}
			}
		}
	}
}

void SAssetValidationPreview::ProcessTexture(UTexture2D* Texture, const FString& AssetPath)
{
	const UTextureValidationSettings* Settings = GetDefault<UTextureValidationSettings>();
	if (!Settings) return;

	// 检查TextureStreaming - 可直接修复
	if (Settings->bEnableTextureStreamingCheck)
	{
		bool bStreamingExcluded = Settings->IsTextureGroupExcludedFromStreaming(Texture->LODGroup);
		if (!bStreamingExcluded && !UTextureValidationLibrary::IsTextureStreamingEnabled(Texture))
		{
			auto Issue = MakeShared<FAssetIssueItem>();
			Issue->Asset = Texture;
			Issue->AssetPath = AssetPath;
			Issue->AssetType = TEXT("Texture");
			Issue->IssueType = TEXT("TextureStreaming");
			Issue->CurrentValue = TEXT("关闭");
			Issue->RecommendedValue = TEXT("开启");
			Issue->bCanAutoFix = true;
			Issue->Priority = Settings->bTextureStreamingAsError ? TEXT("High") : TEXT("Medium");
			Issue->Description = TEXT("纹理流送未开启");
			Issue->FixFunction = CreateTextureStreamingFix(Texture);

			FixableIssues.Add(Issue);
		}
	}

	// 检查2的幂次 - 需要手动处理
	if (Settings->bEnablePowerOfTwoCheck)
	{
		bool bPowerOfTwoExcluded = Settings->IsTextureGroupExcludedFromPowerOfTwo(Texture->LODGroup) ||
									   Settings->IsAssetPathInPowerOfTwoWhitelist(AssetPath);
		if (!bPowerOfTwoExcluded && !UTextureValidationLibrary::IsPowerOfTwo(Texture))
		{
			auto Issue = MakeShared<FAssetIssueItem>();
			Issue->Asset = Texture;
			Issue->AssetPath = AssetPath;
			Issue->AssetType = TEXT("Texture");
			Issue->IssueType = TEXT("PowerOfTwo");
			Issue->CurrentValue = FString::Printf(TEXT("%dx%d"), Texture->GetSizeX(), Texture->GetSizeY());

			int32 NewWidth = FMath::RoundUpToPowerOfTwo(Texture->GetSizeX());
			int32 NewHeight = FMath::RoundUpToPowerOfTwo(Texture->GetSizeY());
			Issue->RecommendedValue = FString::Printf(TEXT("%dx%d"), NewWidth, NewHeight);

			Issue->bCanAutoFix = false;
			Issue->Priority = Settings->bPowerOfTwoAsError ? TEXT("High") : TEXT("Medium");
			Issue->Description = TEXT("纹理尺寸不是2的幂次，需要重新导入");

			ExportableIssues.Add(Issue);
		}
	}

	// 检查纹理尺寸 - 需要手动处理
	if (Settings->bEnableTextureSizeCheck)
	{
		if (Texture->GetSizeX() > Settings->MaxTextureWidth || Texture->GetSizeY() > Settings->MaxTextureHeight)
		{
			auto Issue = MakeShared<FAssetIssueItem>();
			Issue->Asset = Texture;
			Issue->AssetPath = AssetPath;
			Issue->AssetType = TEXT("Texture");
			Issue->IssueType = TEXT("TextureSize");
			Issue->CurrentValue = FString::Printf(TEXT("%dx%d"), Texture->GetSizeX(), Texture->GetSizeY());
			Issue->RecommendedValue = FString::Printf(TEXT("%dx%d"), Settings->MaxTextureWidth, Settings->MaxTextureHeight);
			Issue->bCanAutoFix = false;
			Issue->Priority = Settings->bTextureSizeAsError ? TEXT("High") : TEXT("Medium");
			Issue->Description = TEXT("纹理尺寸超过限制");

			ExportableIssues.Add(Issue);
		}
	}
}

void SAssetValidationPreview::ProcessStaticMesh(UStaticMesh* StaticMesh, const FString& AssetPath)
{
	// 使用统一的验证函数，避免重复读取INI和验证逻辑
	FString Status, Message, Category;
	int32 TriangleCount, MaxTriangles;
	bool bNaniteEnabled, bNaniteRequired;

	bool bAllPass = UValidationReportGenerator::ValidateSingleStaticMesh(StaticMesh, AssetPath,
		Status, Message, Category, TriangleCount, MaxTriangles, bNaniteEnabled, bNaniteRequired);

	// 根据验证结果创建Issue项
	if (!bAllPass)
	{
		// 如果有面数问题，创建面数Issue
		if (TriangleCount > MaxTriangles)
		{
			auto Issue = MakeShared<FAssetIssueItem>();
			Issue->Asset = StaticMesh;
			Issue->AssetPath = AssetPath;
			Issue->AssetType = TEXT("StaticMesh");
			Issue->IssueType = TEXT("TriangleCount");
			Issue->CurrentValue = FString::Printf(TEXT("%d"), TriangleCount);
			Issue->RecommendedValue = FString::Printf(TEXT("%d"), MaxTriangles);
			Issue->bCanAutoFix = false;
			Issue->Priority = Status == TEXT("Error") ? TEXT("High") : TEXT("Medium");
			Issue->Description = FString::Printf(TEXT("面数超过%s限制 (%d > %d)"), *Category, TriangleCount, MaxTriangles);

			ExportableIssues.Add(Issue);
		}

		// 如果有Nanite问题，创建Nanite Issue
		if (bNaniteRequired && !bNaniteEnabled)
		{
			auto Issue = MakeShared<FAssetIssueItem>();
			Issue->Asset = StaticMesh;
			Issue->AssetPath = AssetPath;
			Issue->AssetType = TEXT("StaticMesh");
			Issue->IssueType = TEXT("Nanite");
			Issue->CurrentValue = TEXT("关闭");
			Issue->RecommendedValue = TEXT("开启");
			Issue->bCanAutoFix = true;
			Issue->Priority = Status == TEXT("Error") ? TEXT("High") : TEXT("Medium");
			Issue->Description = TEXT("静态网格必须开启Nanite");
			Issue->FixFunction = CreateNaniteFix(StaticMesh);

			FixableIssues.Add(Issue);
		}
	}
}

TFunction<bool()> SAssetValidationPreview::CreateTextureStreamingFix(UTexture2D* Texture)
{
	return [Texture]() -> bool
	{
		if (Texture && IsValid(Texture))
		{
			Texture->NeverStream = false;
			Texture->MarkPackageDirty();
			return true;
		}
		return false;
	};
}

TFunction<bool()> SAssetValidationPreview::CreateNaniteFix(UStaticMesh* StaticMesh)
{
	return [StaticMesh]() -> bool
	{
		if (StaticMesh && IsValid(StaticMesh))
		{
			StaticMesh->NaniteSettings.bEnabled = true;
			StaticMesh->MarkPackageDirty();
			return true;
		}
		return false;
	};
}

TSharedRef<ITableRow> SAssetValidationPreview::OnGenerateFixableRow(TSharedPtr<FAssetIssueItem> InItem, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(SFixableAssetRow, OwnerTable)
		.Item(InItem);
}

TSharedRef<ITableRow> SAssetValidationPreview::OnGenerateExportableRow(TSharedPtr<FAssetIssueItem> InItem, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(SExportableAssetRow, OwnerTable)
		.Item(InItem);
}

void SAssetValidationPreview::UpdateStatistics()
{
	if (FixableCountText.IsValid())
	{
		FixableCountText->SetText(FText::FromString(FString::Printf(TEXT("数量: %d"), FixableIssues.Num())));
	}

	if (ExportableCountText.IsValid())
	{
		ExportableCountText->SetText(FText::FromString(FString::Printf(TEXT("数量: %d"), ExportableIssues.Num())));
	}
}

FReply SAssetValidationPreview::OnApplyAndExportClicked()
{
	// 应用选中的修复
	ApplySelectedFixes();

	// 导出CSV
	if (ExportableIssues.Num() > 0)
	{
		ExportIssuesToCSV();
	}

	// 关闭窗口
	TSharedPtr<SWindow> ParentWindow = FSlateApplication::Get().FindWidgetWindow(AsShared());
	if (ParentWindow.IsValid())
	{
		ParentWindow->RequestDestroyWindow();
	}

	return FReply::Handled();
}

FReply SAssetValidationPreview::OnCancelClicked()
{
	// 关闭窗口
	TSharedPtr<SWindow> ParentWindow = FSlateApplication::Get().FindWidgetWindow(AsShared());
	if (ParentWindow.IsValid())
	{
		ParentWindow->RequestDestroyWindow();
	}

	return FReply::Handled();
}

void SAssetValidationPreview::ApplySelectedFixes()
{
	int32 FixedCount = 0;

	for (const auto& Issue : FixableIssues)
	{
		if (Issue->bSelected && Issue->FixFunction)
		{
			if (Issue->FixFunction())
			{
				FixedCount++;
			}
		}
	}

	// 显示结果
	if (FixedCount > 0)
	{
		FText NotificationText = FText::FromString(FString::Printf(TEXT("成功修复 %d 个问题"), FixedCount));
		FNotificationInfo NotificationInfo(NotificationText);
		NotificationInfo.ExpireDuration = 3.0f;
		FSlateNotificationManager::Get().AddNotification(NotificationInfo);
	}
}

void SAssetValidationPreview::ExportIssuesToCSV()
{
	// 构建CSV内容
	FString CSVContent = TEXT("AssetType,AssetPath,ErrorType,CurrentValue,RecommendedValue,CanAutoFix,Priority,Description\n");

	for (const auto& Issue : ExportableIssues)
	{
		FString Line = FString::Printf(TEXT("%s,%s,%s,%s,%s,%s,%s,%s\n"),
			*Issue->AssetType,
			*Issue->AssetPath,
			*Issue->IssueType,
			*Issue->CurrentValue,
			*Issue->RecommendedValue,
			Issue->bCanAutoFix ? TEXT("Yes") : TEXT("No"),
			*Issue->Priority,
			*Issue->Description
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
	FString FileName = FString::Printf(TEXT("AssetValidation_%s_%s.csv"),
		*AssetTypeFilter, *Now.ToString(TEXT("%Y%m%d_%H%M%S")));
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

TArray<TSharedPtr<FAssetIssueItem>> SAssetValidationPreview::GetSelectedFixableItems() const
{
	TArray<TSharedPtr<FAssetIssueItem>> SelectedItems;
	for (const auto& Item : FixableIssues)
	{
		if (Item->bSelected)
		{
			SelectedItems.Add(Item);
		}
	}
	return SelectedItems;
}

TArray<TSharedPtr<FAssetIssueItem>> SAssetValidationPreview::GetExportableIssues() const
{
	return ExportableIssues;
}

#undef LOCTEXT_NAMESPACE