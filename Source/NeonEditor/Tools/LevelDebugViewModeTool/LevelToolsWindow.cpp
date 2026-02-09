#include "LevelToolsWindow.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Views/STableRow.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/AppStyle.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Editor.h"
#include "Editor/EditorEngine.h"
#include "LevelEditorViewport.h"
#include "EditorViewportClient.h"
#include "LevelEditor.h" 
#include "Modules/ModuleManager.h"
#include "ViewportTabContent.h" 
#include "NavigationDetection.h"
#include "SlateUtil.h"
#include "Widgets/Layout/SWidgetSwitcher.h"

static FAutoConsoleCommand ShowRecastNavMeshWindowCommand(
	TEXT("r.LevelTools.LevelToolsWindow"),
	TEXT("Show Level Tools Window."),
	FConsoleCommandDelegate::CreateStatic(&SLevelToolsWindow::ShowWindow)
);

namespace LevelToolsWindowInternal
{
// just enable it, if needed
// no need to turn off
static void EnableNavigationShowFlag(const bool bEnable)
{
	if (bEnable && GEditor)
	{
		if (FEditorViewportClient* Client = static_cast<FEditorViewportClient*>(GEditor->GetActiveViewport()->GetClient()))
		{
			if (!Client->EngineShowFlags.GetSingleFlag(FEngineShowFlags::EShowFlag::SF_Navigation))
			{
				Client->HandleToggleShowFlag(FEngineShowFlags::EShowFlag::SF_Navigation);
			}
		}
	}
}

}

void SLevelToolsWindow::Construct(const FArguments& InArgs)
{
	CurrentMode = ENavMeshMode::NavigationDetection;

	SubTabs = TArray<LevelToolsWindowInternal::FSubTabInfo>
	{
		{TEXT("导航检测"), ENavMeshMode::NavigationDetection, &SLevelToolsWindow::CreateNavigationDetectionPanel, &SLevelToolsWindow::NavigationDetectionPanel, VMI_Lit, true},
		{TEXT("碰撞检测"), ENavMeshMode::CollisionDetection, &SLevelToolsWindow::CreateCollisionDetectionPanel, &SLevelToolsWindow::CollisionDetectionPanel, VMI_CollisionDetection, true},
		{TEXT("碰撞绘制"), ENavMeshMode::CollisionDrawing, &SLevelToolsWindow::CreateCollisionDrawingPanel, &SLevelToolsWindow::CollisionDrawingPanel, VMI_CollisionDrawing, true},
		{TEXT("显示地面"), ENavMeshMode::ShowGround, &SLevelToolsWindow::CreateShowGroundPanel, &SLevelToolsWindow::ShowGroundPanel, VMI_ShowGround, true},
		{TEXT("地形检测"), ENavMeshMode::TerrainDetection, &SLevelToolsWindow::CreateTerrainDetectionPanel, &SLevelToolsWindow::TerrainDetectionPanel, VMI_TerrainDetection, true},
	};

	SAssignNew(HeaderButtons, SHorizontalBox);
	SAssignNew(SwitcherRoot, SWidgetSwitcher);

	for (auto& SubTab : SubTabs)
	{
		this->*SubTab.WidgetPtr = (this->*SubTab.Builder)();
		auto Mode = SubTab.Mode;
		HeaderButtons->AddSlot()
			.Padding(2)
			.FillWidth(0.18f)
			[
				SNew(SButton)
					.Text(FText::AsCultureInvariant(SubTab.Title))
					.VAlign(VAlign_Center)
					.OnClicked(this, &SLevelToolsWindow::OnModeButtonClicked, Mode)
					.ButtonColorAndOpacity_Lambda([this, Mode]()->FSlateColor
					{
						return GetSwitcherButtonColor(SwitcherRoot, Mode);
					})
			];

		SwitcherRoot->AddSlot()
		[
			(this->*SubTab.WidgetPtr).ToSharedRef()
		];
	}
	ButtonsAddNaniteButton(HeaderButtons);
	ButtonsAddTopmostButton(HeaderButtons);
	
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.Padding(5)
		.AutoHeight()
		[
			HeaderButtons.ToSharedRef()
		] 

		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNew(SBorder)
			.Padding(5)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			[
				SwitcherRoot.ToSharedRef()
			]
		]
	];

	// UpdateModeUI();
	if (CurrentMode == ENavMeshMode::NavigationDetection)
	{
		RefreshNavMeshList();
	}
}

void ToggleCollisionDetectionMode(EViewModeIndex DesiredMode)
{
	if (GEditor && GEditor->GetActiveViewport())
	{
		FEditorViewportClient* Client = (FEditorViewportClient*)GEditor->GetActiveViewport()->GetClient();
		if (Client)
		{
			Client->SetViewMode(DesiredMode);
		}
	}
}

FText SLevelToolsWindow::GetDetectionStatusText() const
{
	return FText::AsCultureInvariant(TEXT("上次构建时间" + UNavigationDetection::GetCurrentLocalTime().ToString()));
}

void SLevelToolsWindow::EnableTopmostWindow(bool IsToTopMostWindow) const
{
	if (!this->ParentWindow.IsValid())
	{
		return;
	}
	if (ParentWindow->IsTopmostWindow() == IsToTopMostWindow)
	{
		return;
	}
	SlateUtil::FAccessWindow::SetIsTopmostWindow(*ParentWindow, IsToTopMostWindow);
}

void SLevelToolsWindow::ButtonsAddNaniteButton(TSharedPtr<SHorizontalBox>& Buttons)
{
	Buttons->AddSlot()
	.Padding(5)
	.FillWidth(0.1f)
	[
		SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SCheckBox)
					.IsChecked(ECheckBoxState::Checked)
					.OnCheckStateChanged_Lambda([this](ECheckBoxState NewState)
						{
							if (NewState == ECheckBoxState::Checked)
							{
								ExecuteConsoleCommand("r.Nanite 1");
							}
							else if (NewState == ECheckBoxState::Unchecked)
							{
								ExecuteConsoleCommand("r.Nanite 0");
							}
						})
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(5)
			[
				SNew(STextBlock)
					.Text(FText::AsCultureInvariant(TEXT("启用Nanite")))
			]
	];
}

void SLevelToolsWindow::ButtonsAddTopmostButton(TSharedPtr<SHorizontalBox>& Buttons) const
{
	Buttons->AddSlot()
	.Padding(5)
	.AutoWidth()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SCheckBox)
			.ToolTipText(FText::FromString(TEXT("窗口置顶")))
			.IsChecked_Lambda([this]()->ECheckBoxState
			{
				if (!this->ParentWindow.IsValid())
				{
					return ECheckBoxState::Checked;
				}
									
				return this->ParentWindow->IsTopmostWindow() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([this](ECheckBoxState State)->void
			{
				EnableTopmostWindow(State == ECheckBoxState::Checked);
			})
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(5)
		[
			SNew(STextBlock)
			.Text(FText::AsCultureInvariant(TEXT("窗口置顶")))
		]
	];
}

void SLevelToolsWindow::ShowWindow()
{
	TSharedPtr<SWindow> NewWindow = SNew(SWindow)
		.Title(FText::AsCultureInvariant(TEXT("关卡工具窗口")))
		.ClientSize(FVector2D(1000, 600))
		.SizingRule(ESizingRule::UserSized)
		.IsTopmostWindow(true)
		.AutoCenter(EAutoCenter::PrimaryWorkArea);

	const auto ToolWindow = SNew(SLevelToolsWindow);
	NewWindow->SetContent(ToolWindow);
	ToolWindow->SetParentWindow(NewWindow);

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().AddWindow(NewWindow.ToSharedRef());
	}
}

FReply SLevelToolsWindow::OnModeButtonClicked(ENavMeshMode NewMode) const
{
	const auto TabIndex = static_cast<int>(NewMode);
	SwitcherRoot->SetActiveWidgetIndex(TabIndex);
	if (SubTabs[TabIndex].bToggleViewMode)
	{
		ToggleCollisionDetectionMode(SubTabs[TabIndex].ViewMode);
	}
	return FReply::Handled();
}

void SLevelToolsWindow::RefreshNavMeshList()
{
	NavMeshDataSource.Empty();

	UWorld* CurrentWorld = nullptr;
	if (GEditor)
	{
		const FWorldContext& WorldContext = GEditor->GetEditorWorldContext();
		CurrentWorld = WorldContext.World();
	}

	if (!CurrentWorld)
	{
		UE_LOG(LogTemp, Warning, TEXT("No active editor world found!"));
		return;
	}

	TArray<AActor*> FoundNavMeshActors;
	UGameplayStatics::GetAllActorsOfClass(CurrentWorld, ARecastNavMesh::StaticClass(), FoundNavMeshActors);

	int NavEnabledCount = 0;

	for (AActor* Actor : FoundNavMeshActors)
	{
		if (ARecastNavMesh* NavMesh = Cast<ARecastNavMesh>(Actor))
		{
			NavMeshDataSource.Add(MakeShareable(new FRecastNavMeshData(NavMesh)));
			if (NavMesh->IsDrawingEnabled())
			{
				NavEnabledCount++;
			}
		}
	}
	LevelToolsWindowInternal::EnableNavigationShowFlag(NavEnabledCount != 0);

	if (NavMeshListView.IsValid())
	{
		NavMeshListView->RequestListRefresh();
	}
}

TSharedRef<ITableRow> SLevelToolsWindow::OnGenerateNavMeshRow(
	TSharedPtr<FRecastNavMeshData> InData,
	const TSharedRef<STableViewBase>& OwnerTable
)
{
	return SNew(STableRow<TSharedPtr<FRecastNavMeshData>>, OwnerTable)
		[
			SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(0.2f)
				.Padding(5)
				[
					SNew(SCheckBox)
						.IsChecked(this, &SLevelToolsWindow::IsDrawingEnabled, InData)
						.OnCheckStateChanged_Lambda([this, InData](ECheckBoxState NewState)
							{
								ToggleDrawingEnabled(InData, NewState == ECheckBoxState::Checked);
							})
				]
			+ SHorizontalBox::Slot()
				.FillWidth(0.3f)
				.Padding(5)
				[
					SNew(STextBlock)
						.Text(FText::FromString(InData->NavMeshName))
						.ToolTipText(FText::FromString(InData->NavMeshPath))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(0.5f)
				.Padding(5)
				[
					SNew(STextBlock)
						.Text(FText::FromString(InData->NavMeshPath))
						.AutoWrapText(true)
				]
		];
}

void SLevelToolsWindow::ToggleDrawingEnabled(TSharedPtr<FRecastNavMeshData> InData, bool bEnable)
{
	if (InData.IsValid() && InData->NavMeshPtr)
	{
		InData->bEnableDrawing = bEnable;
		InData->NavMeshPtr->SetNavRenderingEnabled(bEnable);

		if (InData->NavMeshPtr->GetOuter())
		{
			(void)InData->NavMeshPtr->GetOuter()->MarkPackageDirty();
		}

		if (GEditor)
		{
			GEditor->RedrawAllViewports();

			LevelToolsWindowInternal::EnableNavigationShowFlag(bEnable);
		}
	}
}

ECheckBoxState SLevelToolsWindow::IsDrawingEnabled(TSharedPtr<FRecastNavMeshData> InData) const
{
	return (InData.IsValid() && InData->bEnableDrawing) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

TSharedRef<SWidget> SLevelToolsWindow::CreateNavigationDetectionPanel()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.2f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("构建导航")))
						.OnClicked_Lambda([this]()
							{
								EnableTopmostWindow(false);
								ExecuteConsoleCommand("r.LevelTools.BuildPath");
								return FReply::Handled();
							})
				]

			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.2f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("清理导航")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.ClearPath");
								return FReply::Handled();
							})
				]

			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.2f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("刷新列表")))
						.OnClicked_Lambda([this]()
							{
								RefreshNavMeshList();
								return FReply::Handled();
							})
				]

			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						[
							SNew(SCheckBox)
								.IsChecked(ECheckBoxState::Checked)
								.OnCheckStateChanged_Lambda([this](ECheckBoxState NewState)
									{
										if (NewState == ECheckBoxState::Checked)
										{
											ExecuteConsoleCommand("r.LevelTools.EnableNavigationAutoUpdate");
										}
										else if (NewState == ECheckBoxState::Unchecked)
										{
											ExecuteConsoleCommand("r.LevelTools.DisableNavigationAutoUpdate");
										}
									})
						]
					+ SHorizontalBox::Slot()
						.AutoWidth()
						.Padding(5)
						[
							SNew(STextBlock)
								.Text(FText::AsCultureInvariant(TEXT("自动构建导航")))
						]
				]

			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(STextBlock)
						.Text(this, &SLevelToolsWindow::GetDetectionStatusText)
						.ColorAndOpacity(FLinearColor::Green)
				]

		]
	
	+ SVerticalBox::Slot()
		.Padding(10, 0, 10, 10)
		.FillHeight(1.0f)
		[
			SAssignNew(NavMeshListView, SListView<TSharedPtr<FRecastNavMeshData>>)
				.ItemHeight(30)
				.ListItemsSource(&NavMeshDataSource)
				.OnGenerateRow(this, &SLevelToolsWindow::OnGenerateNavMeshRow)
				.HeaderRow
				(
					SNew(SHeaderRow)
					+ SHeaderRow::Column("EnableDrawing")
					.DefaultLabel(FText::AsCultureInvariant(TEXT("启用绘制")))
					.FillWidth(0.2f)
					+ SHeaderRow::Column("NavMeshName")
					.DefaultLabel(FText::AsCultureInvariant(TEXT("名称")))
					.FillWidth(0.3f)
					+ SHeaderRow::Column("NavMeshPath")
					.DefaultLabel(FText::AsCultureInvariant(TEXT("路径")))
					.FillWidth(0.5f)
				)
		];
}

TSharedRef<SWidget> SLevelToolsWindow::CreateCollisionDetectionPanel()
{

	TSharedPtr<SEditableTextBox> HeightThresholdATextBox;
	TSharedPtr<SEditableTextBox> HeightThresholdBTextBox;

	return SNew(SVerticalBox)
	+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("检测模式1")))
				.ColorAndOpacity(FLinearColor::Green)
		]
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("该模式下物体高度不符合碰撞预设的会被高亮显示")))
				.ColorAndOpacity(FLinearColor::Green)
		]
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("MiniItem：高度低于左阈值，不符合的显示为蓝色")))
				.ColorAndOpacity(FLinearColor::Green)
		]
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("CommonItem：高度在左右阈值之间，不符合的显示为绿色")))
				.ColorAndOpacity(FLinearColor::Green)
		]
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("HugeItem：高度高于右阈值，不符合的显示为橙色")))
				.ColorAndOpacity(FLinearColor::Green)
		]
		+ SVerticalBox::Slot()
		.Padding(10, 0, 10, 10)
		.AutoHeight()
		[
			SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("显示高度不符合碰撞预设值的物体")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.CollisionDetectionMode 3");
								return FReply::Handled();
							})
				]
			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("刷新物体高度")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.TraceDown");
								return FReply::Handled();
							})
				]
			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("高度小于阈值但没设MiniItem")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.CollisionDetectionMode 4");
								return FReply::Handled();
							})
				]
				+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("高度在阈值内但没设CommonItem")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.CollisionDetectionMode 5");
								return FReply::Handled();
							})
				]
				+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("高度高于阈值但没设HugeItem")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.CollisionDetectionMode 6");
								return FReply::Handled();
							})
				]
		]

	+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("高度阈值参数")))

		]

	+ SVerticalBox::Slot()
		.Padding(10, 0, 10, 5)
		.AutoHeight()
		[
			SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(0.4f)
				.Padding(5)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
						.Text(FText::AsCultureInvariant(TEXT("Mini物体与Common物体之间的高度阈值:")))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(0.4f)
				.Padding(5)
				[
					SAssignNew(HeightThresholdATextBox, SEditableTextBox)
						.HintText(FText::FromString("Default: 15.0"))
						.Text(FText::FromString("15.0"))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(0.2f)
				.Padding(5)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("应用")))
						.OnClicked_Lambda([this, HeightThresholdATextBox]()
							{
								if (HeightThresholdATextBox.IsValid())
								{
									FString Value = HeightThresholdATextBox->GetText().ToString();
									ExecuteConsoleCommand("r.LevelTools.HeightThresholdA " + Value);
								}
								return FReply::Handled();
							})
				]
		]

	+ SVerticalBox::Slot()
		.Padding(10, 0, 10, 10)
		.AutoHeight()
		[
			SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(0.4f)
				.Padding(5)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock) 
						.Text(FText::AsCultureInvariant(TEXT("Common物体与Huge物体之间的高度阈值:")))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(0.4f)
				.Padding(5)
				[
					SAssignNew(HeightThresholdBTextBox, SEditableTextBox)
						.HintText(FText::FromString("Default: 500.0"))
						.Text(FText::FromString("500.0"))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(0.2f)
				.Padding(5)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("应用")))
						.OnClicked_Lambda([this, HeightThresholdBTextBox]()
							{
								if (HeightThresholdBTextBox.IsValid())
								{
									FString Value = HeightThresholdBTextBox->GetText().ToString();
									ExecuteConsoleCommand("r.LevelTools.HeightThresholdB " + Value);
								}
								return FReply::Handled();
							})
				]
		]
	+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("检测模式2")))
				.ColorAndOpacity(FLinearColor::Green)

		]
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("该功能高亮StaticMesh中碰撞复杂度一项为使用复杂碰撞用作简单碰撞的物体，其余物体为灰白色")))
				.ColorAndOpacity(FLinearColor::Green)
		]
		+ SVerticalBox::Slot()
		.Padding(10, 0, 10, 10)
		.AutoHeight()
		[
			SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.4f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("显示使用复杂碰撞用作简单碰撞的物体")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.CollisionDetectionMode 2");
								return FReply::Handled();
							})
				]
		];
}

TSharedRef<SWidget> SLevelToolsWindow::CreateCollisionDrawingPanel()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("该功能显示高亮场景中能阻挡特定碰撞通道的物体，其余物体被渲染为灰白。")))
				.ColorAndOpacity(FLinearColor::Green)

		]
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("碰撞通道选择")))

		]
		+ SVerticalBox::Slot()
		.Padding(10, 0, 10, 10)
		.AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("玩家")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.CollisionDrawingChannel 1");
								return FReply::Handled();
							})
				]
			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("敌人")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.CollisionDrawingChannel 2");
								return FReply::Handled();
							})
				]
			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.4f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("巨型敌人")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.CollisionDrawingChannel 3");
								return FReply::Handled();
							})
				]
		];
}

TSharedRef<SWidget> SLevelToolsWindow::CreateShowGroundPanel()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("该功能高亮碰撞预设为Ground的物体，其余物体被渲染为灰白色。")))
				.ColorAndOpacity(FLinearColor::Green)
		];
}

TSharedRef<SWidget> SLevelToolsWindow::CreateTerrainDetectionPanel()
{
	TSharedPtr<SEditableTextBox> HeightThresholdCTextBox;
	TSharedPtr<SEditableTextBox> HeightThresholdDTextBox;

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("高度落在区间内的物体会显示为橙色")))
				.ColorAndOpacity(FLinearColor::Green)
		]
		+ SVerticalBox::Slot()
		.Padding(10)
		.AutoHeight()
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(TEXT("高度边界参数")))
		]
		+ SVerticalBox::Slot()
		.Padding(10, 0, 10, 10)
		.AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
				.Padding(5)
				.FillWidth(0.3f)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("刷新物体高度")))
						.OnClicked_Lambda([this]()
							{
								ExecuteConsoleCommand("r.LevelTools.TraceDown");
								return FReply::Handled();
							})
				]
		]

		+ SVerticalBox::Slot()
		.Padding(10, 0, 10, 5)
		.AutoHeight()
		[
			SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(0.4f)
				.Padding(5)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
						.Text(FText::AsCultureInvariant(TEXT("物体高度检测左边界:")))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(0.4f)
				.Padding(5)
				[
					SAssignNew(HeightThresholdCTextBox, SEditableTextBox)
						.HintText(FText::FromString("Default: 200.0"))
						.Text(FText::FromString("200.0"))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(0.2f)
				.Padding(5)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("应用")))
						.OnClicked_Lambda([this, HeightThresholdCTextBox]()
							{
								if (HeightThresholdCTextBox.IsValid())
								{
									FString Value = HeightThresholdCTextBox->GetText().ToString();
									ExecuteConsoleCommand("r.LevelTools.HeightThresholdC " + Value);
								}
								return FReply::Handled();
							})
				]
		]

	+ SVerticalBox::Slot()
		.Padding(10, 0, 10, 10)
		.AutoHeight()
		[
			SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(0.4f)
				.Padding(5)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
						.Text(FText::AsCultureInvariant(TEXT("物体高度检测右边界:")))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(0.4f)
				.Padding(5)
				[
					SAssignNew(HeightThresholdDTextBox, SEditableTextBox)
						.HintText(FText::FromString("Default: 250.0"))
						.Text(FText::FromString("250.0"))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(0.2f)
				.Padding(5)
				[
					SNew(SButton)
						.Text(FText::AsCultureInvariant(TEXT("应用")))
						.OnClicked_Lambda([this, HeightThresholdDTextBox]()
							{
								if (HeightThresholdDTextBox.IsValid())
								{
									FString Value = HeightThresholdDTextBox->GetText().ToString();
									ExecuteConsoleCommand("r.LevelTools.HeightThresholdD " + Value);
								}
								return FReply::Handled();
							})
				]
		];
}

void SLevelToolsWindow::ExecuteConsoleCommand(const FString& Command)
{
	if (Command.IsEmpty())
		return;

	UWorld* World = nullptr;
	if (GEditor)
	{
		const FWorldContext& WorldContext = GEditor->GetEditorWorldContext();
		World = WorldContext.World();
	}

	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("No valid world context for console command: %s"), *Command);
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	if (PlayerController)
	{
		PlayerController->ConsoleCommand(Command, false);
		UE_LOG(LogTemp, Log, TEXT("Executed command via PlayerController: %s"), *Command);
		return;
	}

	UKismetSystemLibrary::ExecuteConsoleCommand(World, *Command);
	UE_LOG(LogTemp, Log, TEXT("Executed command via UKismetSystemLibrary: %s"), *Command);

	//IConsoleManager::Get().ProcessUserConsoleInput(*Command, *GLog, nullptr);
	//UE_LOG(LogTemp, Log, TEXT("Executed command via IConsoleManager: %s"), *Command);
}

FSlateColor SLevelToolsWindow::GetSwitcherButtonColor(const TSharedPtr<SWidgetSwitcher>& Switcher, ENavMeshMode Mode)
{
	static FSlateColor SwitcherColors[2] = {
		FSlateColor::UseForeground(),
		USlateThemeManager::Get().GetColor(EStyleColor::AccentBlue),
	};
	const auto Index = Switcher->GetActiveWidgetIndex() == static_cast<int>(Mode) ? 1 : 0;
	return SwitcherColors[Index];
}
