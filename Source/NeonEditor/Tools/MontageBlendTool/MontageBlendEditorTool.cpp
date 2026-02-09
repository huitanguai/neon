#include "MontageBlendEditorTool.h"

#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Text/STextBlock.h"

#include "MontageBlendEditorViewport.h"
#include "MontageBlendEditorViewportClient.h"

#include "ISequencerWidgetsModule.h"
#include "SimpleMontageTimeSliderController.h"
#include "Modules/ModuleManager.h"

#include "DragAndDrop/AssetDragDropOp.h"
#include "Animation/AnimMontage.h"
#include "Widgets/Input/SSpinBox.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "Widgets/Docking/SDockTab.h"

#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"

#include "Animation/AnimMontage.h"
#include "Animation/SkeletalMeshActor.h"
#include "Engine/SkeletalMesh.h"
#include "Widgets/Input/SComboBox.h"

#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SComboBox.h"
// MontageBlendEditorTool.cpp

#include "MontageBlendEditorTool.h"

#include "MontageBlendEditorViewportClient.h"
#include "SimpleMontageTimeSliderController.h"

#include "Modules/ModuleManager.h"
#include "ISequencerWidgetsModule.h"

#include "DragAndDrop/AssetDragDropOp.h"
#include "AssetRegistry/AssetData.h"
#include "Animation/AnimMontage.h"

#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Styling/AppStyle.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "Editor/PropertyEditor/Public/PropertyCustomizationHelpers.h"

void SMontageBlendEditorTool::Construct(const FArguments& InArgs)
{
	UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Construct begin"));

	// 视口
	SAssignNew(EditorViewport, SMontageBlendEditorViewport);
	WeakViewportClient = EditorViewport->EditorViewportClient;
	
	BlendModeOptions.Add(MakeShared<FString>("Blend"));
	BlendModeOptions.Add(MakeShared<FString>("Inertialization"));
	// 初始长度：从当前预览蒙太奇拿
	if (auto VC = WeakViewportClient.Pin())
	{
		const float Len = VC->GetPreviewMontageLength();
		if (Len > 0.f)
		{
			TotalRangeSeconds = Len;
		}
	}

	// 初始化时间轴（内部会创建 TimeSliderController/TimeSliderWidget）
	InitTimeSlider();

	// 片段轨道面板（点击选中）
	SAssignNew(ClipsPanel, SMontageClipsPanel)
		.Clips(&Clips)
		.ViewStart_Lambda([this]() { return 0.0; })
		.ViewEnd_Lambda([this]() { return TotalRangeSeconds; })
		.CurrentTime_Lambda([this]() { return CurrentTimeSeconds; })
		.OnClipClicked(FOnClipClicked::CreateSP(this, &SMontageBlendEditorTool::OnClipSelected))
		.OnClipsChanged(FOnClipsChanged::CreateSP(this, &SMontageBlendEditorTool::SyncRuntimeClipsToViewport));
	

	// 根布局：Splitter 左编辑区 + 右细节区
	ChildSlot
	[
		SNew(SSplitter)
	
		+ SSplitter::Slot()
		.Value(0.72f)
		[
			BuildLeftPanel()
		]
	
		+ SSplitter::Slot()
		.Value(0.28f)
		[
			BuildDetailsPanel()
		]
	];



	
	UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Construct finished. TotalRangeSeconds=%.3f"), TotalRangeSeconds);
}

TSharedRef<SWidget> SMontageBlendEditorTool::BuildDetailsPanel()
{
    return SAssignNew(DetailsWidget, SBorder)
        .BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
        .Padding(6.f)
        [
            SNew(SScrollBox)
            + SScrollBox::Slot()
            [
                SNew(SVerticalBox)

                // 标题
                + SVerticalBox::Slot()
                .AutoHeight()
                .Padding(2.f)
                [
                    SNew(STextBlock)
                    .Text(FText::FromString(TEXT("Clip Details")))
                    .Font(FAppStyle::GetFontStyle("NormalFontBold"))
                ]

                // 当前选中名字
                + SVerticalBox::Slot()
                .AutoHeight()
                .Padding(2.f)
                [
                    SNew(STextBlock)
                    .Text_Lambda([this]()
                    {
                        return SelectedClip.IsValid() && SelectedClip->Montage.IsValid()
                            ? FText::FromString(SelectedClip->Montage->GetName())
                            : FText::FromString(TEXT("未选中蒙太奇"));
                    })
                    .Font(FAppStyle::GetFontStyle("NormalFontBold"))
                ]

            	// 预览网格体选择部分
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(2.f, 4.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Preview Skeletal Mesh")))
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(2.f, 2.f)
				[
					SNew(SBox)
					.HeightOverride(24.f)
					[
						SNew(SHorizontalBox)
				        
						// 显示当前选择的网格体名称
						+ SHorizontalBox::Slot()
						.FillWidth(1.0f)
						[
							SNew(SEditableTextBox)
							.IsReadOnly(true)
							.Text_Lambda([this]()
							{
								if (auto VC = WeakViewportClient.Pin())
								{
									// 这里需要 ViewportClient 实现 GetPreviewMeshName() 方法
									FString MeshName = TEXT("默认网格体"); // 临时占位符
									return FText::FromString(MeshName);
								}
								return FText::FromString(TEXT("无预览网格体"));
							})
						]
				        
						// 选择按钮
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.Padding(4.f, 0.f, 0.f, 0.f)
						[
							SNew(SButton)
							.Text(FText::FromString(TEXT("选择")))
							.OnClicked_Lambda([this]()
							{
								OpenSkeletalMeshSelector();
								return FReply::Handled();
							})
						]
					]
				]

                // StartTime
                + SVerticalBox::Slot()
                .AutoHeight()
                .Padding(2.f, 4.f)
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("Start Time (sec)")))
                ]

                + SVerticalBox::Slot()
                .AutoHeight()
                .Padding(2.f, 2.f)
                [
                    SAssignNew(StartTimeSpin, SSpinBox<float>)
                    .MinValue(0.f)
                    .MaxValue_Lambda([this]() { return (float)TotalRangeSeconds; })
                    .Value_Lambda([this]()
                    {
                        return SelectedClip.IsValid() ? SelectedClip->StartTime : 0.f;
                    })
                    .OnValueChanged_Lambda([this](float NewVal)
                    {
                        if (!SelectedClip.IsValid())
                            return;

                        SelectedClip->StartTime = FMath::Max(0.f, NewVal);
                        UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Edit StartTime -> %.3f"), SelectedClip->StartTime);

                        RecalculateTotalRange();
                        SyncRuntimeClipsToViewport();

                        if (ClipsPanel.IsValid())
                        {
                            ClipsPanel->Invalidate(EInvalidateWidget::LayoutAndVolatility);
                        }
                    })
                ]

                // Blend In 设置
                + SVerticalBox::Slot()
                .AutoHeight()
                .Padding(2.f, 4.f)
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("Blend In Time")))
                ]

                + SVerticalBox::Slot()
                .AutoHeight()
                .Padding(2.f, 2.f)
                [
                    SNew(SSpinBox<float>)
                    .MinValue(0.f)
                    .MaxValue(10.f)
                    .Value_Lambda([this]()
                    {
                        if (SelectedClip.IsValid() && SelectedClip->Montage.IsValid())
                        {
                            return SelectedClip->Montage->BlendIn.GetBlendTime();
                        }
                        return 0.f;
                    })
                    .OnValueChanged_Lambda([this](float NewVal)
                    {
                        if (!SelectedClip.IsValid() || !SelectedClip->Montage.IsValid())
                            return;

                        UAnimMontage* Montage = SelectedClip->Montage.Get();
                        Montage->BlendIn.SetBlendTime(NewVal);
                        Montage->Modify(); // 标记为脏
                        Montage->MarkPackageDirty();
                        UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Edit BlendIn -> %.3f"), NewVal);
                    })
                ]

                // Blend Out 设置
                + SVerticalBox::Slot()
                .AutoHeight()
                .Padding(2.f, 4.f)
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("Blend Out Time")))
                ]

                + SVerticalBox::Slot()
                .AutoHeight()
                .Padding(2.f, 2.f)
                [
                    SNew(SSpinBox<float>)
                    .MinValue(0.f)
                    .MaxValue(10.f)
                    .Value_Lambda([this]()
                    {
                        if (SelectedClip.IsValid() && SelectedClip->Montage.IsValid())
                        {
                            return SelectedClip->Montage->BlendOut.GetBlendTime();
                        }
                        return 0.f;
                    })
                    .OnValueChanged_Lambda([this](float NewVal)
                    {
                        if (!SelectedClip.IsValid() || !SelectedClip->Montage.IsValid())
                            return;

                        UAnimMontage* Montage = SelectedClip->Montage.Get();
                        Montage->BlendOut.SetBlendTime(NewVal);
                        Montage->Modify(); // 标记为脏
                        Montage->MarkPackageDirty();
                        UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Edit BlendOut -> %.3f"), NewVal);
                    })
                ]

				// Blend Mode 设置
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(2.f, 4.f)
				[
				    SNew(STextBlock).Text(FText::FromString(TEXT("Blend Mode")))
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(2.f, 2.f)
				[
				    SNew(SBox)
				    .HeightOverride(24.f)
				    [
				        SNew(SComboBox<TSharedPtr<FString>>)
				        .OptionsSource(&BlendModeOptions)
				        .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
				        {
				            return SNew(STextBlock).Text(FText::FromString(*Item));
				        })
				        .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Item, ESelectInfo::Type SelectInfo)
				        {
				            if (!SelectedClip.IsValid() || !SelectedClip->Montage.IsValid() || !Item.IsValid())
				                return;

				            UAnimMontage* Montage = SelectedClip->Montage.Get();
				            if (*Item == "Blend")
				            {
				                Montage->BlendModeIn = EMontageBlendMode::Standard;
				                Montage->BlendModeOut = EMontageBlendMode::Standard;
				            }
				            else if (*Item == "Inertialization")
				            {
				                Montage->BlendModeIn = EMontageBlendMode::Inertialization;
				                Montage->BlendModeOut = EMontageBlendMode::Inertialization;
				            }
				            Montage->Modify();
				            Montage->MarkPackageDirty();
				            
				            // 刷新UI
				            if (DetailsWidget.IsValid())
				            {
				                DetailsWidget->Invalidate(EInvalidateWidget::LayoutAndVolatility);
				            }
				        })
				        // .InitiallySelectedItem(this, &SMontageBlendEditorTool::GetInitiallySelectedBlendMode)
				        // [
				        //     SNew(STextBlock)
				        //     .Text_Lambda([this]()
				        //     {
				        //         if (SelectedClip.IsValid() && SelectedClip->Montage.IsValid())
				        //         {
				        //             UAnimMontage* Montage = SelectedClip->Montage.Get();
				        //             return Montage->BlendModeIn == EMontageBlendMode::Inertialization 
				        //                 ? FText::FromString("Inertialization") 
				        //                 : FText::FromString("Blend");
				        //         }
				        //         return FText::FromString("Blend");
				        //     })
				        // ]
				    ]
				]
                // 删除按钮
                + SVerticalBox::Slot()
                .AutoHeight()
                .Padding(2.f, 8.f)
                [
                    SNew(SButton)
                    .HAlign(HAlign_Center)
                    .Text(FText::FromString(TEXT("删除当前片段")))
                    .IsEnabled_Lambda([this]() { return SelectedClip.IsValid(); })
                    .OnClicked_Lambda([this]()
                    {
                        if (!SelectedClip.IsValid())
                            return FReply::Unhandled();

                        UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Remove clip"));

                        Clips.Remove(SelectedClip);
                        SelectedClip.Reset();

                        RecalculateTotalRange();

                        SyncRuntimeClipsToViewport();

                        if (ClipsPanel.IsValid())
                        {
                            ClipsPanel->Invalidate(EInvalidateWidget::LayoutAndVolatility);
                        }

                        if (DetailsWidget.IsValid())
                        {
                            DetailsWidget->Invalidate(EInvalidateWidget::LayoutAndVolatility);
                        }

                        return FReply::Handled();
                    })
                ]
            ]
        ];
}


// 在.cpp文件中实现
TSharedPtr<FString> SMontageBlendEditorTool::GetInitiallySelectedBlendMode() const
{
	if (SelectedClip.IsValid() && SelectedClip->Montage.IsValid())
	{
		UAnimMontage* Montage = SelectedClip->Montage.Get();
		if (Montage->BlendModeIn == EMontageBlendMode::Inertialization)
		{
			return BlendModeOptions[1];
		}
	}
	return BlendModeOptions[0];
}








void SMontageBlendEditorTool::InitTimeSlider()
{
	const double RangeSeconds = (TotalRangeSeconds > 0.0) ? TotalRangeSeconds : 1.0;
	const int32 TotalFrames   = FMath::Max(1, (int32)(RangeSeconds * DisplayRate.AsDecimal()));

	FTimeSliderArgs Args;
	Args.DisplayRate    = DisplayRate;
	Args.TickResolution = DisplayRate;

	Args.ViewRange      = FAnimatedRange(0.0, RangeSeconds);
	Args.ClampRange     = FAnimatedRange(0.0, RangeSeconds);

	Args.PlaybackRange  = TRange<FFrameNumber>(0, TotalFrames);
	Args.TimeBounds     = Args.PlaybackRange;
	Args.SelectionRange = Args.PlaybackRange;
	Args.ScrubPosition  = FFrameTime(FFrameNumber(0));

	Args.OnScrubPositionChanged =
		FOnScrubPositionChanged::CreateLambda(
			[this](FFrameTime InTime, bool bDragging, bool)
			{
				CurrentTimeSeconds = InTime.AsDecimal() / DisplayRate.AsDecimal();

				// ✅ clamp：防止拖到 0 以下/超出范围导致“还在播”
				CurrentTimeSeconds = FMath::Clamp(CurrentTimeSeconds, 0.0, TotalRangeSeconds);

				SetPreviewTimeSeconds(CurrentTimeSeconds);

				if (bDragging)
				{
					bPlaying = false;
				}

				UE_LOG(LogTemp, Verbose,
					TEXT("[MBE_Tool] Scrub: Frame=%.3f Time=%.3f Drag=%d"),
					InTime.AsDecimal(), CurrentTimeSeconds, bDragging ? 1 : 0);
			});

	TimeSliderController = MakeShared<FSimpleMontageTimeSliderController>(Args);

	ISequencerWidgetsModule& SeqWidgets =
		FModuleManager::LoadModuleChecked<ISequencerWidgetsModule>("SequencerWidgets");

	TimeSliderWidget = SeqWidgets.CreateTimeSlider(TimeSliderController.ToSharedRef(), false);

	UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] InitTimeSlider: RangeSeconds=%.3f Frames=%d"), RangeSeconds, TotalFrames);
}

TSharedRef<SWidget> SMontageBlendEditorTool::BuildLeftPanel()
{
	return SNew(SVerticalBox)

	// 顶部提示条
	+ SVerticalBox::Slot()
	.AutoHeight()
	.Padding(4.f)
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		[
			SNew(STextBlock)
			.Text_Lambda([this]()
			{
				return bIsDragOver
					? FText::FromString(TEXT("松开鼠标以添加 AnimMontage 片段"))
					: FText::FromString(TEXT("将 AnimMontage 从内容浏览器拖到本窗口任意位置"));
			})
		]
	]

	// Viewport
	+ SVerticalBox::Slot()
	.FillHeight(0.62f)
	.Padding(4.f)
	[
		EditorViewport.ToSharedRef()
	]

	// Clips 面板
	+ SVerticalBox::Slot()
	.FillHeight(0.2f)
	.Padding(4.f)
	[
		ClipsPanel.IsValid() ? ClipsPanel.ToSharedRef() : SNullWidget::NullWidget
	]

	// Transport（按钮 + slider）
	+ SVerticalBox::Slot()
	.FillHeight(0.05f)
	.Padding(4.f)
	[
		BuildTransportBar()
	];
}

TSharedRef<SWidget> SMontageBlendEditorTool::BuildTransportBar()
{
	return SNew(SHorizontalBox)

	+ SHorizontalBox::Slot()
	.AutoWidth()
	.Padding(2.f)
	[
		SNew(SButton)
		.OnClicked(this, &SMontageBlendEditorTool::OnPlayPauseClicked)
		[
			SNew(STextBlock)
			.Text_Lambda([this]()
			{
				return bPlaying
					? FText::FromString(TEXT("Pause"))
					: FText::FromString(TEXT("Play"));
			})
		]
	]

	+ SHorizontalBox::Slot()
	.FillWidth(1.f)
	.Padding(2.f)
	[
		TimeSliderWidget.IsValid() ? TimeSliderWidget.ToSharedRef() : SNullWidget::NullWidget
	];
}

// TSharedRef<SWidget> SMontageBlendEditorTool::BuildDetailsPanel()
// {
// 	return SAssignNew(DetailsWidget, SBorder)
// 		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
// 		.Padding(6.f)
// 	[
// 		SNew(SVerticalBox)
//
// 		// 标题
// 		+ SVerticalBox::Slot()
// 		.AutoHeight()
// 		.Padding(2.f)
// 		[
// 			SNew(STextBlock)
// 			.Text(FText::FromString(TEXT("Clip Details")))
// 		]
//
// 		// 当前选中名字
// 		+ SVerticalBox::Slot()
// 		.AutoHeight()
// 		.Padding(2.f)
// 		[
// 			SNew(STextBlock)
// 			.Text_Lambda([this]()
// 			{
// 				return SelectedClip.IsValid() && SelectedClip->Montage.IsValid()
// 					? FText::FromString(SelectedClip->Montage->GetName())
// 					: FText::FromString(TEXT("未选中蒙太奇"));
// 			})
// 		]
//
// 		// StartTime
// 		+ SVerticalBox::Slot()
// 		.AutoHeight()
// 		.Padding(2.f)
// 		[
// 			SNew(STextBlock).Text(FText::FromString(TEXT("Start Time (sec)")))
// 		]
//
// 		+ SVerticalBox::Slot()
// 		.AutoHeight()
// 		.Padding(2.f)
// 		[
// 			SAssignNew(StartTimeSpin, SSpinBox<float>)
// 			.MinValue(0.f)
// 			.MaxValue_Lambda([this]() { return (float)TotalRangeSeconds; })
// 			.Value_Lambda([this]()
// 			{
// 				return SelectedClip.IsValid() ? SelectedClip->StartTime : 0.f;
// 			})
// 			.OnValueChanged_Lambda([this](float NewVal)
// 			{
// 				if (!SelectedClip.IsValid())
// 					return;
//
// 				SelectedClip->StartTime = FMath::Max(0.f, NewVal);
// 				UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Edit StartTime -> %.3f"), SelectedClip->StartTime);
//
// 				RecalculateTotalRange();
// 				//
// 				SyncRuntimeClipsToViewport();
// 				// 更新 clipsPanel 显示
// 				if (ClipsPanel.IsValid())
// 				{
// 					ClipsPanel->Invalidate(EInvalidateWidget::LayoutAndVolatility);
// 				}
// 			})
// 		]
//
// 		// 删除按钮
// 		+ SVerticalBox::Slot()
// 		.AutoHeight()
// 		.Padding(2.f)
// 		[
// 			SNew(SButton)
// 			.Text(FText::FromString(TEXT("删除当前片段")))
// 			.IsEnabled_Lambda([this]() { return SelectedClip.IsValid(); })
// 			.OnClicked_Lambda([this]()
// 			{
// 				if (!SelectedClip.IsValid())
// 					return FReply::Unhandled();
//
// 				UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Remove clip"));
//
// 				Clips.Remove(SelectedClip);
// 				SelectedClip.Reset();
//
// 				RecalculateTotalRange();
// 				
// 				SyncRuntimeClipsToViewport();
//
// 				if (ClipsPanel.IsValid())
// 				{
// 					ClipsPanel->Invalidate(EInvalidateWidget::LayoutAndVolatility);
// 				}
//
// 				if (DetailsWidget.IsValid())
// 				{
// 					DetailsWidget->Invalidate(EInvalidateWidget::LayoutAndVolatility);
// 				}
//
// 				return FReply::Handled();
// 			})
// 		]
// 	];
// }

void SMontageBlendEditorTool::OnClipSelected(TSharedPtr<FPreviewMontageClip> InClip)
{
	for (auto& C : Clips)
	{
		if (C.IsValid())
		{
			C->bSelected = (C == InClip);
		}
	}

	SelectedClip = InClip;

	UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Clip selected: %s"),
		SelectedClip.IsValid() && SelectedClip->Montage.IsValid()
			? *SelectedClip->Montage->GetName()
			: TEXT("None"));

	if (DetailsWidget.IsValid())
	{
		DetailsWidget->Invalidate(EInvalidateWidget::LayoutAndVolatility);
	}

	if (ClipsPanel.IsValid())
	{
		ClipsPanel->Invalidate(EInvalidateWidget::LayoutAndVolatility);
	}
}

void SMontageBlendEditorTool::Tick(const FGeometry&, double, float DeltaTime)
{
	if (bPlaying)
	{
		CurrentTimeSeconds += DeltaTime;

		// 循环：按总长度循环，或者按最大 clip end 循环
		if (TotalRangeSeconds > 0.0 && CurrentTimeSeconds > TotalRangeSeconds)
		{
			CurrentTimeSeconds = FMath::Fmod(CurrentTimeSeconds, TotalRangeSeconds);
		}

		SetPreviewTimeSeconds(CurrentTimeSeconds);

		// 同步 slider 的 scrub（注意 FFrameTime 构造别用 double 直接转）
		const double FrameDecimal = CurrentTimeSeconds * DisplayRate.AsDecimal();
		const int32 FrameInt = (int32)FrameDecimal;
		const double SubFrame = FrameDecimal - (double)FrameInt;
		TimeSliderController->SetScrubPosition(FFrameTime(FFrameNumber(FrameInt), SubFrame), false);
	}
}

void SMontageBlendEditorTool::OpenSkeletalMeshSelector()
{
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
    
	FAssetPickerConfig AssetPickerConfig;
	// 使用正确的类名
	AssetPickerConfig.Filter.ClassPaths.Add(USkeletalMesh::StaticClass()->GetClassPathName());
	AssetPickerConfig.bAllowNullSelection = true;
	AssetPickerConfig.InitialAssetViewType = EAssetViewType::List;
	AssetPickerConfig.OnAssetSelected = FOnAssetSelected::CreateSP(this, &SMontageBlendEditorTool::OnSkeletalMeshSelected);
	// AssetPickerConfig.OnAssetEnterPressed =  FOnAssetEnterPressed::CreateSP(this, &SMontageBlendEditorTool::OnSkeletalMeshSelected);
    
	// 创建一个弹出窗口
	TSharedRef<SWindow> AssetPickerWindow = SNew(SWindow)
		.Title(FText::FromString(TEXT("Select Skeletal Mesh")))
		.ClientSize(FVector2D(600, 400));
    
	AssetPickerWindow->SetContent(
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("Menu.Background"))
		[
			ContentBrowserModule.Get().CreateAssetPicker(AssetPickerConfig)
		]
	);
    
	// 显示窗口
	FSlateApplication::Get().AddWindow(AssetPickerWindow);
}

FReply SMontageBlendEditorTool::OnPlayPauseClicked()
{
	bPlaying = !bPlaying;

	if (auto VC = WeakViewportClient.Pin())
	{
		VC->SetTimelinePlaying(bPlaying); // 可选：如果你后面想区分播放策略
	}

	UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] OnPlayPauseClicked -> bPlaying=%d"), bPlaying ? 1 : 0);
	return FReply::Handled();
}


void SMontageBlendEditorTool::SetPreviewTimeSeconds(double InSeconds)
{
	if (auto VC = WeakViewportClient.Pin())
	{
		VC->SetPreviewTimeSeconds((float)InSeconds);
	}
}

void SMontageBlendEditorTool::OnDragEnter(
	const FGeometry& MyGeometry,
	const FDragDropEvent& DragDropEvent)
{
	bIsDragOver = true;
	SCompoundWidget::OnDragEnter(MyGeometry, DragDropEvent);
}

void SMontageBlendEditorTool::OnDragLeave(const FDragDropEvent& DragDropEvent)
{
	bIsDragOver = false;
	SCompoundWidget::OnDragLeave(DragDropEvent);
}

FReply SMontageBlendEditorTool::OnDrop(
	const FGeometry& MyGeometry,
	const FDragDropEvent& DragDropEvent)
{
	bIsDragOver = false;

	TSharedPtr<FDragDropOperation> Operation = DragDropEvent.GetOperation();
	if (!Operation.IsValid())
	{
		return FReply::Unhandled();
	}

	if (!Operation->IsOfType<FAssetDragDropOp>())
	{
		UE_LOG(LogTemp, Verbose, TEXT("[MBE_Tool] OnDrop: not an asset drag op."));
		return FReply::Unhandled();
	}

	TSharedPtr<FAssetDragDropOp> AssetOp = StaticCastSharedPtr<FAssetDragDropOp>(Operation);
	if (!AssetOp.IsValid())
	{
		return FReply::Unhandled();
	}

	const TArray<FAssetData>& AssetDatas = AssetOp->GetAssets();
	TArray<UObject*> DroppedObjects;

	for (const FAssetData& Data : AssetDatas)
	{
		if (UObject* Obj = Data.GetAsset())
		{
			DroppedObjects.Add(Obj);
		}
	}

	UE_LOG(LogTemp, Log,
		TEXT("[MBE_Tool] OnDrop: %d assets."), DroppedObjects.Num());

	if (DroppedObjects.Num() > 0)
	{
		HandleDroppedAssets(DroppedObjects);
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

void SMontageBlendEditorTool::HandleDroppedAssets(const TArray<UObject*>& DroppedObjects)
{
	// 将新 clip 默认接在最后一个之后
	double AccumulatedEnd = 0.0;
	if (Clips.Num() > 0)
	{
		const TSharedPtr<FPreviewMontageClip>& Last = Clips.Last();
		AccumulatedEnd = Last->StartTime + Last->Duration;
	}

	// 记录：是否需要切换 PreviewMontage（只在必要时做）
	bool bNeedSetPreviewMontage = false;
	UAnimMontage* MontageToPreview = nullptr;

	// 先拿当前预览 skeleton（如果有）
	USkeleton* CurrentPreviewSkeleton = nullptr;
	if (auto VC = WeakViewportClient.Pin())
	{
		// 这里用 VC 当前的 CurrentPreviewMontage 的 skeleton 更合理，但你没暴露 getter。
		// 简化：第一次拖入就切一次；后续如果你需要严格检查 skeleton，我可以再补一个 VC->GetPreviewSkeleton()。
	}

	for (UObject* Obj : DroppedObjects)
	{
		UAnimMontage* Montage = Cast<UAnimMontage>(Obj);
		if (!Montage) continue;

		const float Len = Montage->GetPlayLength();

		TSharedPtr<FPreviewMontageClip> NewClip = MakeShared<FPreviewMontageClip>();
		NewClip->Montage   = Montage;
		NewClip->StartTime = (float)AccumulatedEnd;
		NewClip->Duration  = Len;

		Clips.Add(NewClip);

		UE_LOG(LogTemp, Log,
			TEXT("[MBE_Tool] Added clip: %s Start=%.3f Duration=%.3f"),
			*Montage->GetName(), NewClip->StartTime, NewClip->Duration);

		AccumulatedEnd = NewClip->StartTime + NewClip->Duration;

		// ✅ 只在“第一次添加 clip”时，设置一次预览 montage（确保 mesh/animinstance 初始化正确）
		if (!MontageToPreview)
		{
			MontageToPreview = Montage;
			bNeedSetPreviewMontage = (Clips.Num() == 1);
		}
	}

	// ✅ 只在必要时切换预览（避免每拖一个都重置 runtime clips/时间）
	if (bNeedSetPreviewMontage && MontageToPreview)
	{
		if (auto VC = WeakViewportClient.Pin())
		{
			VC->SetPreviewMontage(MontageToPreview);
		}
	}

	// 把编辑器 Clip 转成 Viewport 用的 Clip
	if (auto VC = WeakViewportClient.Pin())
	{
		TArray<FMBERuntimeClip> RuntimeClips;
		for (const TSharedPtr<FPreviewMontageClip>& Clip : Clips)
		{
			if (!Clip.IsValid() || !Clip->Montage.IsValid())
				continue;

			FMBERuntimeClip R;
			R.Montage   = Clip->Montage;
			R.StartTime = Clip->StartTime;
			R.Duration  = Clip->Duration;
			R.PlayRate  = 1.f;
			R.bEnabled  = true;

			RuntimeClips.Add(R);
		}

		// VC->SetRuntimeClips(RuntimeClips);
		SyncRuntimeClipsToViewport();
		VC->SetPreviewTimeSeconds((float)CurrentTimeSeconds); // 可选：立刻刷新当前帧
	}

	RecalculateTotalRange();

	if (ClipsPanel.IsValid())
	{
		ClipsPanel->Invalidate(EInvalidateWidget::LayoutAndVolatility);
	}
}

void SMontageBlendEditorTool::SyncRuntimeClipsToViewport()
{
	if (auto VC = WeakViewportClient.Pin())
	{
		TArray<FMBERuntimeClip> RuntimeClips;
		RuntimeClips.Reserve(Clips.Num());

		for (const TSharedPtr<FPreviewMontageClip>& Clip : Clips)
		{
			if (!Clip.IsValid() || !Clip->Montage.IsValid())
				continue;

			FMBERuntimeClip R;
			R.Montage   = Clip->Montage;
			R.StartTime = Clip->StartTime;
			R.Duration  = Clip->Duration;
			R.PlayRate  = 1.f;
			R.bEnabled  = true;
			RuntimeClips.Add(R);
		}

		VC->SetRuntimeClips(RuntimeClips);
		// SyncRuntimeClipsToViewport();
		VC->SetPreviewTimeSeconds((float)CurrentTimeSeconds); // 立刻刷新 pose
	}
}



void SMontageBlendEditorTool::RecalculateTotalRange()
{
	double MaxEnd = 0.0;
	for (const TSharedPtr<FPreviewMontageClip>& Clip : Clips)
	{
		if (!Clip.IsValid())
		{
			continue;
		}
		MaxEnd = FMath::Max<double>(MaxEnd, Clip->StartTime + Clip->Duration);
	}

	TotalRangeSeconds = FMath::Max(MaxEnd, 0.1);

	const int32 TotalFrames = FMath::Max(1, (int32)(TotalRangeSeconds * DisplayRate.AsDecimal()));

	if (TimeSliderController.IsValid())
	{
		TimeSliderController->SetViewRange(0.0, TotalRangeSeconds, EViewRangeInterpolation::Immediate);
		TimeSliderController->SetClampRange(0.0, TotalRangeSeconds);
		TimeSliderController->SetPlayRange(FFrameNumber(0), TotalFrames);

		UE_LOG(LogTemp, Log,
			TEXT("[MBE_Tool] RecalculateTotalRange: RangeSeconds=%.3f Frames=%d"),
			TotalRangeSeconds, TotalFrames);
	}
}


void SMontageBlendEditorTool::OnSkeletalMeshSelected(const FAssetData& AssetData)
{
	// 获取选择的资产
	UObject* SelectedAsset = AssetData.GetAsset();
	if (!SelectedAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MBE_Tool] No asset selected"));
		return;
	}
    
	// 转换为骨骼网格体
	USkeletalMesh* SelectedMesh = Cast<USkeletalMesh>(SelectedAsset);
	if (!SelectedMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MBE_Tool] Selected asset is not a SkeletalMesh: %s"), *SelectedAsset->GetName());
		return;
	}
    
	UE_LOG(LogTemp, Log, TEXT("[MBE_Tool] Selected skeletal mesh: %s"), *SelectedMesh->GetName());
    
	// 设置到视口客户端
	if (auto VC = WeakViewportClient.Pin())
	{
		// 需要确保 ViewportClient 有 SetPreviewMesh 方法
		// 如果没有，你可能需要先添加这个方法
		VC->SetPreviewMesh(SelectedMesh);
	}
    
	// 刷新UI
	if (DetailsWidget.IsValid())
	{
		DetailsWidget->Invalidate(EInvalidateWidget::LayoutAndVolatility);
	}
}