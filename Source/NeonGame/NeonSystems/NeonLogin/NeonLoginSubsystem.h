

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ScriptSystem/ScriptSystemBase.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"

#include "NeonLoginSubsystem.generated.h"

class IWebSocket;
class US2CModifyPlayerNameMsgObject;
class UC2SModifyPlayerNameMsgObject;

// 与gsdk对应的数据结构，存储gsdk提供的账号信息。
struct NEONGAME_API FNeonUserAccountInfo
{
	int32 AccountType;
	FString AccountUUID;
	FString AccessToken;
	bool IsGuest = false;
	bool CancelLogoff = false;
	FString LoginTime;
	FString NickName;
	FString EncryptedNickname;
	FString AvatarUrl;
	FString EternalAvatar;
	int32 DeleteAccountStatus = 0;
};

UCLASS(Abstract)
class NEONGAME_API UNeonLoginSubsystem : public UScriptSystemBase
{
	GENERATED_BODY()

public:

	UNeonLoginSubsystem(const FObjectInitializer& ObjectInitializer);

	static UNeonLoginSubsystem* Get(const UObject* WorldContextObject);

	void OnReceiveAccountInfoFromGSDK(const FNeonUserAccountInfo &AccInfo, const FString& DeviceID);

protected:
	int32 AccountType = -1;
	
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	FString AccountUUID;

	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	int64 PlayerUUID = 0;

	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	FString PlayerName;
	
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadWrite, meta = (AllowPrivateAccess = "true"))
	FString ReLoginToken;

private:
	
	//FNeonUserAccountInfo _UserAccountInfo;

public:
	UFUNCTION(BlueprintCallable)
	FString GetAccountUUID() const { return AccountUUID; };

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUUID() const { return PlayerUUID; };
	
	UFUNCTION(BlueprintCallable)
	void OnPlayerFinishLoginWithSdk(const FString &ServerID) const;

	// 断线重连必须设置
	UFUNCTION(BlueprintCallable)
	void NotifySetUniqueNetId(int64 UID);

	UFUNCTION(BlueprintCallable)
	FString GetPlayerName() const {	return PlayerName; }
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void SetPlayerUUIDInClient(int64 NewPlayerUUID);

	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void SetPlayerNameInClient(const FString& NewPlayerName);
	
	// 强制弹出账号的登录状态
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void ForceKickoutAccountLoginState();
	
	// 内网登录
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void RequestInternalLogin(const FString &InternalAccountTag);
	
};
