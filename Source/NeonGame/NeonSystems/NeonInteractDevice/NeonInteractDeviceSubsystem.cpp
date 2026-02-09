// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonInteractDeviceSubsystem.h"
#include "ScriptSystem/NeonDsScriptSystemMgr.h"
#include "Engine.h"
#include "LyraLogChannels.h"
#include "Engine/World.h"
#include "Player/LyraPlayerController.h"
#include "ScriptSystem/NeonDsScriptSystemMgr.h"
#include "Tools/NeonLogSetting.h"

void UNeonInteractDeviceSubsystem::OnNativeInited()
{
	Super::OnNativeInited();
	
}

UNeonInteractDeviceSubsystem* UNeonInteractDeviceSubsystem::Get(const UObject* WorldContextObject)
{
	if (UNeonDsScriptSystemMgr *DsScriptSystemMgr = UNeonDsScriptSystemMgr::Get(WorldContextObject))
	{
		return DsScriptSystemMgr->GetNativeInteractDeviceSys();
	}
	
	return nullptr;
}

void UNeonInteractDeviceSubsystem::OnPlayerBeginPlayHandle_Server(ALyraPlayerController* InPlayerController)
{
	if (!IsValid(InPlayerController))
	{
		NEON_UE_LOG(this, LogNeonInteract, Error, TEXT("UNeonInteractDeviceSubsystem::OnPlayerBeginPlayHandle_Server PlayerController is invalid"));
		return;
	}
	
	InPlayerController->ServerReLoginBeginDelegate.Remove(this, "OnPlayerReloginHandle_Server");
	InPlayerController->ServerReLoginBeginDelegate.AddDynamic(this, &UNeonInteractDeviceSubsystem::OnPlayerReloginHandle_Server);
	InPlayerController->ServerOnNetCleanupDelegate.Remove(this, "OnPlayerNetCleanupHandle_Server");
	InPlayerController->ServerOnNetCleanupDelegate.AddDynamic(this, &UNeonInteractDeviceSubsystem::OnPlayerNetCleanupHandle_Server);
	NEON_UE_LOG(this, LogNeonInteract, Error, TEXT("UNeonInteractDeviceSubsystem::OnPlayerBeginPlayHandle_Server %s"), *InPlayerController->GetName());
}

void UNeonInteractDeviceSubsystem::OnPlayerEndPlayHandle_Server(ALyraPlayerController* InPlayerController)
{
	if (!IsValid(InPlayerController))
	{
		NEON_UE_LOG(this, LogNeonInteract, Error, TEXT("UNeonInteractDeviceSubsystem::OnPlayerEndPlayHandle_Server PlayerController is invalid"));
		return;
	}
	
	InPlayerController->ServerReLoginBeginDelegate.Remove(this, "OnPlayerReloginHandle_Server");
	InPlayerController->ServerOnNetCleanupDelegate.Remove(this, "OnPlayerNetCleanupHandle_Server");
	NEON_UE_LOG(this, LogNeonInteract, Error, TEXT("UNeonInteractDeviceSubsystem::OnPlayerEndPlayHandle_Server %s"), *InPlayerController->GetName());
}




