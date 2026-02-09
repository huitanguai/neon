// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CommonGameViewportClient.h"
#include "Misc/CoreMiscDefines.h"
#include "LyraGameViewportClient.generated.h"

class UGameInstance;
class UObject;

DECLARE_DYNAMIC_DELEGATE_RetVal_ThreeParams(bool, FOnReceiveInputEventOnViewport, FInputDeviceId, InputDeviceId, FKey, Key, EInputEvent, EventType);

UCLASS(BlueprintType)
class ULyraGameViewportClient : public UCommonGameViewportClient
{
	GENERATED_BODY()

public:
	ULyraGameViewportClient();

	virtual void Init(struct FWorldContext& WorldContext, UGameInstance* OwningGameInstance, bool bCreateNewAudioDevice = true) override;
	
	// 监听从viewport上漏出来的按键事件
	virtual void HandleRerouteInput(FInputDeviceId DeviceId, FKey Key, EInputEvent EventType, FReply& Reply) override;
	
	// 注意：这个delegate有特殊用途，其他业务逻辑不可注册！！！
	UPROPERTY(BlueprintReadWrite)
	FOnReceiveInputEventOnViewport OnReceiveInputEventOnViewport;
};
