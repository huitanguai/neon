struct FEnableWeatherSoundEffectsParam
{
    UPROPERTY()
    bool bValue1;

    UPROPERTY()
    bool bValue2;

    FEnableWeatherSoundEffectsParam(bool InbValue)
    {
        bValue1 = InbValue;
    }

    FEnableWeatherSoundEffectsParam(bool InbValue1, bool InbValue2)
    {
        bValue1 = InbValue1;
        bValue2 = InbValue2;
    }
}

struct FStartVideoParam
{
    UPROPERTY()
    bool bValue;

    FName MediaTag;

    FStartVideoParam(bool InbValue,FName InMediaTag)
    {
        bValue = InbValue;
        MediaTag = InMediaTag;
    }
}

UCLASS()
class UStartVideo : UWndBase
{
    UButton BtnJump;

    UImage Image_1;

    bool NeonAIPOI = false;
    bool SoundFlag = false;
    bool ShowCloseBtn = false;

    bool bWaitBindKey = false;

    FName CurMediaTag;

    bool bPendingEnsureVideoStarted = false;
    float EnsureVideoStartedRemainTime = 0.0f;


    const FName _TickTag_StartVideo = n"StartVideo";



    UFUNCTION(BlueprintOverride)
    protected void OnCreated()
    {
        BtnJump = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnJump"));
        Image_1 = Cast<UImage>(UMGWidget.FindChildWidget(n"Image_1"));
        
    }


    UFUNCTION()
    void SetData(FName InMediaTag)
    {
        CurMediaTag = InMediaTag;
        bPendingEnsureVideoStarted = false;
        EnsureVideoStartedRemainTime = 0.0f;
        UWorld World = GetWorld();
        Log("StartVideo:InputkeyFuc start");
        // if(IsValid(World))
        // {
        //     APlayerController PC = World.GetGameInstance().GetFirstLocalPlayerController(World);
        //     ANeonPlayerController NPC = IsValid(PC) ? Cast<ANeonPlayerController>(PC) : nullptr;
        //     if(IsValid(NPC))
        //     {
        //         NPC.OnInputKeyDelegate.AddUFunction(this, n"InputkeyFuc");
        //         Log("StartVideo:InputkeyFuc AddUFunction");
        //     }
        // }

        ANeonPlayerController PlayerController = TaskUtil::GetPlayerController();
        if(PlayerController != nullptr)
        {
            TaskUtil::BindKey(this,n"InputkeyFuc");
            Log("StartVideo:InputkeyFuc AddUFunction 1");
        }else
        {
            bWaitBindKey = true;
        }
        
        bool bAutoSkipCG = false;
        UGMMgr::Get().GetAutoSkipCG(bAutoSkipCG);
        if(!Neon::IsTest() && !bAutoSkipCG)
        {
            UMediaSource MediaSource = UVideoMgr::Get().GetMediaSourceByTag(InMediaTag);
            if(!MediaSource.IsValid_())
            {
                Log(f"StartVideo:SetData media not found, hide. Tag:{InMediaTag}");
                ViewUtil::HideWnd(GameMainWndName::StartVideo);
                return;
            }

            // 使用全局 UVideoMgr 播放视频，并在结束时回调 OnEndReachedHandle
            UVideoMgr::Get().PlayMediaByTagWithCallBack(InMediaTag, Image_1, false, this, n"OnEndReachedHandle");
            bPendingEnsureVideoStarted = true;
            EnsureVideoStartedRemainTime = 1.0f;

            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Sound_EnableWeatherSoundEffects, FEnableWeatherSoundEffectsParam(false));
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_UI_Startvideo, FStartVideoParam(true,InMediaTag));
            if(InMediaTag == MediaTagName::EnterLevel)
            {
                NeonAIPOI = true;
                TagToMenu();
            }
        }
        else
        {
            ViewUtil::HideWnd(GameMainWndName::StartVideo);
        }
        
        UMGWidget.bIsFocusable = true;
        UMGWidget.SetFocus();
        UMGWidget.SetKeyboardFocus();
        SoundFlag = true;

        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/PV_Start.PV_Start"));
        AkGameplay::PostEvent(Event, nullptr, 0);
        BtnJump.OnClicked.AddUFunction(this, n"OnClickButton");
        ViewUtil::SetActive(BtnJump,false);

        UVideoMgr::Get().bIsPlayVideo = true;

        TaskUtil::SetTaskStage(ETaskStage::Video);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        auto TickMgr = GetOrCreateTickContainer();    //创建 TickContainer
        TickMgr.UnRegisterTick(_TickTag_StartVideo);    //先取消注册
        TickMgr.RegisterTick(_TickTag_StartVideo, 0, FOnCommonTickFired(this, n"Tick")); // 第二个参数是触发的时间间隔，0是默认的每帧触发


        auto ThisWndData = Cast<UStartVideoWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData.MediaTag);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Neon::SetConsoleVariableBoolForce("r.RayTracing.Enable", false);
        APlayerController PC = HUDUtil::GetLocalPC(UMGWidget);
        ANeonPlayerController NPC = IsValid(PC) ? Cast<ANeonPlayerController>(PC) : nullptr;
        if(IsValid(NPC))
        {
            NPC.OnInputKeyDelegate.Unbind(this, n"InputkeyFuc");
        }

        SoundFlag = false;
        // 使用全局视频管理器关闭媒体
        UVideoMgr::Get().CloseMedia();

        UNeonMusicSubsystem::Get().PlayCurrentBackgroundMusic();

        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Sound_EnableWeatherSoundEffects, FEnableWeatherSoundEffectsParam(true, true));
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_UI_Startvideo, FStartVideoParam(false,CurMediaTag));

        if(CurMediaTag == MediaTagName::EnterLevel)
        {
            ULocalPlayer LocalPlayer =  Gameplay::GetGameInstance().GetFirstGamePlayer();
            if(IsValid(LocalPlayer))
            {
                UScripNeonPlayerMusicSubsystem LocalMusicSubsystem = UScripNeonPlayerMusicSubsystem::Get(LocalPlayer);
                if(IsValid(LocalMusicSubsystem))
                {
                    LocalMusicSubsystem.DoStartLevel();
                }
            }

            // UTaskComponent TP = Neon::GetTaskComponent(Gameplay::GetPlayerController(0));
            // UGameTaskComponent TaskComp = IsValid(TP) ? Cast<UGameTaskComponent>(TP) : nullptr;
            // if(IsValid(TaskComp))
            //     TaskComp.StartTaskTime_Server();
            //UTaskMgr::Get().SetNeonAIPOIActorActive(true);
            TagToDefault();
            TaskUtil::SetTaskStage(ETaskStage::Task);
            UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/PV_Stop.PV_Stop"));
            AkGameplay::PostEvent(Event, nullptr, 0);
        }else if(CurMediaTag == MediaTagName::EndTask|| CurMediaTag == MediaTagName::FailEndTask)
        {
            TaskUtil::SetTaskStage(ETaskStage::EndUI);
        }

        BtnJump.OnClicked.Unbind(this, n"OnClickButton");
        UVideoMgr::Get().bIsPlayVideo = false;
    }

    UFUNCTION()
    void OnEndReachedHandle()
    {
        ViewUtil::HideWnd(GameMainWndName::StartVideo);
    }

    UFUNCTION()
    void TagToDefault()
    {
        ULocalPlayer LocalPlayer = UCommonUIExtensions::GetLocalPlayerFromController(Gameplay::GetPlayerController(0));
        TArray<FGameplayTag> Tags;
        Tags.Add(GameplayTags::InputMode_Menu);
        Neon::RemoveTagFromInputMode(LocalPlayer, Tags, FModifyContextOptions());

        TArray<FGameplayTag> Tags2;
        Tags2.Add(GameplayTags::EnhancedInput_Modes_Default);
        Neon::AddTagToInputMode(LocalPlayer, Tags2, FModifyContextOptions());
    }

    UFUNCTION()
    void TagToMenu()
    {
        ULocalPlayer LocalPlayer = UCommonUIExtensions::GetLocalPlayerFromController(Gameplay::GetPlayerController(0));
        TArray<FGameplayTag> Tags;
        Tags.Add(GameplayTags::EnhancedInput_Modes_Default);
        Neon::RemoveTagFromInputMode(LocalPlayer, Tags, FModifyContextOptions());

        TArray<FGameplayTag> Tags2;
        Tags2.Add(GameplayTags::InputMode_Menu);
        Neon::AddTagToInputMode(LocalPlayer, Tags2, FModifyContextOptions());
    }

    UFUNCTION()
    void Tick(float32 InDeltaTime)
    {
        if(SoundFlag)
        {

        }

        if(bPendingEnsureVideoStarted)
        {
            EnsureVideoStartedRemainTime -= InDeltaTime;
            if(EnsureVideoStartedRemainTime <= 0.0f)
            {
                bPendingEnsureVideoStarted = false;
                if(!UVideoMgr::Get().IsPlaying())
                {
                    Log(f"StartVideo:Tick video not playing, hide. Tag:{CurMediaTag}");
                    ViewUtil::HideWnd(GameMainWndName::StartVideo);
                    return;
                }
            }
        }

        UTaskComponent TP = Neon::GetTaskComponent(Gameplay::GetPlayerController(0));
        if(NeonAIPOI && IsValid(TP))
        {
            NeonAIPOI = false;
            //UTaskMgr::Get().SetNeonAIPOIActorActive(false);
        }

        bool bAutoSkipCG = false;
        UGMMgr::Get().GetAutoSkipCG(bAutoSkipCG);
        if(Neon::IsTest() || bAutoSkipCG)
        {
            ViewUtil::HideWnd(GameMainWndName::StartVideo);
        }
        if(bWaitBindKey)
        {
            ANeonPlayerController PlayerController = TaskUtil::GetPlayerController();
            if(PlayerController != nullptr)
            {
                TaskUtil::BindKey(this,n"InputkeyFuc");
                Log("StartVideo:InputkeyFuc AddUFunction tick");
                bWaitBindKey = false;
            }
        }
        
    }

    UFUNCTION()
    void OnClickButton()
    {
        ViewUtil::HideWnd(GameMainWndName::StartVideo);
    }

    UFUNCTION()
    void InputkeyFuc(FKey InKey, EInputEvent InInputEvent)
    {
        Log("StartVideo:InputkeyFuc " + InKey.GetKeyName());
        if(InInputEvent != EInputEvent::IE_Pressed)
            return;

        if(InKey == EKeys::SpaceBar)
        {
            ViewUtil::HideWnd(GameMainWndName::StartVideo);
        }
        else if(!ShowCloseBtn)
        {
            ShowCloseBtn = true;
            ViewUtil::SetActive(BtnJump,true,true);
            System::SetTimer(this, "DelayFuc", 5.f, false);
        }
    }

    UFUNCTION()
    void DelayFuc()
    {
        ViewUtil::SetActive(BtnJump,false);
        ShowCloseBtn = false;
    }
}
