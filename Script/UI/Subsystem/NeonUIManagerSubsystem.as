class UScriptNeonUIManagerSubsystem : ULyraUIManagerSubsystem
{
	FTimerHandle MainMainHUDCreateHandle;

	bool bIsMainHUDCreate = false;
	bool bOnTaskLineIDChange = false;

	UFUNCTION(BlueprintOverride)
	void OnExperienceLoaded()
	{
		Log("UScriptNeonUIManagerSubsystem : OnExperienceLoaded");
		
		auto ClientSysMgr = UNeonClientSysMgr::Get();
		if(ClientSysMgr.UIMgr.bCreateShooterHUDByUMGExt) // 使用新ui框架时跳过旧的逻辑。
		{
			return;
		}

		
		if(IsValid(GetActivatableWidgetFormLayer(GameplayTags::UI_Layer_Game)) && ClientSysMgr.NetConnectSys != nullptr)
		{
			OnMainHUDLayoutCreate();
		}
		else
		{
			System::ClearAndInvalidateTimerHandle(MainMainHUDCreateHandle);
			MainMainHUDCreateHandle = System::SetTimer(this, "CheackMainMainHUDCreate", 0.1f, true);
		}
	}

	void OnReceiveInitTaskLineID(int32 TaskLineID)
	{
		Log(f"UScriptNeonUIManagerSubsystem : OnReceiveInitTaskLineID, TaskLineID:{TaskLineID}");
		bOnTaskLineIDChange = true;
		_TryRestoreTaskData();
	}

	UFUNCTION()
	void CheackMainMainHUDCreate()
	{
		auto ClientSysMgr = UNeonClientSysMgr::Get();
		if(IsValid(GetActivatableWidgetFormLayer(GameplayTags::UI_Layer_Game)) && ClientSysMgr.NetConnectSys != nullptr)
		{
			System::ClearAndInvalidateTimerHandle(MainMainHUDCreateHandle);
			OnMainHUDLayoutCreate();
		}
	}	

	UFUNCTION(BlueprintOverride)
	void OnMainHudAddedToList()
	{
		Log("UScriptNeonUIManagerSubsystem : OnMainHudAddedToList");
		//OnMainHUDLayoutCreate();
	}

	void OnMainHUDLayoutCreate()
	{
		bool bInLobby = UNeonClientSysMgr::Get().IsInLobbySceneNow();
		Log(f"UScriptNeonUIManagerSubsystem : OnMainHUDLayoutCreate:{bInLobby}");
		UHUDMgr HUDMgr = UHUDMgr::Get();
        if(IsValid(HUDMgr))
        {
			HUDMgr.OnMainHUDLayoutCreate();
		}

		if (UNeonClientSysMgr::Get().IsInLobbySceneNow())
		{	
			TaskUtil::SetTaskStage(ETaskStage::Other);

			//临时方案：第一次没有登录信息走登录流程，后面直接进入游戏大厅界面
			auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
			if(!LoginSys.IsFinishLogin())
			{
				//根据模式走内网还是公网
				UNeonLoginModeChoose::Get().AutoLoginToGameServer();
			}
			else
			{
				ViewUtil::HideWnd(GameMainWndName::CreateRole);
				ViewUtil::HideWnd(GameMainWndName::InternalLogin);
				ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
			}
		}else
		{
			TaskUtil::SetTaskStage(ETaskStage::PreStart);
			bIsMainHUDCreate = true;
			_TryRestoreTaskData();
		}
	}


	private void _TryRestoreTaskData()
	{
		if (!bIsMainHUDCreate || !bOnTaskLineIDChange)
		{
			return;
		}

		FString LevelName = Gameplay::GetCurrentLevelName();
		//这里需要等局外传进来的TaskLineID同步到客户端，再进行任务UI的初始化。
		if (TaskUtil_ST::IsTaskMap())
		{
			UTaskDataProvider::Get().ShowTaskView();
		}

		bOnTaskLineIDChange = false;
	}
};