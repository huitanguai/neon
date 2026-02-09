// Copyright 2025-2026 LuoYiyan . All Rights Reserved.

#include "Tools/MontageInterruptTool/UI/SMontageInterruptCompoundWidget.h"
#include "GameDelegates.h"
#include "SlateOptMacros.h"
#include "Components/VerticalBox.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Text/STextBlock.h"

//使用宏申明LOCTEXT命名空间
#define LOCTEXT_NAMESPACE "MyNameSpace"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION
void SMontageInterruptCompoundWidget::Construct(const FArguments& InArgs)
{
	//获取传入的AMontageInterruptHUD弱引用指针
	MyOwnerHud = InArgs._OwnerHUDArg;

	//获取传入的UUserWidget指针
	MyOwnerWidget = InArgs._OwnerWidgetArg;

	// 增加检查日志
	if (!MyOwnerHud.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("SMontageInterruptCompoundWidget: OwnerHUDArg无效！"));
	}
	if (!MyOwnerWidget)
	{
		UE_LOG(LogTemp, Error, TEXT("SMontageInterruptCompoundWidget: OwnerWidgetArg无效！"));
	}
	//设置内容、按钮等界面的画幅大小 
	const FMargin ContentPadding = FMargin(500.0f, 300.0f);
	const FMargin ButtonPadding = FMargin(20.0f,20.0f);
	const FText TitleText = LOCTEXT("SlateText", "Play");
	const FText PlayText = LOCTEXT("PlayText", "Play");
	const FText QuitText = LOCTEXT("QuitText", "Quit");
	//获取全局的Slate样式对象  Get() 返回一个 ISlateStyle 的引用
	FSlateFontInfo ButtonTextStyle = FCoreStyle::Get().GetFontStyle("EmbossedText");
	ButtonTextStyle.Size = 40.0f;
	FSlateFontInfo TitleTextStyle = ButtonTextStyle;
	TitleTextStyle.Size = 40.0f;
	
	
	ChildSlot
	[
		// Populate the widget
		SNew(SOverlay)
		+ SOverlay ::Slot()
		//HAlign改变对齐方式
		.HAlign(HAlign_Fill).VAlign(VAlign_Fill)
		[
			SNew(SImage)
			.ColorAndOpacity(FColor(0,0,0,127))
		]
		
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill).VAlign(VAlign_Fill)
		[
			SNew(SBackgroundBlur)
			.BlurStrength(10.0f)
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Fill).VAlign(VAlign_Fill)
		.Padding(500.0f)
		[
			//把UMG转换成SWidget
			MyOwnerWidget->TakeWidget()
		]
		
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill).VAlign(VAlign_Fill)
		.Padding(ContentPadding)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			[
				SNew(STextBlock)
				.Font(TitleTextStyle)
				.Text(TitleText)
				.Justification(ETextJustify::Center)
			]
			
			+SVerticalBox::Slot()
			.Padding(ButtonPadding)
			[
				SNew(SButton)
				.OnClicked(this, &SMontageInterruptCompoundWidget::OnPlayClick)
				[
					SNew(STextBlock)
					.Font(TitleTextStyle)
					.Text(PlayText)
					.Justification(ETextJustify::Center)
				]
			]
			
			+SVerticalBox::Slot()
			.Padding(ButtonPadding)
			[
				SNew(SButton)
				.OnClicked(this, &SMontageInterruptCompoundWidget::OnQuitClick)
				[
					SNew(STextBlock)
					.Font(TitleTextStyle)
					.Text(QuitText)
					.Justification(ETextJustify::Center)
				]
			]
		]
		
	];
	
}

FReply SMontageInterruptCompoundWidget::OnPlayClick() const
{
	if (MyOwnerHud.IsValid())
	{
		MyOwnerHud->RemoveMySlate();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("OnPlayClick: MyOwnerHud无效，无法移除Slate！"));
	}
	return FReply::Handled();
}

FReply SMontageInterruptCompoundWidget::OnQuitClick() const
{
	if (MyOwnerHud.IsValid() && MyOwnerHud->PlayerOwner)
	{
		MyOwnerHud->PlayerOwner->ConsoleCommand("quit");
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("OnQuitClick: MyOwnerHud或PlayerOwner无效，无法执行quit！"));
	}
	return FReply::Handled();
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION

#undef LOCTEXT_NAMESPACE	