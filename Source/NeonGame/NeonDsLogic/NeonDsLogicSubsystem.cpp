#include "NeonDsLogicSubsystem.h"
#include "Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "LibeventRuntime/Public/baseapi.h"
#include "LibeventRuntime/Public/LuaBuff.h"
#include "../NeonSystems/NeonPacketHandler/NeonPacketManager.h"
#include "ScriptSystem/NeonDsScriptSystemMgr.h"
#include "Item/NeonBackpackComponent.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"
#include "GameModes/LyraGameMode.h"
#include "NeonDsDefine.h"
#include "NeonDsMemberData.h"
#include "NeonSystems/NeonInteractDevice/NeonInteractDeviceSubsystem.h"
#include "ScriptSystem/NeonDsScriptSystemMgr.h"
#include "NeonSystems/PbHelper/PbHelperSubsystem.h"
#include "neon_client.h"
#include "Tools/NeonLogSetting.h"

void UNeonDsLogicSubsystem::OnNativeInited()
{
	Super::OnNativeInited();
	
	_CachedPbHelperSys = UPbHelperSubsystem::Get(GetGameInstance());
	ensureAlwaysMsgf(_CachedPbHelperSys != nullptr, TEXT("异常:DsLogicSys初始化时，找不到依赖的PbHelperSys!"));

	m_dsa_connect_id = 0;
	m_dsa_session_id = 0;
}

void UNeonDsLogicSubsystem::OnNativeDestroy()
{
	ForceCloseConnectToGameServer();

	RoomMemberInfoMap.Empty();
	MemberDataMap.Empty();
	
	_CachedPbHelperSys = nullptr;

	Super::OnNativeDestroy();
}

UNeonDsLogicSubsystem* UNeonDsLogicSubsystem::Get(const UObject* WorldContextObject)
{
	if (UNeonDsScriptSystemMgr* DsScriptSystemMgr = UNeonDsScriptSystemMgr::Get(WorldContextObject))
	{
		return DsScriptSystemMgr->GetNativeNeonDsLogicSys();
	}

	return nullptr;
}

void UNeonDsLogicSubsystem::NeonTick(float DeltaTime)
{
	if (IsDestroyed()) return;
	
	NEON_SDK::neon_poll_once();
}

// 获取当前进程PID的函数
int32 UNeonDsLogicSubsystem::GetCurrentProcessID()
{
	return FPlatformProcess::GetCurrentProcessId();
}

URoomMemberInfoObject* UNeonDsLogicSubsystem::GetRoomMemberInfoById(int64 InId)
{
	if (TObjectPtr<URoomMemberInfoObject>* FoundPtr = RoomMemberInfoMap.Find(InId))
	{
		return FoundPtr->Get();
	}
	return nullptr;
}

NeonDsMemberData* UNeonDsLogicSubsystem::GetDsMemberData(int64 PlayerUUID)
{
	auto Found = MemberDataMap.Find(PlayerUUID);
	return Found;
}


bool UNeonDsLogicSubsystem::GetRoomMemberInfoSkillIdById(int64 PlayerUUID, int32& ReplaceableSkillID, int32& UltimateSkillID)
{
	if (URoomMemberInfoObject* RoomMemberInfo = GetRoomMemberInfoById(PlayerUUID))
	{
		int32 Size = RoomMemberInfo->SizeSlotItemList();
		for (int32 k = 0; k < Size; k++)
		{
			auto SInfo = RoomMemberInfo->GetSlotItemList(k);
			if(SInfo != nullptr)
			{
				//暂时DS用9 10 槽位ID 
				if(SInfo->GetSlotType() == 9)
				{
					UltimateSkillID = SInfo->GetCfgID();
				}
				if(SInfo->GetSlotType() == 10)
				{
					ReplaceableSkillID = SInfo->GetCfgID();
				}
			}	
		}
	}
	else
	{
		return false;
	}

	return true;
}

bool UNeonDsLogicSubsystem::GetRoomMemberInfoWeaponIDById(int64 PlayerUUID, int32& SmallWeaponID, int32& HeavyWeaponID)
{
	if (URoomMemberInfoObject* RoomMemberInfo = GetRoomMemberInfoById(PlayerUUID))
	{
		int32 Size = RoomMemberInfo->SizeSlotItemList();
		for (int32 k = 0; k < Size; k++)
		{
			auto SInfo = RoomMemberInfo->GetSlotItemList(k);
			if (SInfo != nullptr)
			{
				//武器暂时DS用1 2 槽位ID 
				if (SInfo->GetSlotType() == 1)
				{
					SmallWeaponID = SInfo->GetCfgID();
				}
				if (SInfo->GetSlotType() == 2)
				{
					HeavyWeaponID = SInfo->GetCfgID();
				}
			}
		}
	}
	else
	{
		return false;
	}

	return true;
}

bool UNeonDsLogicSubsystem::GetRoomMemberInfoItemIDsById(int64 PlayerUUID, TArray<FDsItemExportData>& ItemIDs)
{
	if (URoomMemberInfoObject* RoomMemberInfo = GetRoomMemberInfoById(PlayerUUID))
	{
		int32 Size = RoomMemberInfo->SizeBagItemList();
		for (int32 k = 0; k < Size; k++)
		{
			auto InventoryItemInfo = RoomMemberInfo->GetBagItemList(k);
			if (InventoryItemInfo != nullptr)
			{
				ItemIDs.Add(FDsItemExportData(InventoryItemInfo->GetItemCfgID(), InventoryItemInfo->GetItemNum(), InventoryItemInfo->GetDurability()));
				NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("UNeonDsLogicSubsystem::GetRoomMemberInfoItemIDsById Data: PlayerUUID=%lld, ItemID=%d , ItemNum =%d, Durability =%d"), PlayerUUID, InventoryItemInfo->GetItemCfgID(), InventoryItemInfo->GetItemNum(), InventoryItemInfo->GetDurability());
			}
		}
	}
	else
	{
		return false;
	}

	return true;

}

void UNeonDsLogicSubsystem::PostLoadMap(const FString& MapName)
{
	auto inst = GetWorld()->GetGameInstance();
	if (CastChecked<UGameInstance>(inst)->IsDedicatedServerInstance() == false)
	{
		return;
	}
	ReceivePostLoadMap(MapName);
}

void UNeonDsLogicSubsystem::OnPullUp()
{
	MemberDataMap.Empty();
	for (const auto& Pair : RoomMemberInfoMap)
	{
		int64 PlayerUUID = Pair.Key;
		NeonDsMemberData NewData = { PlayerUUID, 0.0, 0.0, 0.0, false, false, 0.0 };
		MemberDataMap.Add(PlayerUUID, NewData);
	}

	PullUpTime = GetWorld()->TimeSeconds;

	InitKickPlayerTimer();
}

bool UNeonDsLogicSubsystem::IsPreLoginTooLate(int64 Uin)
{
	auto afterTime = GetWorld()->TimeSeconds - PullUpTime;
	NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->IsPreLoginTooLate, player[%llu], TimeSeconds[%f], PullUpTime[%f], afterTime[%f]"), Uin, GetWorld()->TimeSeconds, PullUpTime, afterTime);

	//if (afterTime > 3600)	//暂时为一小时，策划之后会提多少时间内不登录DS的话，就拒绝登录。修改这个秒数就好
	if (false)
	{
		return true;
	}
	else
	{
		return false;
	}
}

void UNeonDsLogicSubsystem::RequestExit(const FString& CallSite)
{
	NEON_UE_LOG(this, LogNeonDsLogic, Fatal, TEXT("UNeonDsLogicSubsystem::RequestExit, CallSite[%s]"), *CallSite);

	FPlatformMisc::RequestExit(true, *CallSite);
}

// Game --> DSA
void UNeonDsLogicSubsystem::OnPlayerPreLogin(int64 Uin)
{
	// TODO:
	// 记录玩家预登录时间
	auto PreLoginTime = GetWorld()->TimeSeconds;
	NeonDsMemberData* MemberData = GetDsMemberData(Uin);
	if (MemberData)
	{
		MemberData->PreLoginTime = PreLoginTime;
	}
}

void UNeonDsLogicSubsystem::OnPlayerLogin(int64 Uin, ELoginDsResult LoginResult, ALyraPlayerController* Player)
{
	// TODO: 按需要记录很多内容
	if (LoginResult == ELoginDsResult::LDSR_Succeed)
	{
		if (IsValid(Player) && IsValid(Player->GetLyraPlayerState()))
		{
			Player->GetLyraPlayerState()->SetOffline(false);
		}

		SendMsgNtyJoin(Uin);

		auto LoginTime = GetWorld()->TimeSeconds;
		NeonDsMemberData* MemberData = GetDsMemberData(Uin);
		if (MemberData)
		{
			MemberData->LoginTime = LoginTime;
		}
	}

	if (nullptr != Player && IsValid(Player))
	{
		Player->OnClientLogin(LoginResult);
	}

	URoomMemberInfoObject* RoomMemberInfoObject = GetRoomMemberInfoById(Uin);
	if (nullptr == RoomMemberInfoObject)
	{
		// 这里用Error日志吧, 这个流程找不到Room成员, 要分析一下原因
		NEON_UE_LOG(this, LogNeonDsLogic, Error, TEXT("ZLF->Net->OnPlayerLogin, player[%llu] not found in Room"), Uin);
		return;
	}
}

void UNeonDsLogicSubsystem::OnPlayerLogout(int64 Uin, uint32 LogoutReason)
{
	// TODO:
	// 玩家退出, 要告诉gamesvr

	URoomMemberInfoObject* RoomMemberInfoObject = GetRoomMemberInfoById(Uin);
	if (nullptr == RoomMemberInfoObject)
	{
		// 这里用Error日志吧, 这个流程找不到Room成员, 要分析一下原因
		NEON_UE_LOG(this, LogNeonDsLogic, Error, TEXT("ZLF->Net->OnPlayerLogout, player[%llu] not found in Room"), Uin);
		return;
	}

	auto LoginOutTime = GetWorld()->TimeSeconds;
	NeonDsMemberData* MemberData = GetDsMemberData(Uin);
	if (MemberData)
	{
		MemberData->LoginOutTime = LoginOutTime;
	}

	// TODO: 按需要上报很多内容
}

void UNeonDsLogicSubsystem::OnPlayerDisconnected(ALyraPlayerController* Player)
{
	if (IsValid(Player) && IsValid(Player->GetLyraPlayerState()))
	{
		Player->GetLyraPlayerState()->SetOffline(true);

		int64 Uin = Player->GetLyraPlayerState()->GetPlayerUID();

		SendMsgNtyLeave(Uin, int32(EQuitMatchReason::QMR_Offline));

		auto DisconnectTime = GetWorld()->TimeSeconds;
		NeonDsMemberData* MemberData = GetDsMemberData(Uin);
		if (MemberData)
		{
			MemberData->DisconnectTime = DisconnectTime;
		}

		ALyraGameMode* TmpLyraGameMode = Cast<ALyraGameMode>(GetWorld()->GetAuthGameMode());
		if (nullptr == TmpLyraGameMode)
		{
			NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::OnPlayerDisconnected, nullptr == TmpLyraGameMode"));
			return;
		}
		int64 LeaveUid = Uin;
		for (const TPair<int64, TObjectPtr<URoomMemberInfoObject>>& Pair : RoomMemberInfoMap)
		{
			//NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::OnPlayerDisconnected, Key: %s, Value: %d"),*Pair.Key, Pair.Value);
			auto MemberPlayerUid = Pair.Key;
			auto& PbRoomMemberInfo = Pair.Value;
			ALyraPlayerController* MemberLyraPC = TmpLyraGameMode->FindPlayerControllerByUID(MemberPlayerUid);
			if (nullptr == MemberLyraPC || nullptr == PbRoomMemberInfo)
			{
				//NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::OnPlayerDisconnected, nullptr == MemberLyraPC || nullptr == PbRoomMemberInfo, MemberPlayerUid = %llu"), MemberPlayerUid);
				//先离开的玩家，会搜索不到对象，是正常的
				continue;
			}
			auto QuitMatchReason = EQuitMatchReason::QMR_Offline;
			auto EnterStatus = PbRoomMemberInfo->GetEnterStatus();
			//这里刚刚掉线，根据前状态判断离开比赛的原因
			switch (EnterStatus)	//0:未进入DS；1:已进入DS；2:弱网；3:中途离线；4:主动放弃对局
			{
			case 0:
			case 1:
			case 2:
			case 3:
				QuitMatchReason = EQuitMatchReason::QMR_Offline;
			case 4:
				QuitMatchReason = EQuitMatchReason::QMR_Abandon;
			default:
				break;
			}
			MemberLyraPC->OnMemberClientLogout(MemberPlayerUid, LeaveUid, QuitMatchReason);
		}
	}
}

void UNeonDsLogicSubsystem::OnPlayerRelogin(ALyraPlayerController* Player, ELoginDsResult LoginResult)
{
	if (LoginResult != ELoginDsResult::LDSR_Succeed)
	{
		NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::OnPlayerRelogin, LoginResult = %d"), LoginResult);
		return;
	}
	if (IsValid(Player) && IsValid(Player->GetLyraPlayerState()))
	{
		// 1.步骤1: 要先处理一些在线之前的事情
		Player->OnReLoginBegin();

		// 2.步骤2: 这个时候才能设置在线状态
		// 有一些状态是要通过在线状态才能去处理的
		Player->GetLyraPlayerState()->SetOffline(false);

		SendMsgNtyJoin(Player->GetLyraPlayerState()->GetPlayerUID());
	}
}

void UNeonDsLogicSubsystem::HandleDsaPlayerReqQuitMatch(int32 Reason)
{
	// 玩家请求退出, 或者gamesvr直接踢掉等

	//主动退出的话，客户端是发到DS，不需要局外服务器转传到这里。
	//局外服务器要踢人的话，走的是 HandleDsaKickPlayer 
	//此函数暂时看不需要

	ALyraGameMode* TmpLyraGameMode = Cast<ALyraGameMode>(GetWorld()->GetAuthGameMode());
	if (nullptr == TmpLyraGameMode)
	{
		return;
	}

	ALyraPlayerController* LyraPlayerController = nullptr;
	// LyraPlayerController = TmpLyraGameMode->FindPlayerControllerByUID(PBmessage.UID());
	if (nullptr != LyraPlayerController)
	{
		PlayerDropMatch(LyraPlayerController, Reason);
	}
	else 
	{
		// NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::OnPlayerReqQuitMatch, player[%llu] controller not found"), PBMessage.UID());
	}
}

void UNeonDsLogicSubsystem::KickPlayer(int64 Uin, int32 Reason)
{
	ALyraGameMode* TmpLyraGameMode = Cast<ALyraGameMode>(GetWorld()->GetAuthGameMode());
	if (nullptr == TmpLyraGameMode)
	{
		NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::KickPlayer, nullptr == TmpLyraGameMode"));
		return;
	}
	ALyraPlayerController* LyraPlayerController = TmpLyraGameMode->FindPlayerControllerByUID(Uin);
	if (nullptr != LyraPlayerController)
	{
		//int32 Reason = int32(EQuitMatchReason::QMR_Kicked);
		PlayerDropMatch(LyraPlayerController, Reason);
	}
	else
	{
		NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::KickPlayer, player[%llu] controller not found"), Uin);
	}
}

void UNeonDsLogicSubsystem::PlayerDropMatch(ALyraPlayerController* Player, int32 Reason)
{
	// 退出原因Reason, 一定要定义清楚, 到底是什么原因退出
	// 举例子:
	// 1.玩家主动退出
	// 2.DS比赛结束
	// 3.后台强制踢掉
	// 4.检测作弊踢掉
	// 5.其他情况......
	if (IsValid(Player))
	{
		ALyraPlayerState* LyraPlayerState = Player->GetLyraPlayerState();
		if (IsValid(LyraPlayerState))
		{
			OnPlayerDropMatch(Player, Reason);
			OnPlayerLogout(LyraPlayerState->GetPlayerUID(), Reason);

			NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::PlayerDropMatch, player:%lld"), LyraPlayerState->GetPlayerUID());
		}

		if (ShouldFullyCleanUpPlayerWhenDropMatch(Player, Reason))
		{
			FullyCleanUpPlayerWhenDropMatch(Player, Reason);
			AddPlayerToKickingList(Player, Reason, 0.0f);
		}
		else
		{
			AddPlayerToKickingList(Player, Reason, KickPlayerDelayTime);
		}
		
		//这里不需要Close NetConnection, 在AddPlayerToKickingList后,被定时器检查到，然后关闭
	}
}

void UNeonDsLogicSubsystem::OnPlayerDropMatch(ALyraPlayerController* Player, int32 Reason)
{
	// TODO:
	// 发送一些信息到DSA/GameSvr等

	ALyraPlayerState* LyraPlayerState = Player->GetLyraPlayerState();
	if (IsValid(LyraPlayerState))
	{
		auto Uin = LyraPlayerState->GetPlayerUID();
		SendMsgNtyLeave(Uin, Reason);

		NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::OnPlayerDropMatch, player:%lld"), Uin);
	}
}

bool UNeonDsLogicSubsystem::ShouldFullyCleanUpPlayerWhenDropMatch(ALyraPlayerController* Player, int32 Reason)
{
	// 假设游戏都还没开始, 就不能乱踢人, 逻辑会导致不正确
	// TODO: return false;

	return true;
}

void UNeonDsLogicSubsystem::FullyCleanUpPlayerWhenDropMatch(ALyraPlayerController* Player, int32 Reason)
{
	if (IsValid(Player) && IsValid(Player->GetLyraPlayerState()))
	{
		NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::FullyCleanUpPlayerWhenDropMatch, player[%llu]"), Player->GetLyraPlayerState()->GetPlayerUID());
		Player->GetLyraPlayerState()->SetFullyQuitedMatch(true);
		// TODO: 队伍信息要删除, 按照策划的需求完成功能
		
	}
}

void UNeonDsLogicSubsystem::AddPlayerToKickingList(ALyraPlayerController* Player, int32 Reason, float KickDelayTime)
{
	if (IsValid(Player) && IsValid(Player->GetLyraPlayerState()))
	{
		int64 PlayerUUID = Player->GetLyraPlayerState()->GetPlayerUID();
		NeonDsMemberData* MemberData= GetDsMemberData(PlayerUUID);
		if (MemberData == nullptr)
		{
			NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->AddPlayerToKickingList, MemberData == nullptr, PlayerUUID = %llu"), PlayerUUID);
			return;
		}
		if (MemberData->KickTime == 0)
		{
			// 为什么要保存踢掉玩家的一些状态信息???
			// 1.我们在之前或者这里需要先告诉gamesvr已经退出了游戏, 但是我们不能立刻关闭DS上的DS->Client NetConnection, 否则一些信息就不能通过DS -> Client了;
			// 2.为了解决步骤1, 我们需要延迟一些清理NetConnection
			MemberData->KickTime = GetWorld()->TimeSeconds + KickDelayTime;
			Player->QuitMatch(Reason);
			NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->AddPlayerToKickingList, add player[%llu] to kicking list, KickDelayTime[%f], KickTime[%f]"), Player->GetLyraPlayerState()->GetPlayerUID(), KickDelayTime, MemberData->KickTime);
		}
		else {
			// 重复踢除
		}
	}
}

void UNeonDsLogicSubsystem::InitKickPlayerTimer()
{
	NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::InitKickPlayerTimer, start"));

	// 仅在权威端设置定时器
	if (nullptr == GetWorld() || nullptr == GetWorld()->GetAuthGameMode())
	{
		NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::InitKickPlayerTimer, nullptr == GetWorld() || nullptr == GetWorld()->GetAuthGameMode()"));
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(KickPlayerTimerHandle, this, &ThisClass::CheckKickPlayer, KickPlayerTimerDuration, true);

	NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::InitKickPlayerTimer, end"));
}

//开启定时器检测(玩家没多少个, 可以开Tick定时器)
void UNeonDsLogicSubsystem::CheckKickPlayer()
{
	if (nullptr == GetWorld() || nullptr == GetWorld()->GetAuthGameMode())
	{
		return;
	}

	ALyraGameMode* TmpLyraGameMode = Cast<ALyraGameMode>(GetWorld()->GetAuthGameMode());
	if (nullptr == TmpLyraGameMode)
	{
		return;
	}

	//NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("ZLF->Net->UNeonDsLogicSubsystem::CheckKickPlayer"));

	static float LastCheckTime = GetWorld()->TimeSeconds;
	if (GetWorld()->TimeSeconds - LastCheckTime > 1.f)
	{
		LastCheckTime = GetWorld()->TimeSeconds;

		for (auto& Pair : MemberDataMap)
		{
			int64 KickedPlayerUUID = Pair.Key;
			NeonDsMemberData& MemberData = Pair.Value;
			if (MemberData.KickTime > 0 && MemberData.bIsKicked == false)
			{
				if (GetWorld()->TimeSeconds - MemberData.KickTime >= KickPlayerDelayTime)
				{
					OnPlayerLogout(KickedPlayerUUID, int32(EQuitMatchReason::QMR_Kicked));
					MemberData.bIsKicked = true;
					ALyraPlayerController* LyraPlayerController = TmpLyraGameMode->FindPlayerControllerByUID(KickedPlayerUUID);
					if (IsValid(LyraPlayerController) && LyraPlayerController->NetConnection)
					{
						LyraPlayerController->GetNetConnection()->Close();
					}
				}
			}
		}
	}
}

void UNeonDsLogicSubsystem::HandleDsaKickPlayer(int64 Uin, int32 Reason)
{
	KickPlayer(Uin, Reason);
}

void UNeonDsLogicSubsystem::_AllocateSessionId()
{
	check(m_dsa_session_id == 0); // 禁止重复分配
	
	m_dsa_session_id = NEON_SDK::neon_client_init(NoNetThread != 0);
	NEON_SDK::NeonNetEventCallback cb;
	cb.on_connected = [this](uint32_t conn_id) {
		OnConnected(conn_id);
	};
	cb.on_connect_fail = [this](uint32_t conn_id, int errcode) {
		OnConnectFail(conn_id, errcode);
	};
	cb.on_recv = [this](uint32_t conn_id, uint32_t cmd, const char* data, uint32_t len) {
		OnMessage(conn_id, cmd, data, len);
	};
	cb.on_close = [this](uint32_t conn_id) {
		OnClose(conn_id);
	};

	NEON_SDK::neon_register_net_callback(cb, m_dsa_session_id);
}

bool UNeonDsLogicSubsystem::ConnectToGameServer(const FString& InAddr, const int32 InPort)
{
	check(IsInGameThread());
	
	if (IsConnectToGameServer())
	{
		ForceCloseConnectToGameServer();
	}
	
	_AllocateSessionId();
	return NEON_SDK::neon_new_tcp_connect(TCHAR_TO_UTF8(*InAddr), InPort, m_dsa_session_id) != 0;
}

void UNeonDsLogicSubsystem::ForceCloseConnectToGameServer()
{
	if (m_dsa_session_id != 0)
	{
		NEON_SDK::neon_close_connect(m_dsa_session_id, true); // 立即清除回调
	}
	m_dsa_connect_id = 0;
	m_dsa_session_id = 0;
}

bool UNeonDsLogicSubsystem::SendMessage(const int32 cmd, const TArray<uint8>& Datas) const
{
	check(IsInGameThread());

	if (m_dsa_connect_id == 0) {
		NEON_UE_LOG(this, LogNeonDsLogic, Error, TEXT("%hs have't connect, cmd:%d"), __FUNCTION__, cmd);
		return false;
	}

	return NEON_SDK::neon_send_to_server(m_dsa_connect_id, cmd, (const char *)Datas.GetData(), Datas.Num());
}

void UNeonDsLogicSubsystem::OnConnected(uint32_t conn_id)
{
	m_dsa_connect_id = conn_id;
	ReceiveOnConnectEvent(0, TEXT("success"));
}

void UNeonDsLogicSubsystem::OnConnectFail(uint32_t conn_id, int errcode)
{
	m_dsa_connect_id = 0;
	ReceiveOnConnectFailEvent(errcode, TEXT("connetc fail"));
}

void UNeonDsLogicSubsystem::OnClose(uint32_t conn_id)
{
	m_dsa_connect_id = 0;
	ReceiveOnDisConnectEvent(0, TEXT("disconnected"));
}

void UNeonDsLogicSubsystem::OnMessage(uint32_t conn_id, uint32_t cmd, const char* data, uint32_t len)
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	const bool bShowMesgLog = true;
#else
	const bool bShowMesgLog = false;
#endif
	
	TArray<uint8> msg_data((uint8 *)data, len);
	UNeonPacketManager::OnMessage(_CachedPbHelperSys, cmd, msg_data, len, bShowMesgLog);
}
