// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Common/NButton.h"

#include "AkAudioEvent.h"
#include "AkGameplayStatics.h"
#include "Binding/States/WidgetStateRegistration.h"
#include "Components/ButtonSlot.h"
#include "Widgets/Input/SButton.h"
#include "Tools/NeonLogSetting.h"


UNButton::UNButton(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	FFieldValueChangedDelegate Delegate;
	Delegate.BindUObject(this, &UNButton::OnIsEnablePropertyChanged);
	AddFieldValueChangedDelegate(FFieldNotificationClassDescriptor::bIsEnabled, Delegate);
}

// void UNButton::SetIsEnabled(bool bInIsEnabled)
// {
// 	Super::SetIsEnabled(bInIsEnabled);
// 	if (GetIsEnabled())
// 	{
// 		OnNBtnStyleStateEvent.Broadcast(BSS_Normal);
// 	}
// 	else
// 	{
// 		OnNBtnStyleStateEvent.Broadcast(BSS_Disabled);
// 	}
// }

void UNButton::SetClickedSoundAssetPath(const FString& AkSoundPath)
{
	ClickedSoundPath.SetPath(AkSoundPath);
}

void UNButton::SetHoveredSoundAssetPath(const FString& AkSoundPath)
{
	HoveredSoundPath.SetPath(AkSoundPath);
}

void UNButton::SetClickedSoundSoftObjectPath(const FSoftObjectPath& AkSoundPath)
{
	ClickedSoundPath = AkSoundPath;
}

void UNButton::SetHoveredSoundSoftObjectPath(const FSoftObjectPath& AkSoundPath)
{
	HoveredSoundPath = AkSoundPath;
}


// void UNButton::RegisterOnClickExt(const FExtButtonCallbackInfo& OnClickEvetData)
// {
// 	if (OnClickEvetData.IsValid())
// 	{
// 		OnClickedEvents.Add(OnClickEvetData);
// 	}
// }

void UNButton::SetOnClickExt(const FOnNClickEvent Event, const int32 Param)
{
	OnNClickEvent = Event;
	OnNClickParam = Param;
}

void UNButton::ClearBtnEvent()
{
	OnClicked.Clear();
	OnPressed.Clear();
	OnHovered.Clear();
	OnUnhovered.Clear();
	
	OnNClickEvent.Clear();
	OnHoverExt.Clear();
	OnClickedEvents.Empty();
}

void UNButton::PostAkAudio(const FSoftObjectPath& InSoftPath)
{
	if (UAkAudioEvent* AkEvent = Cast<UAkAudioEvent>(InSoftPath.TryLoad()))
	{
		UAkGameplayStatics::PostEvent(AkEvent, nullptr, 0, FOnAkPostEventCallback(), true);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("%s : Fail to load"), *InSoftPath.ToString());
	}
}

void UNButton::OnIsEnablePropertyChanged(UObject* ChangedObject, UE::FieldNotification::FFieldId FieldId)
{
	if (ChangedObject == this)
	{
		if (FieldId == FFieldNotificationClassDescriptor::bIsEnabled)
		{
			if (GetIsEnabled())
			{
				OnNBtnStyleStateEvent.Broadcast(BSS_Normal);
			}
			else
			{
				OnNBtnStyleStateEvent.Broadcast(BSS_Disabled);
			}
		}
	}
}

void UNButton::SlateHandlePressed()
{
	OnNBtnStyleStateEvent.Broadcast(BSS_Pressed);
	OnPressed.Broadcast();
	BroadcastBinaryPostStateChange(UWidgetPressedStateRegistration::Bit, true);
}

void UNButton::SlateHandleReleased()
{
	OnNBtnStyleStateEvent.Broadcast(bIsHovered ? BSS_Hovered : BSS_Normal);
	OnReleased.Broadcast();
	BroadcastBinaryPostStateChange(UWidgetPressedStateRegistration::Bit, false);
}

FReply UNButton::SlateHandleClicked()
{
	PostAkAudio(ClickedSoundPath);
	
	OnClicked.Broadcast();
	
	OnNClickEvent.ExecuteIfBound(OnNClickParam);
	
	// for (auto CB : OnClickedEvents)
	// {
	// 	CB.Call();
	// }
	
	return FReply::Handled();
}

void UNButton::SlateHandleHovered()
{
	UE_LOG(LogTemp, Log, TEXT("HandleHovered   bIsHovered = %d"), bIsHovered);
	bIsHovered = true;
	OnNBtnStyleStateEvent.Broadcast(BSS_Hovered);
	PostAkAudio(HoveredSoundPath);
	OnHoverExt.Broadcast(EHoveredState::Hovered);
	
	OnHovered.Broadcast();
	BroadcastBinaryPostStateChange(UWidgetHoveredStateRegistration::Bit, true);
}

void UNButton::SlateHandleUnhovered()
{
	UE_LOG(LogTemp, Log, TEXT("HandleUnhovered   bIsHovered = %d"), bIsHovered);
	bIsHovered = false;
	OnNBtnStyleStateEvent.Broadcast(BSS_Normal);
	OnHoverExt.Broadcast(EHoveredState::Unhovered);
	
	OnUnhovered.Broadcast();
	BroadcastBinaryPostStateChange(UWidgetHoveredStateRegistration::Bit, false);
}

TSharedRef<SWidget> UNButton::RebuildWidget()
{
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
		MyButton = SNew(SButton)
		.OnClicked(BIND_UOBJECT_DELEGATE(FOnClicked, SlateHandleClicked))
		.OnPressed(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandlePressed))
		.OnReleased(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandleReleased))
		.OnHovered_UObject(this, &ThisClass::SlateHandleHovered)
		.OnUnhovered_UObject(this, &ThisClass::SlateHandleUnhovered)
		.OnReceivedFocus_UObject(this, &ThisClass::SlateHandleOnReceivedFocus)
		.OnLostFocus_UObject(this, &ThisClass::SlateHandleOnLostFocus)
		.OnSlateButtonDragDetected(BIND_UOBJECT_DELEGATE(FOnDragDetected, SlateHandleDragDetected))
		.OnSlateButtonDragEnter(BIND_UOBJECT_DELEGATE(FOnDragEnter, SlateHandleDragEnter))
		.OnSlateButtonDragLeave(BIND_UOBJECT_DELEGATE(FOnDragLeave, SlateHandleDragLeave))
		.OnSlateButtonDragOver(BIND_UOBJECT_DELEGATE(FOnDragOver, SlateHandleDragOver))
		.OnSlateButtonDrop(BIND_UOBJECT_DELEGATE(FOnDrop, SlateHandleDrop))
		.ButtonStyle(&WidgetStyle)
		.ClickMethod(ClickMethod)
		.TouchMethod(TouchMethod)
		.PressMethod(PressMethod)
		.IsFocusable(IsFocusable)
		.AllowDragDrop(bAllowDragDrop);
	;
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
		if ( GetChildrenCount() > 0 )
		{
			Cast<UButtonSlot>(GetContentSlot())->BuildSlot(MyButton.ToSharedRef());
		}
	
	return MyButton.ToSharedRef();
}