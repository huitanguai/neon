// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraGameViewportClient.h"

#include "CommonUISettings.h"
#include "ICommonUIModule.h"
#include "Input/Reply.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraGameViewportClient)

class UGameInstance;

namespace GameViewportTags
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Platform_Trait_Input_HardwareCursor, "Platform.Trait.Input.HardwareCursor");
}

ULyraGameViewportClient::ULyraGameViewportClient()
	: Super(FObjectInitializer::Get())
{
}

void ULyraGameViewportClient::Init(struct FWorldContext& WorldContext, UGameInstance* OwningGameInstance, bool bCreateNewAudioDevice)
{
	Super::Init(WorldContext, OwningGameInstance, bCreateNewAudioDevice);
	
	// We have software cursors set up in our project settings for console/mobile use, but on desktop we're fine with
	// the standard hardware cursors
	const bool UseHardwareCursor = ICommonUIModule::GetSettings().GetPlatformTraits().HasTag(GameViewportTags::TAG_Platform_Trait_Input_HardwareCursor);
	SetUseSoftwareCursorWidgets(!UseHardwareCursor);
}

void ULyraGameViewportClient::HandleRerouteInput(FInputDeviceId DeviceId, FKey Key, EInputEvent EventType, FReply& Reply)
{
	Super::HandleRerouteInput(DeviceId, Key, EventType, Reply);
	
	if (!Reply.IsEventHandled())
	{
		if (Key == EKeys::Escape) // 做一下过滤，防止穿透次数过多
		{
			UE_LOG(LogTemp, Log, TEXT("ULyraGameViewportClient::HandleRerouteInput, Key:%s,  EventType:%s"), *Key.ToString(), *UEnum::GetValueAsString(EventType));
			if (OnReceiveInputEventOnViewport.IsBound())
			{
				bool IsHandled = OnReceiveInputEventOnViewport.Execute(DeviceId, Key, EventType);
				Reply = IsHandled ? FReply::Handled() : FReply::Unhandled();
			}
		}
	}
}
