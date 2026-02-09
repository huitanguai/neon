// Copyright 1998-2017 Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include <utility>

class WidgetProxy
{
public:
	WidgetProxy()
		: Visibility(ESlateVisibility::SelfHitTestInvisible)
	{
		Widget.Reset();
	}

	WidgetProxy(WidgetProxy&& Other)
	{
		Move(std::move(Other));
	}

	WidgetProxy(const WidgetProxy& Other)
		: WidgetProxy()
	{
		Visibility = Other.Visibility;
		Widget = Other.Widget;
	}

	void operator=(WidgetProxy&& Other)
	{
		Move(std::move(Other));
	}

	void SetVisibility(ESlateVisibility _Visibility)
	{
		Visibility = _Visibility;
		if (Widget.IsValid())
		{
			Widget->SetVisibility(Visibility);
		}
	}

	UWidget* GetWidget() const
	{
		return Widget.Get();
	}

	void SetWidget(UWidget* _Widget)
	{
		Widget = _Widget;
	}

protected:
	void Move(WidgetProxy&& Other)
	{
		Visibility = Other.Visibility;
		Widget = Other.Widget;

		Other.Widget.Reset();
	}

	ESlateVisibility Visibility;

	TWeakObjectPtr<UWidget> Widget;
};
