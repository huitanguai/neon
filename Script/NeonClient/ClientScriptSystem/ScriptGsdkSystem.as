enum EGsdkServiceState
{
	eUnInit,
	eInInit, // 正在初始化
	eInitFailed,
	eInitSucc,
};

enum EServerRegion
{
	eCN = 0, // 国内
	eVA = 1, // 美东
	eSG = 2, // 新加坡
	eUS = 3, // 美国
}

class UScriptGSDKSystem : UNeonGSDKSubsystem
{
	private const bool _bEnableGsdkService = true;		   // 开关：是否启用gsdk服务。
	private bool _bUseGsdkAccountLogin = false;			   // 开关：使用gsdk的账号登录服务
	private const bool _bLogScenePerformanceInDev = false; // 开关:开发环境下纪录场景性能
	private const bool _bLogFramePerformanceInDev = false; // 开关：开发环境下纪录帧率

	// 运行时变量
	private EGsdkServiceState _eCurState = EGsdkServiceState::eUnInit;
	private bool _bRequestSdkLoginOnInitSucc = false;

	UFUNCTION(BlueprintOverride)
	private void OnGameInstanceInit()
	{
		Log("UScriptGSDKSystem, OnGameInstanceInit");
	}

	UFUNCTION(BlueprintOverride)
	private void OnSystemStart(UWorld StartFromWorld)
	{
		Log("UScriptGSDKSystem, OnSystemStart");
		_StartInitGsdkServiceAsync();
	}

	UFUNCTION(BlueprintOverride)
	private void OnSystemShutdown()
	{
		Log("UScriptGSDKSystem, OnSystemShutdown");
	}

	UFUNCTION(BlueprintOverride)
	private void OnGameInstanceDeInit()
	{
		Log("UScriptGSDKSystem, OnGameInstanceDeInit");
	}

	UFUNCTION(BlueprintOverride)
	private void OnFinishInitGSDKService(bool bInitSuccess)
	{
		Log(f"UNeonScriptGSDKSubSystem, OnFinishInitGSDKService, IsSucc:{bInitSuccess}");

		if (!bInitSuccess)
		{
			Error("Gsdk service init failed!");
			_eCurState = EGsdkServiceState::eInitFailed;
		}
		else
		{
			_eCurState = EGsdkServiceState::eInitSucc;

			RequestGraphicLevelInfo();

			// init hades plugin
			FString AppId = this.GetAppID();
			FString DeviceId = this.GetDeviceID();
			UNeonHadesDownloaderSubsystem::Get().InitializeReal(AppId, f"Windows", DeviceId, int(EServerRegion::eCN), true);

			// NeonMisc::DebugMakeCrashForTest("TestGsdkCrashUpload!"); // 测试用，制造crash。
		}

		if (_bRequestSdkLoginOnInitSucc)
		{
			RequestLogin();
		}
	}

	UFUNCTION(BlueprintOverride)
	private void OnUserCloseLoginWnd()
	{
		Warning(f"UNeonScriptGSDKSubSystem.OnUserCloseLoginWnd");
		// todo：玩家取消了gsdk登录，要怎么处理？
	}

	UFUNCTION(BlueprintOverride)
	private void OnFailedToFetchRealNameState(int ErrorCode)
	{
		Warning(f"UNeonScriptGSDKSubSystem.OnFailedToFetchRealNameState, ErrorCode:{ErrorCode}");
		FMsgBoxData ConfirmReInitGsdk;
		ConfirmReInitGsdk.BtnNum = 1;
		ConfirmReInitGsdk.MsgStr = NeonL10N::GetCodeText("Gsdk_SdkInitFailedWhenLogin");
		ConfirmReInitGsdk.ListenerObject = this;
		ConfirmReInitGsdk.Btn1Fuc = n"_OnConfirmToQuitGsdkAndLogin";
		ConfirmReInitGsdk.Btn1Str = NeonL10N::GetCodeText("BtnDesc_ExitGame");
		ConfirmReInitGsdk.OnlyOneType = "ConfirmReInitGsdk";
		ConfirmReInitGsdk.bUseBlur = true;

		BagUtil::ShowMsgBox(ConfirmReInitGsdk);
	}

	UFUNCTION(BlueprintOverride)
	private void OnFinishRequestGraphicLevelInfo(int32 GraphicLevel, bool bIsDataValid)
	{
		Log(f"UNeonScriptGSDKSubSystem, OnFinishRequestGraphicLevelInfo, GraphicLevel:{GraphicLevel}, IsValid:{bIsDataValid}");
	}

	void DebugEnableGsdkAccountLogin(bool bEnable)
	{
		Log(f"DebugEnableGsdkAccountLogin, Old:{_bUseGsdkAccountLogin} -> New:{bEnable}");
		_bUseGsdkAccountLogin = bEnable;
	}

	// 异步过程，首次执行时实测耗时1.5s左右。
	private void _StartInitGsdkServiceAsync()
	{
		Log("UNeonScriptGSDKSubSystem, StartInitGsdkServiceAsync");
		if (_bEnableGsdkService)
		{
			if (_eCurState == EGsdkServiceState::eInitSucc)
				return;
			if (_eCurState == EGsdkServiceState::eInInit)
				return; // 等待上一个异步请求完成

			check(_eCurState == EGsdkServiceState::eUnInit || _eCurState == EGsdkServiceState::eInitFailed);

			_eCurState = EGsdkServiceState::eInInit; // 标记正在初始化

			bool IsPackagedEnv = NeonMisc::IsPackagedEnv();
			if (IsPackagedEnv)						 // 包体环境
			{
				auto GameInfo = Neon::GetGameVersionInfo();
				if (GameInfo.IsDataValid)
				{
					auto VersionNo = GameInfo.GameHeadedCommit;
					RequestInitGSDKService(FString::Format("1.0.{0}", VersionNo), true, true);
				}
				else
				{
					Error(f"异常:包体环境下Neon::GetGameVersionInfo()无法获取有效的GameVersion!");
					RequestInitGSDKService("1.0.0", true, true);
				}
			}
			else																						 // 开发环境
			{
				RequestInitGSDKService("0.0.0", _bLogScenePerformanceInDev, _bLogFramePerformanceInDev); // todo: 获取本地的p4版本号。
			}
		}
	}

	void RequestLogin()
	{
		Log("UNeonScriptGSDKSubSystem, RequestLogin");

		if (_bEnableGsdkService && _bUseGsdkAccountLogin) // sdk账号登录
		{
			if (_eCurState == EGsdkServiceState::eInitSucc)
			{
				// Error("Debug, EGsdkServiceState::eInitSucc");
				ViewUtil::HideWnd(GameMainWndName::LoginChooseServer, true);
				ReqestGsdkAccountLogin(); // gsdk登录
			}
			else if (_eCurState == EGsdkServiceState::eUnInit)
			{
				// Error("Debug, EGsdkServiceState::eUnInit");
				_bRequestSdkLoginOnInitSucc = true;
				_StartInitGsdkServiceAsync();
			}
			else if (_eCurState == EGsdkServiceState::eInInit)
			{
				// 等待
				// Error("Debug, EGsdkServiceState::eInInit");
				_bRequestSdkLoginOnInitSucc = true;
			}
			else if (_eCurState == EGsdkServiceState::eInitFailed)
			{
				// Error("Debug, EGsdkServiceState::eInitFailed");
				//  弹框提示失败，并要求重试
				FMsgBoxData ConfirmReInitGsdk;
				ConfirmReInitGsdk.BtnNum = 1;
				ConfirmReInitGsdk.MsgStr = NeonL10N::GetCodeText("Gsdk_SdkInitFailedWhenLogin");
				ConfirmReInitGsdk.ListenerObject = this;
				ConfirmReInitGsdk.Btn1Fuc = n"_OnConfirmToRetryInitGsdkAndLogin";
				ConfirmReInitGsdk.Btn1Str = NeonL10N::GetCodeText("BtnDesc_Retry");
				ConfirmReInitGsdk.OnlyOneType = "ConfirmReInitGsdk";
				ConfirmReInitGsdk.bUseBlur = true;

				BagUtil::ShowMsgBox(ConfirmReInitGsdk);
			}
		}
		else // 内网登录
		{
			// 关闭其他页面
			auto GameMainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
			GameMainWndMgr.HideWnd(GameMainWndName::CreateRole, true);
			ViewUtil::HideWnd(GameMainWndName::LoginChooseServer, true);

			GameMainWndMgr.ShowWndAsync(GameMainWndName::InternalLogin);
		}
	}

	UFUNCTION()
	private void _OnConfirmToRetryInitGsdkAndLogin()
	{
		Log("UNeonScriptGSDKSubSystem, _OnConfirmToRetryInitGsdkAndLogin");

		_bRequestSdkLoginOnInitSucc = true;
		_StartInitGsdkServiceAsync();
	}

	UFUNCTION()
	private void _OnConfirmToQuitGsdkAndLogin()
	{
		Log("UNeonScriptGSDKSubSystem, _OnConfirmToQuitGsdkAndLogin");
		System::QuitGame(nullptr, EQuitPreference::Quit, false);
	}
}