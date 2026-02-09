// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "MontageInterruptHUD.h"
#include "Widgets/SCompoundWidget.h"
#include "Blueprint/UserWidget.h"

class AMontageInterruptHUD;

/**
 * 
 */
class NEONGAME_API SMontageInterruptCompoundWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMontageInterruptCompoundWidget)
	{}
	//在Widget构造时可以传递一个名为 OwnerHUDArg 的参数,持有HUD的弱引用
	SLATE_ARGUMENT(TWeakObjectPtr<AMontageInterruptHUD>, OwnerHUDArg)
	//在Widget构造时可以传递一个名为 OwnerWidgetArg 的参数(指向UUserWidget的指针)
	SLATE_ARGUMENT(UUserWidget*,OwnerWidgetArg)
		
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	//这个是新生成按钮类自带的
	void Construct(const FArguments& InArgs);

	//绑定开始按钮事件
	FReply OnPlayClick() const;
	
	//绑定退出按钮事件
	FReply OnQuitClick() const;

private:
	//声明时赋初值，避免弱引用指针悬空
	TWeakObjectPtr<AMontageInterruptHUD> MyOwnerHud = nullptr; // 持有HUD的弱引用
	UUserWidget* MyOwnerWidget = nullptr;
};
