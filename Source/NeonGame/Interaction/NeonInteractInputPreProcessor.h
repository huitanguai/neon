// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"

/**
 * 获取全局按键输入，参照 FSettingsPressAnyKeyInputPreProcessor
 */


class FNeonInteractInputPreProcessor : public IInputProcessor
{
public:
	FNeonInteractInputPreProcessor()
	{

	}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override { }

	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		ReleaseKey(InKeyEvent.GetKey());
		if (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::F)
		{
			return false;
		}
		return true;
	}

	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		PressKey(InKeyEvent.GetKey());
		if (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::F)
		{
			return false;
		}
		return true;
	}

	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		return true;
	}

	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		return true;
	}

	virtual bool HandleMouseButtonUpEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		return true;
	}

	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override
	{
		return true;
	}


	DECLARE_MULTICAST_DELEGATE(FNeonInteractInputProcessorKeyCanceled);
	FNeonInteractInputProcessorKeyCanceled OnKeySelectionCanceled;
	
	DECLARE_MULTICAST_DELEGATE_OneParam(FNeonInteractInputProcessorKey, FKey);
	FNeonInteractInputProcessorKey OnKeyPressedDelegate;
	FNeonInteractInputProcessorKey OnKeyReleaseDelegate;

private:
	void PressKey(const FKey& Key)
	{
		if (Key == EKeys::LeftCommand || Key == EKeys::RightCommand)
		{
			// Ignore
		}
		else if (Key == EKeys::Escape)
		{
			OnKeySelectionCanceled.Broadcast();
		}
		else
		{
			OnKeyPressedDelegate.Broadcast(Key);
		}
	}
	
	void ReleaseKey(const FKey& Key)
	{
		if (Key == EKeys::LeftCommand || Key == EKeys::RightCommand || Key == EKeys::Escape)
		{
			// Ignore
		}
		else
		{
			OnKeyReleaseDelegate.Broadcast(Key);
		}
	}
};
