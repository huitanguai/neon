// Neon项目，客户端上的所有的ScriptSystem的管理器，也是客户端上的脚本业务逻辑的入口�
class UNeonClientSysMgr : UNeonClientScriptSystemMgr
{
    const FString DefaultLobbyMapName = "L_SplashScreen";

    // 当前是否处于局外大厅场�    
    private bool _bIsInLobbyScene = false;
    
    // 当前游戏是否是从大厅场景启动的。从大厅场景启动会有完整的登录流程，（editor环境下）从其他地图直接play则会跳过很多流程�   
    private bool _bIsGameStartFromLobbyScene = false;

    UScriptGSDKSystem GsdkSys = nullptr;

    UNeonLoginMgrSubSystem LoginSys = nullptr;

    UPROPERTY(Transient)
    UNeonUIMgr UIMgr = nullptr;

    UPROPERTY(Transient)
    UGameMainWndMgr GameMainWndMgr = nullptr;

    UPROPERTY(Transient)
    UNeonOnlineSubsystemAS NetConnectSys = nullptr;

    UPROPERTY(Transient)
    UNeonEquipmentSubsystem NeonEquipmentSys = nullptr;

    UPROPERTY(Transient)
    UNeonRoomMgrSubSystem NeonRoomMgrSys = nullptr;

    UPROPERTY(Transient)
    UNeonDepotDataSubsystem NeonDepotSys = nullptr;

    UPROPERTY(Transient)
    UNeonCharDataSubSystem NeonCharDataSys = nullptr;

    UPROPERTY(Transient)
    ULoginServerMgrSubSystem NeonLoginServerSys = nullptr;

    UPROPERTY(Transient)
    UNeonCombatPrePackSubsystem NeonCombatPrePackSys = nullptr;

    // 商城数据管理系统
    UShopDataSystem ShopDataSys = nullptr;

    // 天赋数据管理系统
    UTalentDataSystem TalentDataSys = nullptr;

    URecordDataSystem RecordDataSystem = nullptr;

    UPROPERTY(Transient)
    UNeonShoppingCartSubsystem NeonShoppingCartSys = nullptr;

    UPROPERTY(Transient)
    UNeonUltimateSubsystem NeonUltimateSys = nullptr;

    UPROPERTY(Transient)
    UNeonRoleDataSubsystem NeonRoleSkillDataSys = nullptr;
    
    UPROPERTY(Transient)
    UGameServerCheatMgrSubsystem GameServerCheatSys = nullptr;

    // 统一处理ui对象对游戏数据的监听/回调逻辑
    UUIDataObserveSystem UIDataObserveSys = nullptr;

    UNeonSceneSubSystem SceneSys = nullptr;

    ULyraGameInstance GameInstance = nullptr;
    ULyraGameViewportClient GameViewportClient = nullptr;

    UNeonGameMainHudTipMgr HudTipMgr = nullptr;
    
    UNeonFriendMgrSubsystem FriendMgrSys = nullptr;

    UNeonWeaponDataSubsystem NeonWeaponDataSys = nullptr;

    UNeonChatSystem NeonChatSys = nullptr;

    UAwardConfigSubSystem AwardSubSystem = nullptr;
    
    UNeonItemTrackingSystem NeonItemTrackSys = nullptr;

    UNeonProductionSubSystem NeonProductionSys = nullptr;

    UJumpSystemMgr JumpSystemMgr = nullptr;

    UNeon3DModelShowASSubSystem Neon3DModelShowSys = nullptr;

    UPCGMapDataMgr PcgMapDataMgr = nullptr;

	UFUNCTION(BlueprintOverride)
	private void OnGameInstanceInit()
	{
        // 客户端启动时的回调，首帧，此时场景资源等大部分资源都尚未就绪!
		Log("UNeonClientSysMgr::OnGameInstanceInit()");

        CppCallAsProxy = NewObject(this, UScriptClientCppCallAs);

        auto DTLoadSys = UDTAccessSystem::Get();
        DTLoadSys.InitLoadAllData(FSoftObjectPath("/Game/Gameplay/DataTable/DT_AllData.DT_AllData"));

        _InitCulture();
	}

	UFUNCTION(BlueprintOverride)
	private void OnScriptSystemMgrStart(const UWorld StartFromWorld) // ps:WorldInitializedActors时会走到此处�	
    {
        System::ExecuteConsoleCommand("CommonUI.SupportMultiUserInput 0");
        System::ExecuteConsoleCommand("CommonUI.AutoFlushPressedKeys 1"); // 交互模式切换成UI Only时自动FlushPressedKeys

        GameInstance = Cast<ULyraGameInstance>(Gameplay::GetGameInstance());
        check(IsValid(GameInstance));

        GameViewportClient = Cast<ULyraGameViewportClient>(GameViewportFunc::GetGameViewportClient(this));
        check(IsValid(GameViewportClient)); 

        GsdkSys = UScriptGSDKSystem::Get();
        check(IsValid(GsdkSys));

        FString CurLevelName = StartFromWorld.GetName().ToString();
        _bIsInLobbyScene = CurLevelName.MatchesWildcard(DefaultLobbyMapName);
        _bIsGameStartFromLobbyScene = IsInLobbySceneNow();

		Log(f"UNeonClientSysMgr::OnScriptSystemMgrStart(), CurLevelPath:{StartFromWorld.GetName().ToString()}, IsLobbyScene:{_bIsInLobbyScene}");

        RequestRegisterAllScriptSystem(); // 显示要求注册所有的sub system.

        // 注册全局交互事件
        check(!GameViewportClient.OnReceiveInputEventOnViewport.IsBound());
        GameViewportClient.OnReceiveInputEventOnViewport.BindUFunction(this, n"_OnReceiveInputEventOnViewport");

        // 服务器列表发�        
        if (_bIsGameStartFromLobbyScene)
		{
			auto manager = UNeonDiscoverServerManager::Get();
			manager.DiscoverServices();
		}

        // 注意：此时由于PlayerController还未创建，因此不能使用UISys进行创建窗口�	
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreWorldBeginPlay(UWorld NewMapWorld) // 切换场景且WorldPreBeginPlay时走到此处�    
    {
        auto NewMapPath = NewMapWorld.GetPathName();
        _OnWorldChanged(NewMapWorld.GetName().ToString());

        Log(f"ClientScriptSystemMgr::OnPreWorldBeginPlay, NewWorld:{NewMapWorld.GetName()}, bIsInLobbyScene:{_bIsInLobbyScene}");

        UIMgr.OnPreBeginPlayInWorld();
    }

    UFUNCTION(BlueprintOverride)
    private void OnPostWorldEndPlay(UWorld PendingRemoveWorld)
    {
        Log(f"ClientScriptSystemMgr::OnPostWorldEndPlay, OldWorld:{PendingRemoveWorld.GetName()}");
    }

    UFUNCTION(BlueprintOverride)
	private void OnRequestRegisterAllScriptSystem()
	{
		// 注意SubScriptSystem之间的顺序，顺序创建，逆序销毁!!
        auto PbMesgDispatchHelper = NewObject(this, UNeonPbMesgHandleSubSystem);
        RegisterAndInitSubScriptSystem(n"PbMesgDispatchHelper", PbMesgDispatchHelper, EScriptSysType::ePbHelperSys);

        NetConnectSys = NewObject(this, UNeonOnlineSubsystemAS);
        RegisterAndInitSubScriptSystem(n"NeonOnline", NetConnectSys, EScriptSysType::eClientOnlineSys);

        SceneSys = NewObject(this, UNeonSceneSubSystem);
        RegisterAndInitSubScriptSystem(n"SceneSys", SceneSys);

        LoginSys = NewObject(this, UNeonLoginMgrSubSystem);
        RegisterAndInitSubScriptSystem(n"LoginSys", LoginSys, EScriptSysType::eLoginSys);

        NeonCharDataSys = NewObject(this, UNeonCharDataSubSystem);
        RegisterAndInitSubScriptSystem(n"CharData", NeonCharDataSys);

        NeonEquipmentSys = NewObject(this, UNeonEquipmentSubsystem);
        RegisterAndInitSubScriptSystem(n"NeonEquipment", NeonEquipmentSys);

        NeonDepotSys = NewObject(this, UNeonDepotDataSubsystem);
        RegisterAndInitSubScriptSystem(n"NeonDepot", NeonDepotSys);

        NeonRoomMgrSys = NewObject(this, UNeonRoomMgrSubSystem);
        RegisterAndInitSubScriptSystem(n"NeonRoomMgr", NeonRoomMgrSys);

        NeonLoginServerSys = NewObject(this, ULoginServerMgrSubSystem);
        RegisterAndInitSubScriptSystem(n"NeonLoginServerSys", NeonLoginServerSys);

        NeonCombatPrePackSys = NewObject(this, UNeonCombatPrePackSubsystem);
        RegisterAndInitSubScriptSystem(n"NeonCombatPrePackSys", NeonCombatPrePackSys);
        
        NeonShoppingCartSys = NewObject(this, UNeonShoppingCartSubsystem);
        RegisterAndInitSubScriptSystem(n"NeonShoppingCartSys", NeonShoppingCartSys);

        ShopDataSys = NewObject(this, UShopDataSystem);
        RegisterAndInitSubScriptSystem(n"ShopDataSys", ShopDataSys);

        TalentDataSys = NewObject(this, UTalentDataSystem);
        RegisterAndInitSubScriptSystem(n"TalentDataSys", TalentDataSys);
        
        RecordDataSystem = NewObject(this, URecordDataSystem);
        RegisterAndInitSubScriptSystem(n"RecordDataSystem", RecordDataSystem);

        NeonUltimateSys = NewObject(this, UNeonUltimateSubsystem);
        RegisterAndInitSubScriptSystem(n"NeonUltimateSys", NeonUltimateSys);

        GameServerCheatSys = NewObject(this, UGameServerCheatMgrSubsystem);
        RegisterAndInitSubScriptSystem(n"GameServerCheatSys", GameServerCheatSys);

        UIDataObserveSys = NewObject(this, UUIDataObserveSystem);
        RegisterAndInitSubScriptSystem(n"UIDataObserveSys", UIDataObserveSys);

        HudTipMgr = NewObject(this, UNeonGameMainHudTipMgr);
        RegisterAndInitSubScriptSystem(n"HudTipMgr", HudTipMgr);

        FriendMgrSys = NewObject(this, UNeonFriendMgrSubsystem);
        RegisterAndInitSubScriptSystem(n"FriendMgrSys", FriendMgrSys);

        NeonWeaponDataSys = NewObject(this, UNeonWeaponDataSubsystem);
        RegisterAndInitSubScriptSystem(n"NeonWeaponDataSys", NeonWeaponDataSys);

        NeonChatSys = NewObject(this, UNeonChatSystem);
        RegisterAndInitSubScriptSystem(n"NeonChatSys", NeonChatSys);

        AwardSubSystem = NewObject(this, UAwardConfigSubSystem);
        RegisterAndInitSubScriptSystem(n"AwardSubSystem", AwardSubSystem);

        NeonItemTrackSys = NewObject(this, UNeonItemTrackingSystem);
        RegisterAndInitSubScriptSystem(n"NeonItemTrackSys", NeonItemTrackSys);

        NeonProductionSys = NewObject(this, UNeonProductionSubSystem);
        RegisterAndInitSubScriptSystem(n"NeonProductionSys", NeonProductionSys);

        NeonRoleSkillDataSys = NewObject(this, UNeonRoleDataSubsystem);
        RegisterAndInitSubScriptSystem(n"NeonRoleSkillDataSys", NeonRoleSkillDataSys);

        JumpSystemMgr = NewObject(this, UJumpSystemMgr);
        RegisterAndInitSubScriptSystem(n"JumpSystemMgr", JumpSystemMgr);

        PcgMapDataMgr = NewObject(this, UPCGMapDataMgr);
        RegisterAndInitSubScriptSystem(n"PcgMapDataMgr", PcgMapDataMgr);

        Neon3DModelShowSys = NewObject(this, UNeon3DModelShowASSubSystem);
        RegisterAndInitSubScriptSystem(n"Neon3DModelShowSys", Neon3DModelShowSys, EScriptSysType::e3DModelShowSys);
	}

    UFUNCTION(BlueprintOverride)
    private void OnRequestDestroyAllScriptSystem()
    {
        NetConnectSys = nullptr;
        SceneSys = nullptr;
        LoginSys = nullptr;
        NeonEquipmentSys = nullptr;
        NeonDepotSys = nullptr;
        NeonRoomMgrSys = nullptr;
        NeonCharDataSys = nullptr;
        NeonLoginServerSys = nullptr;
        NeonCombatPrePackSys = nullptr;
        NeonShoppingCartSys = nullptr;
        ShopDataSys = nullptr;
        NeonUltimateSys = nullptr;
        GameServerCheatSys = nullptr;
        UIDataObserveSys = nullptr;
        HudTipMgr = nullptr;
        NeonWeaponDataSys = nullptr;
        NeonChatSys = nullptr;
        AwardSubSystem = nullptr;
        NeonItemTrackSys = nullptr;
        NeonProductionSys = nullptr;
        NeonRoleSkillDataSys = nullptr;
        JumpSystemMgr = nullptr;
        Neon3DModelShowSys = nullptr;
        PcgMapDataMgr = nullptr;
    }

    UFUNCTION(BlueprintOverride)
    private void OnScriptSystemMgrShutdown()
    {
        if(IsValid(UIMgr))
        {
            UIMgr.ShutdownUISystem();
        }

        RequestDestroyAllScriptSystem();

        if(IsValid(GameViewportClient))
        {
            GameViewportClient.OnReceiveInputEventOnViewport.Clear();
        } 
        
        Log("UNeonClientSysMgr::OnScriptSystemMgrShutdown()");
    }

    // 查询当前是否处于大厅场景�    
    bool IsInLobbySceneNow() const
    {
        return _bIsInLobbyScene;  
    }

    // 查询游戏play时是否是从大厅场景启动的（从大厅场景启动会有登录流程�    
    bool IsGameStartFromLobbyScene() const
    {
        return _bIsGameStartFromLobbyScene;
    }

    private void _OnWorldChanged(const FString& NewMapName)
    {
        if(NewMapName.MatchesWildcard(DefaultLobbyMapName)) // 局外场�        
        {
            _bIsInLobbyScene = true;
            System::ExecuteConsoleCommand("r.RayTracing.Enable 1"); // 局外场景开光追�            
            System::ExecuteConsoleCommand("CommonUI.AlwaysShowCursor 1"); // 局外场景不隐藏鼠标
            System::ExecuteConsoleCommand("r.SeparateTranslucencyScreenPercentage 100");
            System::ExecuteConsoleCommand("r.LobbyScalability.Enable 1"); // 开启大厅场景的专用画质设置

            GameViewportFunc::SetMouseLockMode(this, EMouseLockMode::LockAlways);
			GameViewportFunc::SetMouseCaptureMode(this, EMouseCaptureMode::CapturePermanently);
			GameViewportFunc::SetHideCursorDuringCapture(this, false);
        }
        else
        {
            _bIsInLobbyScene = false;
            System::ExecuteConsoleCommand("r.RayTracing.Enable 0"); 
            System::ExecuteConsoleCommand("CommonUI.AlwaysShowCursor 0"); 
            System::ExecuteConsoleCommand("r.SeparateTranslucencyScreenPercentage 80");
            System::ExecuteConsoleCommand("r.LobbyScalability.Enable 0"); // 关闭大厅场景的专用画质设置
            
            GameViewportFunc::SetMouseLockMode(this, EMouseLockMode::LockAlways);
			GameViewportFunc::SetMouseCaptureMode(this, EMouseCaptureMode::CapturePermanently);
			GameViewportFunc::SetHideCursorDuringCapture(this, true);
        }

        // hexingyuan 1.7 版本临时处理，因为PCG图目前不兼容WaterZone插件�所以PCG的地图先取消Water的渲染功�        
        if (NewMapName.StartsWith("PCG_"))
        {
            System::ExecuteConsoleCommand("r.Water.SingleLayer 0");
            System::ExecuteConsoleCommand("r.LWC.ShowWaterMesh 1");
            System::ExecuteConsoleCommand("r.Lumen.ScreenProbeGather.ScreenTraces.HZBTraversal 0");
        }
        else
        {
            // 默认是unset setbyconsole�           
            System::ExecuteConsoleCommand("unsetcvar r.Water.SingleLayer");
            System::ExecuteConsoleCommand("unsetcvar r.LWC.ShowWaterMesh");
            System::ExecuteConsoleCommand("unsetcvar r.Lumen.ScreenProbeGather.ScreenTraces.HZBTraversal");
        }
        
    }

    UFUNCTION()
    private bool _OnReceiveInputEventOnViewport(FInputDeviceId DeviceID, FKey Key, EInputEvent Event)
    {
        bool bRet = false; // 返回值为True代表Handle此Event，否则就是UnHandle�
        if(Key == EKeys::Escape && Event ==  EInputEvent::IE_Pressed)
        {
            GameMainWndMgr.ShowWndAsync(GameMainWndName::PauseMenu);

            bRet = true;

            Log(f"ClientScriptSystemMgr._OnReceiveInputEventOnViewport, Key:{Key.ToString()}, RetIsHandle:{bRet}");
        }

        return bRet;
    }

    private void _InitCulture()
    {
        auto GameSupportCultures = Internationalization::GetLocalizedCultures(true, false, false, false);
        auto CurCulture = Internationalization::GetCurrentCulture();
        auto GameNativeCultrue = Internationalization::GetNativeCulture(ELocalizedTextSourceCategory::Game);
        Log(f"XXXXXXXXXXX UpdateCulture, GameNativeCulture:{GameNativeCultrue}, CurCulture:{CurCulture}");
    }



}
