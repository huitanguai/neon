namespace ClientReConnectUtils
{
	// 网络重连后，账号静默登录成功时。
	void OnFinishSlientReLoginAfterNetworkReConnect()
	{
		// 登录已经完成的前提下出现网络断线，网络重连成功后账号静默登录成功时走到此处。

		auto bIsInLobbyScene = UNeonClientSysMgr::Get().IsInLobbySceneNow();

		if (bIsInLobbyScene)
		{
			ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_SuccReConnectToGameServer"));
		}

		// todo: 因为网络断开，丢包导致的客户端可能会卡住的恢复逻辑补充在此处。
	}

	struct FReturnToLoginWndParam
	{

	}

	void RequestLogoutAndReturnToLoginWnd(FText Reason)
	{
		Warning(f"RequestLogoutAndReturnToLoginWnd,Reason:{Reason}");

		auto ClientSysMgr = UNeonClientSysMgr::Get();

		bool IsInLobbySceneNow = ClientSysMgr.IsInLobbySceneNow();
		if(!IsInLobbySceneNow) 
		{
			check(false); // 暂时只允许在局外场景中才能退回到登录选服界面
			return;
		}

		ClientSysMgr.LoginSys.ForceLogout();		  // 账号登出
		ClientSysMgr.NetConnectSys.ForceDisconnect(); // 网络断开

		// 删除所有ui
		ClientSysMgr.UIMgr.DestroyAllWnd(true, true);

		ClientSysMgr.UIMgr.GetLayerFlipMgr().CancelAllFlipActions("RequestLogoutAndReturnToLoginWnd");

		// 销毁所有ScriptSystem
		ClientSysMgr.RequestDestroyAllScriptSystem();

		UBagMgr::Get().ClearMsgBoxData();

		// 其他GameInstanceSubSystem处理在此处。

		// 广播消息
		FReturnToLoginWndParam Param;
		UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_System_ReturnToLoginWnd, Param);

		// 重建所有ScriptSystem
		ClientSysMgr.RequestRegisterAllScriptSystem();

		// 回到登录界面
		UNeonLoginModeChoose::Get().AutoLoginToGameServer();

		if (!Reason.IsEmpty())
		{
			FMsgBoxData ConfirmKickoutReason;
			ConfirmKickoutReason.BtnNum = 1;
			ConfirmKickoutReason.MsgStr = Reason;

			BagUtil::ShowMsgBox(ConfirmKickoutReason);
		}
	}
}