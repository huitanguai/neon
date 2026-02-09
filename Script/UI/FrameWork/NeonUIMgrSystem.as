event void FOnViewportSizeChangedEvent(FVector2D NewViewportSize, float32 NewDpiScale);

class UNeonUIMgr : UUIMgrSystem
{
	const bool bCreateShooterHUDByUMGExt = true; // 开关。是否使用旧式的NeonUIManagerSubSystem的创建Shooter HUD的逻辑。
	private const bool _bSupportStartFromOtherScene = true;
	private FVector2D _CachedViewportSize;
	private float32 _CachedDpiScale = 1.0f;
	private bool _bIsFirstTime = true;
	private bool _bReceivedTaskLineIDFromServer = false;
	private bool _bIsUISystemStarted = false;

	FOnViewportSizeChangedEvent OnViewportResizedEvent;

	UFUNCTION(BlueprintOverride)
	private void OnGameInstanceInit()
	{
		Log("UNeonUIMgr::OnGameInstanceInit()");

		if (bCreateShooterHUDByUMGExt)
		{
			System::ExecuteConsoleCommand("Debug.EnableAddHUDWidgetByLyraGameFeatureAction 0");
		}
		else
		{
			System::ExecuteConsoleCommand("Debug.EnableAddHUDWidgetByLyraGameFeatureAction 1");
		}

		System::ExecuteConsoleCommand("Slate.EnableTooltips 0"); // 关闭引擎自带的tooltip功能，节省性能。
	}

	UFUNCTION(BlueprintOverride)
	private void OnSystemStart()
	{
		Log("UNeonUIMgr::OnSystemStart() UI系统初始化完成，可以开始执行创建窗口的功能。");

		auto ClientSysMgr = UNeonClientSysMgr::Get();
		ClientSysMgr.UIMgr = this;
		ClientSysMgr.GameMainWndMgr = GetGameMainWndMgr();
		check(IsValid(ClientSysMgr.GameMainWndMgr));

		_CachedViewportSize = WidgetLayout::GetViewportSize();
		_CachedDpiScale = WidgetLayout::GetViewportScale();
		Log(f"UNeonUIMgr::OnSystemStart() init ViewportSize:{_CachedViewportSize}, init DpiScale:{_CachedDpiScale}");

		_bIsUISystemStarted = true;
		_UpdateTaskUIShowState();
	}

	UFUNCTION(BlueprintOverride)
	private void OnSystemShutdown()
	{
		Log("UNeonUIMgr::OnSystemShutdown()");

		OnViewportResizedEvent.Clear();

		auto ClientSysMgr = UNeonClientSysMgr::Get();
		if (IsValid(ClientSysMgr))
		{
			ClientSysMgr.UIMgr = nullptr;
			ClientSysMgr.GameMainWndMgr = nullptr;
		}
	}

	UFUNCTION(BlueprintOverride)
	private void OnViewportResized(FVector2D NewViewportSize, float32 NewDPIScale)
	{
		_CachedViewportSize = NewViewportSize;
		_CachedDpiScale = NewDPIScale;
		Log(f"UNeonUIMgr::OnViewportResized() new ViewportSize:{_CachedViewportSize}, new DpiScale:{_CachedDpiScale}, XXXX:{WidgetLayout::GetViewportScale()}");

		OnViewportResizedEvent.Broadcast(_CachedViewportSize, _CachedDpiScale);
	}

	void OnPreBeginPlayInWorld()
	{
		if (!IsInWorkingState())
		{
			Error("UIMgr system当前不处于WorkingState，无法工作!");
			return;
		}

		if (_bIsFirstTime)
		{
			_bIsFirstTime = false;
			_InitUIOnGameStart();
		}
		else
		{
			_OnPostChangeMap();
		}
	}

	

	private void _UpdateRootWidgetInputConfig()
	{
		if (!IsInWorkingState())
			return;

		bool bIsInLobbyScene = UNeonClientSysMgr::Get().IsInLobbySceneNow();

		FUIInputConfig NewConfig = FUIInputConfig();
		NewConfig.InputMode = ECommonInputMode::All;
		NewConfig.MouseCaptureMode = bIsInLobbyScene ? EMouseCaptureMode::NoCapture : EMouseCaptureMode::CapturePermanently;
		NewConfig.MouseLockMode = EMouseLockMode::LockAlways;
		NewConfig.bHideCursorDuringViewportCapture = bIsInLobbyScene ? false : true;
		GetLayerMgr().UpdateRootWidgetInputConfig(NewConfig);
	}

	private void _InitUIOnGameStart()
	{
		if (!IsInWorkingState())
			return;

		auto ClientSysMgr = UNeonClientSysMgr::Get();
		bool bIsGameStartFromLobbyScene = ClientSysMgr.IsGameStartFromLobbyScene();

		_UpdateRootWidgetInputConfig();

		if (bCreateShooterHUDByUMGExt)
		{
			if (bIsGameStartFromLobbyScene)
			{
				TaskUtil::SetTaskStage(ETaskStage::Other);

				// 打开选服登录界面
				UNeonLoginModeChoose::Get().AutoLoginToGameServer();
			}
			else if (_bSupportStartFromOtherScene && !NeonMisc::IsPackagedEnv())
			{
				Warning(f"【测试环境】编辑器环境下Play，显示ShooterHUD!");

				ClientSysMgr.GameMainWndMgr.ShowWndAsync(GameMainWndName::ShooterHUD);
			}
		}
	}

	private void _OnPostChangeMap()
	{
		auto ClientSysMgr = UNeonClientSysMgr::Get();
		bool bIsGameStartFromLobbyScene = ClientSysMgr.IsGameStartFromLobbyScene();
		bool bIsInLobbyScene = ClientSysMgr.IsInLobbySceneNow();

		_UpdateRootWidgetInputConfig();

		if (bCreateShooterHUDByUMGExt)
		{
			if (!bIsInLobbyScene) // 进入局内
			{
				ClientSysMgr.GameMainWndMgr.ShowWndAsync(GameMainWndName::ShooterHUD);

				TaskUtil::SetTaskStage(ETaskStage::PreStart);
			}
			else if (bIsGameStartFromLobbyScene) // 局内退回到大厅场景(局外)
			{
				TaskUtil::SetTaskStage(ETaskStage::Other);

				auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
				if (!LoginSys.IsFinishLogin())
				{
					ClientReConnectUtils::RequestLogoutAndReturnToLoginWnd(NeonL10N::GetCodeText("Mesg_DisconnectToGameServer"));
				}
				else
				{
					ViewUtil::HideWnd(GameMainWndName::CreateRole, true);
					ViewUtil::HideWnd(GameMainWndName::InternalLogin, true);
					ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
				}
			}
		}
	}

	void OnReceiveInitTaskLineID(int32 TaskLineID)
	{
		Log(f"UNeonUIMgr : OnReceiveInitTaskLineID, TaskLineID:{TaskLineID}");

		_bReceivedTaskLineIDFromServer = true;
		_UpdateTaskUIShowState();
	}

	private void _UpdateTaskUIShowState() // 要等待
	{
		auto ClientSysMgr = UNeonClientSysMgr::Get();
		if (IsValid(ClientSysMgr))
		{
			if (_bReceivedTaskLineIDFromServer && _bIsUISystemStarted)
			{
				// 这里需要等局外传进来的TaskLineID同步到客户端，再进行任务UI的初始化。
				if (TaskUtil_ST::IsTaskMap())
				{
					UTaskDataProvider::Get().ShowTaskView();
				}
			}
		}
	}
}