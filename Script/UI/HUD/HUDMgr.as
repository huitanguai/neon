//用来处理和管理创建HUD的各个事件

class UHUDMgr : UScriptWorldSubsystem
{

    TArray<FGameplayMessageListenerHandle> HandleList;

    bool IsGameOver = false;

    TWeakObjectPtr<UCommonActivatableWidget> UIGameLayerMainHUD = nullptr;

    private FGameplayTag CurrrentReSpawnChannel;
    private FLyraVerbMessage CurrentReSpawnPayload;

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        System::SetTimerForNextTick(this, "Init");
        IsGameOver = false;
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        ClearMessageEvent();
    }

    void ClearMessageEvent()
    {
        for(auto KeyValue : HandleList)
        {
            UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
            if(IsValid(MessageSubsystem)) MessageSubsystem.UnregisterListener(KeyValue);
        }
        HandleList.Empty();
    }
    
    UFUNCTION()
    void Init()
    { 
        if(Neon::IsClientOrStandalone(GetWorld()))
        {
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnDeathStarted",FLyraVerbMessage()));
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_OnDeathFinished,this,n"OnDeathFinished",FLyraVerbMessage()));
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Respawn_Duration ,this,n"RespawnDuration", FLyraVerbMessage()));
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Respawn_SelectTeammatePoint ,this,n"RespawnDuration", FLyraVerbMessage()));//选队友复活倒计时改为加载地块
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Respawn_Complete ,this,n"RespawnComplete", FLyraVerbMessage()));
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Respawn_ZeroResume ,this,n"OnZeroResumeDuration", FLyraVerbMessage()));
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_TaskOver, this, n"TaskOverEvent", FTaskOverMsg()));
        }
    }

    void OnMainHUDLayoutCreate()
    {
        GetUIGameLayerMainHUD();
    }

    //死亡开始事件
    UFUNCTION()
    void OnDeathStarted(FGameplayTag GameTag,FLyraVerbMessage Message)
    {

        APlayerController PC = Gameplay::GetGameInstance().GetFirstLocalPlayerController();
        if(!IsValid(PC)) return;
        ALyraPlayerState SLPS = Cast<ALyraPlayerState>( PC.PlayerState);
        if(!IsValid(SLPS)) return;
        int64 SelfPlayerUID = SLPS.GetPlayerUID();
        ALyraCharacter LC = Cast<ALyraCharacter>(Message.Instigator);
        if(!IsValid(LC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(LC.GetLyraPlayerState());
        if(!IsValid(LPS)) return;
        int64 PlayerUID = LPS.GetPlayerUID();
        CheckMainHUDIsVisible();
        if(SelfPlayerUID == PlayerUID)  ViewUtil::ShowWnd(GameMainWndName::Hud_PlayerDeath);
        
    }


    //死亡完成事件
    UFUNCTION()
    void OnDeathFinished(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        APlayerController PC = Gameplay::GetGameInstance().GetFirstLocalPlayerController();
        if(!IsValid(PC)) return;
        ALyraPlayerState SLPS = Cast<ALyraPlayerState>( PC.PlayerState);
        if(!IsValid(SLPS)) return;
        int64 SelfPlayerUID = SLPS.GetPlayerUID();
        ALyraCharacter LC = Cast<ALyraCharacter>(Message.Instigator);
        if(!IsValid(LC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(LC.GetLyraPlayerState());
        if(!IsValid(LPS)) return;
        int64 PlayerUID = LPS.GetPlayerUID();
        if(SelfPlayerUID == PlayerUID)  ViewUtil::HideWnd(GameMainWndName::Hud_PlayerDeath);
    }

    //复活事件-加载地图
    UFUNCTION()
    void RespawnDuration(FGameplayTag Channel, const FLyraVerbMessage& Payload)
    {   
        if(IsGameOver) return;
        ViewUtil::HideWnd(GameMainWndName::ZeroResumeHUD);
        CurrrentReSpawnChannel = Channel;
        CurrentReSpawnPayload = Payload;
        ShowResurrectionWidget();
    }

    //复活事件-流程完成
    UFUNCTION()
    void RespawnComplete(FGameplayTag Channel, const FLyraVerbMessage& Payload)
    {
        if(IsGameOver) return;
        APlayerController PC = Gameplay::GetGameInstance().GetFirstLocalPlayerController();
        if(!IsValid(PC)) return;
        ALyraPlayerState SLPS = Cast<ALyraPlayerState>( PC.PlayerState);
        if(!IsValid(SLPS)) return;
        int64 SelfPlayerUID = SLPS.GetPlayerUID();
        ALyraCharacter LC = Cast<ALyraCharacter>(Payload.Instigator);
        if(!IsValid(LC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(LC.GetLyraPlayerState());
        if(!IsValid(LPS)) return;
        int64 PlayerUID = LPS.GetPlayerUID();
        if(SelfPlayerUID != PlayerUID) return;
        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(IsValid(UIMgr))
        {
            ViewUtil::HideWnd(GameMainWndName::LargeMapPanel);
            CheckMainHUDIsVisible();
            // UIMgr.HideWidget(FName("Hud_PlayerDeath"), true);
            ViewUtil::HideWnd(GameMainWndName::Hud_PlayerDeath);
        }
    }

    //复活事件-归零补偿开始
    UFUNCTION()
    void OnZeroResumeDuration(FGameplayTag Channel, const FLyraVerbMessage& Payload)
    {
        if(IsGameOver) return;
        UZeroResumeWndData WidgetData = Cast<UZeroResumeWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::ZeroResumeHUD));
        WidgetData.Payload = Payload;
        ViewUtil::ShowWnd(GameMainWndName::ZeroResumeHUD);
    }

    //任务完成事件
    UFUNCTION()
    void TaskOverEvent(FGameplayTag GameTag,FTaskOverMsg Message)
    {
        IsGameOver = true;
        ClearMessageEvent();
        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(IsValid(UIMgr))
        {
            // UIMgr.HideWidget(FName("Hud_PlayerDeath"), true);
            ViewUtil::HideWnd(GameMainWndName::Hud_PlayerDeath);
            ViewUtil::HideWnd(GameMainWndName::Hud_PlayerLowHealth);
            ViewUtil::HideWnd(GameMainWndName::Hud_PlayerFall);
            ViewUtil::HideWnd(GameMainWndName::LargeMapPanel);
            UIMgr.OnGameOver();
        }
    }


    //保障处理
    void CheckMainHUDIsVisible()
    {
       UCommonActivatableWidget UIGameLayer = GetUIGameLayerMainHUD();
        
        if(!ViewUtil::GetActive(UIGameLayer))
        {
            Log("UHUDMgr : CheckMainHUDIsVisable Set MainHUD  SelfHitTestInvisible!!!!!");
            ViewUtil::SetActive(UIGameLayer,true);
        }
    }


    UCommonActivatableWidget GetUIGameLayerMainHUD()
    {
        if(UIGameLayerMainHUD.IsValid())
        {
            return UIGameLayerMainHUD.Get();
        }
        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(!IsValid(UIMgr))
        {
            return nullptr;
        }

        UIGameLayerMainHUD = UIMgr.GetActivatableWidgetFormLayer(GameplayTags::UI_Layer_Game);

        return UIGameLayerMainHUD.Get();
    }

    UFUNCTION()
    void ShowResurrectionWidget()
    {
        FOnFinishAsyncCreateAndShowGameMainWnd WndCallback;
        WndCallback.BindUFunction(this,n"OnLargeMapPanelWndCreated");
       ViewUtil::ShowWndBack(GameMainWndName::LargeMapPanel, WndCallback);
    }

    UFUNCTION()
    void OnLargeMapPanelWndCreated(UWndBase Wnd)
    {
        UNeonLargeMapPanelWnd LargeMapPanelWnd = Cast<UNeonLargeMapPanelWnd>(Wnd);
        if(LargeMapPanelWnd != nullptr)
        {
            LargeMapPanelWnd.ResurrectionWnd.CurrrentReSpawnChannel = CurrrentReSpawnChannel;
            LargeMapPanelWnd.ResurrectionWnd.CurrentReSpawnPayload = CurrentReSpawnPayload;
            LargeMapPanelWnd.Show();
            LargeMapPanelWnd.SetCurrentMapWidgetState(false);
        }
    }
}