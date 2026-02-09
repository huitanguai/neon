
class UNeonOnlineSubsystemAS : UNeonOnlineSubsystem
{
	private FString _CachedServerIp;
	private int32 _CachedServerPort;

	// 代替枚举
	private const int8 ConnectState_UnConnect = 1;
	private const int8 ConnectState_Connected = 2;
	private const int8 ConnectState_DisConnect = 3;

	private int8 _CurConnectState = ConnectState_UnConnect;
	private bool _bIsWaiting = false; // 当前是否在等待新建连接or重新连接

	private FTimerHandle _Tick2TryReConnect;

	UFUNCTION(BlueprintOverride)
	void OnPostInit()
	{
		Log("UNeonOnlineSubsystemAS::OnPostInit");
	}

	UFUNCTION(BlueprintOverride)
	void OnPreDestroy()
	{
		ForceDisconnect();
	}

	void ConnectToGameServer(FString IpAddr, int32 Port)
	{
		if (_bIsWaiting)
		{
			Error("Repeat request connect to game server, please wait last request finish!!!");
			return;
		}

		// 如果已经链接成功，则先断开。每次都做重连操作,方便状态管理。
		if(IsConnected2GameServer())
		{
			ForceDisconnect(); 
		}		
		
		auto bSucc = StartConnectToGameServer(IpAddr, Port);
		Log(f"ConnectToGameServer, ip:{IpAddr}:{Port}, StartSucc:{bSucc}");
		if (bSucc)
		{
			_CachedServerIp = IpAddr.TrimStartAndEnd();
			_CachedServerPort = Port;
		}
		else
		{
			_bIsWaiting = false;
			Error(f"ConnectToGameServer, 异常，目标地址(ip:{IpAddr}:{Port})非法或者网络异常，无法发起连接请求!");
			ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_CannotConnectToGameServer"));
		}
	}

	private void _CancelReConnectTick()
	{
		System::ClearAndInvalidateTimerHandle(_Tick2TryReConnect);
	}

	void ForceDisconnect()
	{
		Log(f"UNeonOnlineSubsystemAS, ForceDisconnect");
		_CurConnectState = ConnectState_UnConnect;
		_bIsWaiting = false;
		_CancelReConnectTick();

		CloseTcpConnect();
	}

	UFUNCTION(BlueprintOverride)
	private void OnConnectSucc()
	{
		Log(f"UNeonOnlineSubsystemAS, OnConnectSuccess");

		_CurConnectState = ConnectState_Connected;
		_bIsWaiting = false;
		_CancelReConnectTick();

		UNeonClientSysMgr::Get().LoginSys.OnSuccConnectToGameServer();
	}

	// 新建链接失败
	UFUNCTION(BlueprintOverride)
	private void OnConnectFail(int ErrorCode)
	{
		Warning(f"UNeonOnlineSubsystemAS, OnConnectFail, ErrorCode:{ErrorCode}");
		_bIsWaiting = false;
		if (_CurConnectState == ConnectState_UnConnect)
		{
			Error(f"【初始链接】GameServer服务器(ip:{_CachedServerIp}:{_CachedServerPort})失败!");
			ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_CannotConnectToGameServer"));
		}
		else if (_CurConnectState == ConnectState_DisConnect)
		{
			_OnReConnectFailed();
		}
	}

	// 现有的链接报错断开
	UFUNCTION(BlueprintOverride)
	private void OnDisConnect(int ErrorCode)
	{
		Warning(f"UNeonOnlineSubsystemAS, OnDisconnect, Errcode:{ErrorCode}");

		if (!_bIsWaiting)
		{
			if (_CurConnectState == ConnectState_Connected)
			{
				auto bIsInLobbyScene = UNeonClientSysMgr::Get().IsInLobbySceneNow();
				Warning(f"GameServer(ip:{_CachedServerIp}:{_CachedServerPort})的网络连接突发报错，视为进入断线状态。当前是否在大厅场景（局外):{bIsInLobbyScene}");

				_CurConnectState = ConnectState_DisConnect;
				if (bIsInLobbyScene) // 在局外
				{
					ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_DisconnectToGameServer"));
				}

				// 首次断开，开启一次自动重连
				_TryReConnect();
			}
		}
	}

	UFUNCTION()
	private void _OnReConnectFailed()
	{
		_bIsWaiting = false;

		Error(f"【重连】GameServer服务器(ip:{_CachedServerIp}:{_CachedServerPort})失败!");
		if (UNeonClientSysMgr::Get().IsInLobbySceneNow())
		{
			// 在局外重连失败时，则弹框确认是否继续尝试重连
			FMsgBoxData ConfirmDisconect;
			ConfirmDisconect.BtnNum = 2;
			ConfirmDisconect.MsgStr = NeonL10N::GetCodeText("Mesg_ConfirmReConnectToGameServer");
			ConfirmDisconect.ListenerObject = this;
			ConfirmDisconect.Btn1Fuc = n"_TryReConnect";
			ConfirmDisconect.Btn1Str = NeonL10N::GetCodeText("BtnDesc_ReConnect");

			ConfirmDisconect.Btn2Fuc = n"_ReturnToLoginWnd";
			ConfirmDisconect.Btn2Str = NeonL10N::GetCodeText("BtnDesc_BackToLoginWnd");
			ConfirmDisconect.OnlyOneType = "ReConnectToGameServer";
			ConfirmDisconect.bUseBlur = true;

			BagUtil::ShowMsgBox(ConfirmDisconect);
		}
		else
		{
			// 局内的话，tick继续尝试重连，没有ui表现。
			_CancelReConnectTick();

			_Tick2TryReConnect = System::SetTimerByName(this, n"_TryReConnect", 2.0f, true);
		}
	}

	UFUNCTION()
	private void _TryReConnect()
	{
		_bIsWaiting = true;
		auto bSucc = StartConnectToGameServer(_CachedServerIp, _CachedServerPort);
		Log(f"_TryReConnect, ip:{_CachedServerIp}:{_CachedServerPort}, StartSucc:{bSucc}");
		if (!bSucc) // 重连立即失败
		{
			_bIsWaiting = false;
			_CancelReConnectTick();
			Warning(f"_TryReConnect, 异常，目标地址(ip:{_CachedServerIp}:{_CachedServerPort})非法或者网络异常，无法发起连接请求, Tick延迟重试!");

			auto bIsInLobbyScene = UNeonClientSysMgr::Get().IsInLobbySceneNow();
			if (bIsInLobbyScene)
			{
				_Tick2TryReConnect = System::SetTimerByName(this, n"_OnReConnectFailed", 0.1f, false); // mesgbox有缺陷，无法连续弹框
			}
			else
			{
				_Tick2TryReConnect = System::SetTimerByName(this, n"_TryReConnect", 2.0f, true);
			}
		}
	}

	UFUNCTION()
	private void _ReturnToLoginWnd()
	{
		ClientReConnectUtils::RequestLogoutAndReturnToLoginWnd(FText());
	}
}
