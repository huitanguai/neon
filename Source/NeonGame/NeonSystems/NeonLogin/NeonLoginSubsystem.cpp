// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonLoginSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "NeonSystems/PbHelper/PbHelperSubsystem.h"
#include "GameFramework/GameMode.h"
#include "NeonGame/Player/LyraPlayerState.h"
#include "OnlineSubsystemTypes.h"
#include "Net/OnlineEngineInterface.h"
#include "ScriptSystem/NeonClientScriptSystemMgr.h"
#include "NeonOnline/NeonOnlineSubsystem.h"
#include "NeonSystems/NeonGSDK/NeonGSDKSubsystem.h"
#include "Tools/NeonLogSetting.h"

UNeonLoginSubsystem::UNeonLoginSubsystem(const FObjectInitializer& ObjectInitializer):Super(ObjectInitializer)
{
	
}

UNeonLoginSubsystem* UNeonLoginSubsystem::Get(const UObject* WorldContextObject)
{
	if (UNeonClientScriptSystemMgr *ClientSysMgr = UNeonClientScriptSystemMgr::Get(WorldContextObject))
	{
		return ClientSysMgr->GetNativeLoginSubSys();
	}
	
	return nullptr;
}

void UNeonLoginSubsystem::OnReceiveAccountInfoFromGSDK(const FNeonUserAccountInfo& AccInfo, const FString& DeviceID)
{
	// _UserAccountInfo = AccInfo;
	AccountUUID = AccInfo.AccountUUID;
	AccountType = AccInfo.AccountType;

	PBMsg::C2SAccountLoginMsg SdkLoginMsg;
	SdkLoginMsg.set_accountuuid(TCHAR_TO_UTF8(*AccInfo.AccountUUID));
	SdkLoginMsg.set_accesstoken(TCHAR_TO_UTF8(*AccInfo.AccessToken));
	SdkLoginMsg.set_deviceid(TCHAR_TO_UTF8(*DeviceID));

	uint32 MesgID = PBMsg::MsgId::MSG_ID_C2SAccountLoginMsg;
	UNeonOnlineSubsystem::Get(this->GetGameInstance())->SendProtobufMessage(MesgID, &SdkLoginMsg);
}

void UNeonLoginSubsystem::RequestInternalLogin(const FString& InternalAccountTag)
{
	PBMsg::C2SInternalAccountLoginMsg InternalLoginMsg;
	// 内网登录时，AccountUUID是根据用户名按照固定规则拼接而来。
	AccountUUID = FString(TEXT("InternalTempAccount@")) + InternalAccountTag.TrimStartAndEnd();
	InternalLoginMsg.set_username(TCHAR_TO_UTF8(*AccountUUID));

	uint32 MesgID = PBMsg::MsgId::MSG_ID_C2SInternalAccountLoginMsg;
	UNeonOnlineSubsystem::Get(this)->SendProtobufMessage(MesgID, &InternalLoginMsg);
}

void UNeonLoginSubsystem::NotifySetUniqueNetId(int64 UID)
{
	UGameInstance* TmpGameInstance = GetGameInstance();
	if (nullptr == TmpGameInstance)
	{
		// 严重错误, 为什么GameInstance为nullptr, 考虑使用线上使用error
		// 开发版本使用fatal
		NEON_UE_LOG(this, LogLyra, Error, TEXT("UNeonLoginSubsystem::NotifySetUniqueNetId, TmpGameInstance is nullptr ......"));
		return;
	}

	ULocalPlayer* LocalPlayer = TmpGameInstance->GetFirstGamePlayer();
	if (IsValid(LocalPlayer) && UID != 0)
	{
		FUniqueNetIdWrapper UniqueNetIdWrapper = UOnlineEngineInterface::Get()->CreateUniquePlayerIdWrapper(FString::Printf(TEXT("%llu"), (uint64)UID));
		LocalPlayer->SetCachedUniqueNetId(UniqueNetIdWrapper);
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net>UNeonLoginSubsystem::NotifySetUniqueNetId Set LocalPlayer UniqueNetId to %s"), *UniqueNetIdWrapper->ToString());
	}
}

void UNeonLoginSubsystem::SetPlayerUUIDInClient(int64 NewPlayerUUID)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("[%hs], %lld -> %lld"), __FUNCTION__, PlayerUUID, NewPlayerUUID);
	PlayerUUID = NewPlayerUUID;
	if (ALyraPlayerState* LyraPS = Cast<ALyraPlayerState>(UGameplayStatics::GetPlayerState(GetGameInstance(), 0)))
	{
		LyraPS->SetPlayerUID(PlayerUUID);
	}
	
	//todo:向ds同步
}

void UNeonLoginSubsystem::SetPlayerNameInClient(const FString& NewPlayerName)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("[%hs], '%s' -> '%s'"), __FUNCTION__, *PlayerName, *NewPlayerName);
	bool bIsFirstTime = PlayerName.IsEmpty();
	PlayerName = NewPlayerName;

	// 将名称同步到GameMode中
	AGameModeBase* GameMode = UGameplayStatics::GetGameMode(GetGameInstance());
	auto* PC = GetGameInstance()->GetFirstLocalPlayerController();
	if (GameMode != nullptr && PC != nullptr)
	{
		GameMode->ChangeName(PC, NewPlayerName, !bIsFirstTime);
	}
	
	//todo:向ds同步
}

void UNeonLoginSubsystem::ForceKickoutAccountLoginState()
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("[%hs], old account id:%s, old player id:%lld, old player name:%s"), __FUNCTION__, *AccountUUID, PlayerUUID, *PlayerName);
	AccountUUID = FString();
	SetPlayerUUIDInClient(0);
	SetPlayerNameInClient(FString());
	ReLoginToken = FString();
}

void UNeonLoginSubsystem::OnPlayerFinishLoginWithSdk(const FString &ServerID) const
{
	if (UNeonGSDKSubsystem * Sys = UNeonGSDKSubsystem::Get(this->GetGameInstance()))
	{
		Sys->ReportUserInfoToSdk(PlayerUUID, ServerID, AccountType);
	}
}



