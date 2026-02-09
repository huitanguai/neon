#pragma once

#include "CoreMinimal.h"
#include "CoreUObject.h"
#include "ScriptSystem/ScriptSystemBase.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RoomMemberInfoObject.h"
#include "NeonDsDefine.h"
#include "NeonDsMemberData.h"
#include "NeonDsLogicSubsystem.generated.h"

class AController;
class ALyraPlayerController;
class ALyraGameMode;
class UPbHelperSubsystem;

struct FDsItemExportData;
struct NeonDsMemberData;

namespace google { namespace protobuf { class Message; } }

// DS的逻辑子系统, 入口
UCLASS(Abstract, Config=Game, transient, BlueprintType, Blueprintable)
class NEONGAME_API UNeonDsLogicSubsystem : public UScriptSystemBase
{
	GENERATED_BODY()
protected:
	virtual void OnNativeInited() override;
	virtual void OnNativeDestroy() override;
public:
	
	static UNeonDsLogicSubsystem* Get(const UObject* WorldContextObject);
	void NeonTick(float DeltaTime);

	// Game --> DSA
	virtual UObject* CreateMsgPlayerLogin(ALyraPlayerController* Player) { return nullptr; }
	virtual UObject* CreateMsgEndMatchStat(ALyraPlayerController* Player) { return nullptr; }

	// DSA --> Game
	UFUNCTION(BlueprintCallable)
	virtual void HandleDsaUpdateGameModeInfo() { }
	UFUNCTION(BlueprintCallable)
	virtual void HandleDsaUpdatePlayerInfo() { }
	UFUNCTION(BlueprintCallable)
	void HandleDsaKickPlayer(int64 Uin, int32 Reason);
	UFUNCTION(BlueprintCallable)
	virtual void HandleDsaUpdatePlayerAchieveMentInfo() { }
	UFUNCTION(BlueprintCallable)
	virtual void HandleDsaPlayerReqQuitMatch(int32 Reason);
	UFUNCTION(BlueprintCallable)
	virtual void HandleDsaNtfPlayerChatMsg() { }
	UFUNCTION(BlueprintCallable)
	virtual void HandleDsaNtfMatchPlayerNum() { }

	// Game --> DSA
	virtual void OnPlayerPreLogin(int64 Uin);
	virtual void OnPlayerLogin(int64 Uin, ELoginDsResult LoginResult, ALyraPlayerController* Player = nullptr);
	virtual void OnPlayerLogout(int64 Uin, uint32 LogoutReason);
	virtual void OnPlayerDisconnected(ALyraPlayerController* Player);
	virtual void OnPlayerRelogin(ALyraPlayerController* Player, ELoginDsResult LoginResult);
	virtual void OnPlayerLoadingFinished(int64 Uin) { }
	virtual void OnGameEndStat(FName Reason) { }

	// 当前玩家死亡或者观战退回大厅调用
	virtual void OnPlayerEndMatch(AController* Player, bool bTeamWipeout) { }
	
	
	virtual void PlayerDropMatch(ALyraPlayerController* Player, int32 Reason);
	virtual void OnPlayerDropMatch(ALyraPlayerController* Player, int32 Reason);
	virtual void OnMatchProgressChanged(uint32 ProgressFlag) { }
	virtual void KickAllPlayerEndMatch() { }
	virtual bool ShouldFullyCleanUpPlayerWhenDropMatch(ALyraPlayerController* Player, int32 Reason);
	virtual void FullyCleanUpPlayerWhenDropMatch(ALyraPlayerController* Player, int32 Reason);

	// 踢人
	void KickPlayer(int64 Uin, int32 Reason);
	// 加到被踢列表
	virtual void AddPlayerToKickingList(ALyraPlayerController* Player, int32 Reason, float KickDelayTime);
	// 延迟处理被踢列表
	virtual void CheckKickPlayer();

	virtual void SyncPlayerInfoFromZone(ALyraPlayerController* Player) { }
	virtual bool IsEnableEncrypt() { return false; }
	virtual bool GetPlayerOrigenEncryptKey(uint64 PlayerId, TArray<uint8>& OutKeyRand) { return false;  }
	virtual void IncPlayerAchievement(ALyraPlayerController* Player, UObject* AchId) { }
	virtual void AnnouncePlayerAchievement(ALyraPlayerController* Player, UObject* AchId, UObject* Step) { }
	virtual uint64 GetRoomId(){ return 0; }

	virtual void CheckAndSendPkg(ALyraGameMode* Game) { }

	// Map Mamager
	// 地图加载完
	virtual void PostLoadMap(const FString& MapName);

	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "PostLoadMap"))
	void ReceivePostLoadMap(const FString& MapName);

	UFUNCTION(BlueprintCallable)
	void OnPullUp();

	// 是否太晚才登陆
	bool IsPreLoginTooLate(int64 Uin);

	UFUNCTION(BlueprintCallable)
	void RequestExit(const FString& CallSite);

public:
	// 建立链接成功
	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "OnConnectSuccEvent"))
	void ReceiveOnConnectEvent(int ErrorCode, const FString& Reason);
	
	// 建立连接失败
	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "OnConnectFailEvent"))
	void ReceiveOnConnectFailEvent(int ErrorCode, const FString& Reason);
	
	// 链接断开
	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "OnDisConnectEvent"))
	void ReceiveOnDisConnectEvent(int ErrorCode, const FString& Reason);

	
	UFUNCTION(BlueprintCallable)
	int32 GetCurrentProcessID();

public:
	UFUNCTION(BlueprintCallable)
	bool ConnectToGameServer(const FString& InAddr, const int32 InPort);
	
	UFUNCTION(BlueprintCallable)
	bool IsConnectToGameServer() const { return m_dsa_connect_id != 0; }
	
	// 强制断开现有连接（如果有的话）。注意：不会收到Disconnect回调。
	UFUNCTION(BlueprintCallable)
	void ForceCloseConnectToGameServer();
	
	UFUNCTION(BlueprintCallable)
	bool SendMessage(const int32 cmd, const TArray<uint8>& Datas) const;

	void OnConnected(uint32_t conn_id);
	void OnConnectFail(uint32_t conn_id, int errcode);
	void OnClose(uint32_t conn_id);
	void OnMessage(uint32_t conn_id, uint32_t cmd, const char* data, uint32_t len);
private:
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadWrite, meta=(AllowPrivateAccess="true"))
	bool NoNetThread = false;
	
	uint32_t	m_dsa_session_id;
	uint32_t	m_dsa_connect_id;
	
	void _AllocateSessionId();
public:
	// 提除玩家延迟时间
	UPROPERTY(config)
	float KickPlayerDelayTime = 2.f;
	// 提除玩家检查周期
	float KickPlayerTimerDuration = 1.0f;
	// 提除玩家定时器
	FTimerHandle KickPlayerTimerHandle;

	//DS启动完成的时间点
	double PullUpTime = 0;

private:
	UPROPERTY(Transient)
	TObjectPtr<ALyraGameMode> LyraGameMode;

	void InitKickPlayerTimer();
	
	UPROPERTY(Transient)
	TObjectPtr<UPbHelperSubsystem> _CachedPbHelperSys = nullptr;

public:
	UPROPERTY(BlueprintReadWrite)
	TMap<int64, TObjectPtr<URoomMemberInfoObject>> RoomMemberInfoMap;

	UFUNCTION(BlueprintCallable)
	URoomMemberInfoObject* GetRoomMemberInfoById(int64 PlayerUUID);

	TMap<int64, NeonDsMemberData> MemberDataMap;	//各个房间成员的临时数据

	NeonDsMemberData* GetDsMemberData(int64 PlayerUUID);

	UFUNCTION(BlueprintCallable)
	bool GetRoomMemberInfoSkillIdById(int64 PlayerUUID, int32& ReplaceableSkillID, int32& UltimateSkillID);

	UFUNCTION(BlueprintCallable)
	bool GetRoomMemberInfoWeaponIDById(int64 PlayerUUID, int32& SmallWeaponID, int32& HeavyWeaponID);

	UFUNCTION(BlueprintCallable)
	bool GetRoomMemberInfoItemIDsById(int64 PlayerUUID, TArray<FDsItemExportData>& ItemIDs);

	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "SendMsgNtyJoin"))
	bool SendMsgNtyJoin(int64 playerId) const;

	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "SendMsgNtyLeave"))
	bool SendMsgNtyLeave(int64 playerId, int32 reason) const;

	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "GmKickPlayer"))
	void GmKickPlayer(int64 playerId);
};