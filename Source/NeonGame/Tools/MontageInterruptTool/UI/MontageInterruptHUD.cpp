// Copyright 2025-2026 LuoYiyan . All Rights Reserved.

#include "Tools/MontageInterruptTool/UI/MontageInterruptHUD.h"
#include "Tools/MontageInterruptTool/UI/SMontageInterruptCompoundWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"

// 只在cpp里声明Slate Widget指针
static TSharedPtr<SMontageInterruptCompoundWidget> MontageInterruptCompoundWidget;

void AMontageInterruptHUD::BeginPlay()
{
	Super::BeginPlay();
	//这里是写死的引用路径 迭代需要检查
	MyClass = LoadClass<UUserWidget>(NULL, TEXT("/Script/UMGEditor.WidgetBlueprint'/Game/Development/LuoYiyan/UMG/UMG_Test.UMG_Test_C'"));
	MyUserWidget = CreateWidget<UUserWidget>(GetWorld(), MyClass);
	//显示出Slate
	ShowMySlate();
}

void AMontageInterruptHUD::ShowMySlate()
{
	if (GEngine && GEngine->GameViewport)
	{
		// // 第一种添加Slate到视口
		// MontageInterruptCompoundWidget = SNew(SMontageInterruptCompoundWidget);
		// GEngine->GameViewport->AddViewportWidgetContent(MontageInterruptCompoundWidget.ToSharedRef());

		// 第二种添加Slate到视口
		MontageInterruptCompoundWidget = SNew(SMontageInterruptCompoundWidget).OwnerHUDArg(this).OwnerWidgetArg(MyUserWidget);
		WidgetContainer = SNew(SWeakWidget).PossiblyNullContent(MontageInterruptCompoundWidget.ToSharedRef());
		GEngine->GameViewport->AddViewportWidgetContent(WidgetContainer.ToSharedRef());
		
		
	}
}

void AMontageInterruptHUD::RemoveMySlate()
{
	if (GEngine && GEngine->GameViewport && MontageInterruptCompoundWidget.IsValid())
	{
		// //第一种移除Slate从视口
		// GEngine->GameViewport->RemoveViewportWidgetContent(MontageInterruptCompoundWidget.ToSharedRef());

		//第二种移除Slate从视口
		GEngine->GameViewport->RemoveViewportWidgetContent(WidgetContainer.ToSharedRef());
		MontageInterruptCompoundWidget.Reset();
	}
}
