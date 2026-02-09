
struct FS2CModifyPlayerNameMsgData
{
	int32 ErrorCode;
	FString NickName;
};

// 登录system。
class UNeonLoginMgrSubSystem : UNeonLoginSubsystem
{
	private bool _bHasFinishInitGameInfo = false;

	bool IsFinishLogin()
	{
		return _bHasFinishInitGameInfo;
	}

	// 业务逻辑要求账号强制下线退出登录。
	void ForceLogout()
	{
		Log(f"UNeonLoginMgrSubSystem.ForceLogout");

		_bHasFinishInitGameInfo = false;
		ForceKickoutAccountLoginState();
	}

	void OnSuccConnectToGameServer()
	{
		auto ClientSysMgr = UNeonClientSysMgr::Get();
		auto bOldIsFinishLogin = ClientSysMgr.LoginSys.IsFinishLogin();
		if (ClientSysMgr.IsInLobbySceneNow())
		{
			if (!bOldIsFinishLogin)
			{
				UNeonClientSysMgr::Get().GsdkSys.RequestLogin(); // 登录
			}
			else
			{
				// 链接状态下网络连接成功，其实是网络重连成功了，因此客户端需要走ReLogin流程。
				auto MesgObj = NewObject(this, UC2SReconnectLoginMsgObject);
				MesgObj.SetPlayerUUID(ClientSysMgr.LoginSys.PlayerUUID);
				MesgObj.SetInnerToken(ClientSysMgr.LoginSys.ReLoginToken);
				ClientGameUitls::SendPbMesgToGameServer(MesgObj);
			}
		}
		else
		{
			//【局内】链接状态下网络连接成功，其实是网络重连成功了，因此客户端需要走ReLogin流程，尝试恢复与GameServer的通信。
			auto MesgObj = NewObject(this, UC2SReconnectLoginMsgObject);
			MesgObj.SetPlayerUUID(ClientSysMgr.LoginSys.PlayerUUID);
			MesgObj.SetInnerToken(ClientSysMgr.LoginSys.ReLoginToken);
			ClientGameUitls::SendPbMesgToGameServer(MesgObj);
		}

	}

	void OnReceiveInternalLoginMesgResponseMesg(US2CInternalAccountLoginMsgObject MesgObj)
	{
		auto ErrCode = MesgObj.GetErrorCode();
		if (ErrCode == 0)
		{
			bool bHasCreateRoleInAccount = MesgObj.HasCreatedRoleInfo();
			if (bHasCreateRoleInAccount)
			{
				auto RoleInfo = MesgObj.MutableCreatedRoleInfo();
				SetPlayerUUIDInClient(RoleInfo.GetPlayerUUID());
				SetPlayerNameInClient(RoleInfo.GetPlayerName());

				auto RoleInitData = MesgObj.MutableRoleInitInfo();
				auto InitHeroCfgID = RoleInitData.GetCharacterConfigID();
				UNeonClientSysMgr::Get().NeonCharDataSys.SetInitHeroCfgID(InitHeroCfgID);
				UNeonClientSysMgr::Get().NeonRoleSkillDataSys.SetInitHeroCfgID(InitHeroCfgID);

				auto InnerToken = MesgObj.GetInnerToken();
				ReLoginToken = InnerToken;

				Log(f"内网账号登录成功, AccountID:{AccountUUID}, PlayerUUID:{PlayerUUID}, PlayerName:{PlayerName}, HeroCfgID:{InitHeroCfgID}, InnerToken:{InnerToken}");
			}

			_OnFinishAccountLogin(bHasCreateRoleInAccount);
		}
		else
		{
			Error(f"internal login failed, ErrCode:{ErrCode} Mesg:{MesgObj.SerializeToJsonString()}");
			_HandleLoginErrorEvent(ErrCode);
			return;
		}
	}

	void OnReceiveGsdkAccountLoginMesgResponseMesg(US2CAccountLoginMsgObject MesgObj)
	{
		auto ErrCode = MesgObj.GetErrorCode();
		if (ErrCode == 0)
		{
			bool bHasCreateRoleInAccount = MesgObj.HasCreatedRoleInfo();
			if (bHasCreateRoleInAccount)
			{
				auto RoleInfo = MesgObj.MutableCreatedRoleInfo();
				SetPlayerUUIDInClient(RoleInfo.GetPlayerUUID());
				SetPlayerNameInClient(RoleInfo.GetPlayerName());

				auto RoleInitData = MesgObj.MutableRoleInitInfo();
				auto InitHeroCfgID = RoleInitData.GetCharacterConfigID();
				UNeonClientSysMgr::Get().NeonCharDataSys.SetInitHeroCfgID(InitHeroCfgID);
				UNeonClientSysMgr::Get().NeonRoleSkillDataSys.SetInitHeroCfgID(InitHeroCfgID);

				auto InnerToken = MesgObj.GetInnerToken();
				ReLoginToken = InnerToken;

				Log(f"gsdk账号登录成功, AccountID:{AccountUUID}, PlayerUUID:{PlayerUUID}, PlayerName:{PlayerName}, HeroCfgID:{InitHeroCfgID}, InnerToken:{InnerToken}");
			}

			// sdk账号登录后数据上报
			OnPlayerFinishLoginWithSdk(FString("0"));

			_OnFinishAccountLogin(bHasCreateRoleInAccount);
		}
		else
		{
			Error(f"gsdk accouont login failed, ErrCode:{ErrCode} Mesg:{MesgObj.SerializeToJsonString()}");
			_HandleLoginErrorEvent(ErrCode);
			return;
		}
	}

	void OnReceiveReconnectLoginMesg(US2CReconnectLoginMsgObject MesgObj)
	{
		Log(f"OnReceiveReconnectLoginMesg, Mesg:{MesgObj.SerializeToJsonString()}");
		auto ErrCode = MesgObj.GetErrorCode();
		auto bInLobbyScene = UNeonClientSysMgr::Get().IsInLobbySceneNow();

		if (ErrCode == 0) // 重登录成功
		{
			ReLoginToken = MesgObj.GetInnerToken();

			ClientReConnectUtils::OnFinishSlientReLoginAfterNetworkReConnect();
		}
		else
		{
			ReLoginToken = FString();		 // 重置token。
			_bHasFinishInitGameInfo = false; // 标记已经是未登录状态。

			if (bInLobbyScene)
			{
				Warning("玩家在局内时，网络重连成功，但GameServer服务器拒绝了账号重登. 则清理游戏状态，并强制把玩家踢回选服登录界面。");
				// 用innertoken重连失败，必须走重新登录流程
				ClientReConnectUtils::RequestLogoutAndReturnToLoginWnd(NeonL10N::GetCodeText("Mesg_RejectReConnectByGameServer"));
			}
			else
			{
				Warning("玩家在局内时，GameServer服断线重新，网络重连成功，但服务器拒绝了账号重登. 暂时不做特殊处理，等待玩家从局内回到局外时，需要重走重新登录流程");
			}
		}
	}

	void ForceExitGameWithReasonCode(int32 ErrCode)
	{
        Warning(f"UNeonLoginMgrSubSystem, OnReceiveKickoutMesg, Code:{ErrCode}");

		// 收到强制下线协议时，强行退游戏。
		GameViewportFunc::SetIgnoreGameInput(this, true); // 立即终止键盘输入
		auto PC = Gameplay::GetPlayerController(0);
		if(IsValid(PC))
		{
			EnhancedInput::FlushPlayerInput(PC);
		}

		FMsgBoxData ForceExitGame;
		ForceExitGame.BtnNum = 1;
		ForceExitGame.ListenerObject = this;
		ForceExitGame.Btn1Str = NeonL10N::GetCodeText("BtnDesc_ExitGame");
		ForceExitGame.Btn1Fuc = n"_OnConfirmToExitGame";
		ForceExitGame.bUseBlur = true;

        if (ErrCode == UProtoErrorCode::OtherDeviceLogin())
		{
			Warning(f"UNeonLoginMgrSubSystem.ForceExitGameWithReasonCode:被顶号，强制下线");
			ForceExitGame.MsgStr = NeonL10N::GetCodeText("KickoutReason_AccountLoginInOtherDevice");
		}
		else if (ErrCode == UProtoErrorCode::AdminKickOut())
		{
			Warning(f"UNeonLoginMgrSubSystem.ForceExitGameWithReasonCode:被服务器强制踢下线");
			ForceExitGame.MsgStr = NeonL10N::GetCodeText("KickoutReason_AdminForceKickOut");
		}
		else if (ErrCode == UProtoErrorCode::ServerMaintenance())
		{
			Warning(f"UNeonLoginMgrSubSystem.ForceExitGameWithReasonCode:服务器维护，强制下线");
			ForceExitGame.MsgStr = NeonL10N::GetCodeText("KickoutReason_ServerMaintance");
		}
		else
		{
			Error(f"异常:未处理的Kickout ErrorCode:{ErrCode}");
		}

		
		BagUtil::ShowMsgBox(ForceExitGame);
	}

	UFUNCTION()
	private void _OnConfirmToExitGame()
	{
		System::QuitGame(nullptr, EQuitPreference::Quit, false);
	}

	private void _HandleLoginErrorEvent(int32 ErrorCode)
	{
		if (ErrorCode == UProtoErrorCode::AlreadyLogin())
		{
			ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Login_AccountAlreadyLogin"));
		}
		else
		{
			ClientGameUitls::ShowErrorCodeTip(ErrorCode);
		}
	}

	void OnReceiveCreateRoleResponseMesg(US2CCreateAccountRoleMsgObject MesgObj)
	{
		auto ErrCode = MesgObj.GetErrorCode();
		if (ErrCode != 0)
		{
			if (ErrCode == UProtoErrorCode::NickNameExists())
			{
				ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_NickNameAlreadyExists"));
			}
			Error(f"UNeonLoginMgrSubSystem::OnReceiveCreateRoleResponse, 创建角色失败，ErrCode:{ErrCode} Mesg:{MesgObj.SerializeToJsonString()}");
			return;
		}

		auto NewRoleInfo = MesgObj.MutableNewRoleInfo();
		auto NewPlayerUUID = NewRoleInfo.GetPlayerUUID();
		SetPlayerUUIDInClient(NewPlayerUUID);

		auto NewPlayerName = NewRoleInfo.GetPlayerName();
		SetPlayerNameInClient(NewPlayerName);

		auto DefaultHeroCfgID = MesgObj.MutableRoleInitInfo().GetCharacterConfigID();
		UNeonClientSysMgr::Get().NeonCharDataSys.SetInitHeroCfgID(DefaultHeroCfgID);
		UNeonClientSysMgr::Get().NeonRoleSkillDataSys.SetInitHeroCfgID(DefaultHeroCfgID);

		auto InnerToken = MesgObj.GetInnerToken();
		ReLoginToken = InnerToken;

		Log(f"OnReceiveCreateRoleResponse, 创建角色成功， CurAccountID:{AccountUUID}, PlayerUUID:{NewPlayerUUID}, PlayerName:{NewPlayerName}, DefaultHeroCfgID:{DefaultHeroCfgID}, InnerToken:{InnerToken}");

		_OnFinishPlayerLogin();
	}

	private void _OnFinishAccountLogin(bool HasCreatedRole)
	{
		if (HasCreatedRole)
		{
			_OnFinishPlayerLogin();
		}
		else
		{
			ViewUtil::HideWnd(GameMainWndName::InternalLogin, true);

			auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
			MainWndMgr.ShowWndAsync(GameMainWndName::CreateRole);
		}
	}

	private void _OnFinishPlayerLogin()
	{
		// 玩家登录完成，此时AccountUUID和PlayerUUID都已经正确赋值。
		UNeonLocalDataMgrSubSystem::Get().SetAccountAndRoleID(AccountUUID, PlayerUUID);

		UNeonClientSysMgr::Get().PcgMapDataMgr.LoadCachedDataOnPlayerLogin();

		RequestGameInfo();
	}

	private void RequestGameInfo()
	{
		auto ClientSysMgr = UNeonClientSysMgr::Get();

		// 请求玩家数据
		ClientSysMgr.NeonCharDataSys.RequestAllPlayerInitData();

		// 请求已拥有角色数据
		ClientSysMgr.NeonRoleSkillDataSys.RequestRoleMsg();

		// 仓库物品列表请求
		UNeonDepotDataSubsystem DepotDataMgr = ClientSysMgr.NeonDepotSys;
		if (IsValid(DepotDataMgr))
			DepotDataMgr.RequestInitDepotItemList();

		// 战备背包列表请求
		UNeonCombatPrePackSubsystem CombatPrePackMgr = ClientSysMgr.NeonCombatPrePackSys;
		if (IsValid(CombatPrePackMgr))
			CombatPrePackMgr.RequestInitAllCombatPreItemList();

		// 初始获取装备栏信息
		UNeonEquipmentSubsystem EquipmentMgr = ClientSysMgr.NeonEquipmentSys;
		if (IsValid(EquipmentMgr))
			EquipmentMgr.InitRequestSlotList();

		// 初始获取商城数据
		ClientSysMgr.ShopDataSys.RequestShopInitDataFromServer();

		// 请求好友数据
		ClientSysMgr.FriendMgrSys.InitRequestFriendList();

		// 开始接收世界频道的聊天数据
		ClientSysMgr.NeonChatSys.OnCSChatSetWorldChannelReq(1);

		// 初始获取战略技能列表
		UNeonUltimateSubsystem UltimateMgr = ClientSysMgr.NeonUltimateSys;
		if (IsValid(UltimateMgr))
			UltimateMgr.RequestUltimateList();
		
		// 请求任务数据
		UTaskSystemMgr::Get().RequestTaskListReadMsg();

		// 请求追踪数据
		ClientSysMgr.NeonItemTrackSys.RequestCSTraceSysReq();

		// 放在最后，告知服务器，角色登录需要的数据都已经请求完毕!
		// 放在最后，告知服务器，角色登录需要的数据都已经请求完毕!
		// 放在最后，告知服务器，角色登录需要的数据都已经请求完毕!
		auto MsgObject = Cast<UC2SFinishSyncRoleInitDataMsgObject>(NewObject(this, UC2SFinishSyncRoleInitDataMsgObject));
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	void OnFinishRequestGameInfo()
	{
		_bHasFinishInitGameInfo = true;

		auto ClientMgrSys = UNeonClientSysMgr::Get();
		if (ClientMgrSys.IsInLobbySceneNow())
		{
			// 角色登录需要的数据服务器已经全部回包，可以进入游戏了。
			ViewUtil::HideWnd(GameMainWndName::CreateRole, true);
			ViewUtil::HideWnd(GameMainWndName::InternalLogin, true);
			ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
			ClientMgrSys.NeonChatSys.SwitchChatView(EChatViewType::InLobby, true);

			// 查询是否还有残留的对局信息。
			UNeonRoomMgrSubSystem RoomMgr = ClientMgrSys.NeonRoomMgrSys;
			if (IsValid(RoomMgr))
				RoomMgr.RequestC2SQueryRoomListMsg();
		}
	}
}