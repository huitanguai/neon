// 结算界面
class UScoreboardMain_as : UWndBase
{
    private UDynamicEntryBox RowList;
	private UCommonTextBlock Title_1;
    private UCommonTextBlock TitleFail;
    private UCommonTextBlock TxtTime;
	private UOverlay FrameBgComplete;
    private UOverlay FrameBgFailed;
    private UButton BtnHome;
    private UButton BtnDetails;

    FGameplayMessageListenerHandle StartvideoHandle;
    EGameOverReson _reson;
    int32 _score = 0;
    FString _scoreStr;
    bool _formView = false;
    bool isFristShow = true;

    TArray<FWholeGameCountData>  WholeGameCountDatas;
    TArray<uint32> ActionEventBindingList;
    

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        RowList = Cast<UDynamicEntryBox>(UMGWidget.FindChildWidget(n"RowList"));
        Title_1 = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"Title_1"));
        TitleFail = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TitleFail"));
        TxtTime = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTime"));
        FrameBgComplete = Cast<UOverlay>(UMGWidget.FindChildWidget(n"FrameBgComplete"));
        FrameBgFailed = Cast<UOverlay>(UMGWidget.FindChildWidget(n"FrameBgFailed"));
        BtnHome = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnHome"));
        BtnDetails = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnDetails"));

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_SPACE);
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Tab);
        ViewUtil::BindBtnClick(BtnDetails, this, n"InputTabActionFuc");
        ViewUtil::BindBtnClick(BtnHome, this, n"InputSpaceBarActionFuc");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        bool formView = false;
        auto ThisWndData = Cast<USettlementCountMainData>(WndData);
        if (ThisWndData.IsValid_())
        {
            _reson = ThisWndData.GameOverReson;
            _score = ThisWndData.Score;
            _scoreStr = ThisWndData.ScoreStr;
            formView = ThisWndData.bIsFormView;
        }
        if(!formView) SetTxtTime();
        
        _formView = formView;
        if(_reson == EGameOverReson::WIN)
        {
            Title_1.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            TitleFail.SetVisibility(ESlateVisibility::Collapsed);
            FrameBgComplete.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            FrameBgFailed.SetVisibility(ESlateVisibility::Collapsed);

            FText Str1 = ViewUtil::GetCodeText("EndViewStr1");
            Str1 = FText::Format(Str1,FText::FromString(_scoreStr));
            Title_1.SetText(Str1);
        }
        else
        {
            Title_1.SetVisibility(ESlateVisibility::Collapsed);
            TitleFail.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            FrameBgComplete.SetVisibility(ESlateVisibility::Collapsed);
            FrameBgFailed.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

            FText Str1 = ViewUtil::GetCodeText("EndViewStr2");
            Str1 = FText::Format(Str1,FText::FromString(_scoreStr));
            TitleFail.SetText(Str1);
        }
       StartvideoHandle = UGameplayMessageSubsystem::Get().RegisterListener( GameplayTags::Event_UI_Startvideo, this, n"PlayAudio", FStartVideoParam());

        //强制关闭入侵事件显示
        ViewUtil::HideWnd(GameMainWndName::TaskTips3);

        showAllItems();

        CheckShowBankruptcyView();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        ViewUtil::UnbindBtnClick(BtnDetails, this, n"InputTabActionFuc");
        ViewUtil::UnbindBtnClick(BtnHome, this, n"InputSpaceBarActionFuc");
        
        UGameplayMessageSubsystem::Get().UnregisterListener(StartvideoHandle);
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/PV_Stop.PV_Stop"));
        AkGameplay::PostEvent(Event, nullptr, 0);
    }

    UFUNCTION()
    void PlayAudio(FGameplayTag Tag, FStartVideoParam isOn)
    {
        if(!isOn.bValue)
        {
            UAkAudioEvent Event;
            if(_reson == EGameOverReson::WIN)
            {
                Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/Music/Battle/bgm_state_victory.bgm_state_victory"));
            }
            else
            {
                Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/Music/Battle/bgm_state_defeated.bgm_state_defeated"));
            }
           
            AkGameplay::PostEvent(Event, UMGWidget.GetOwningPlayer(), 0);
            System::SetTimerByName(this, n"DelayFuc", 0.8, false);
            PlayScoreboardMainAnimation();
            
        }
    }

    UFUNCTION()
    void DelayFuc()
    {
        if(!_formView)
        {
            UTaskComponent TaskComponent = Neon::GetTaskComponent(Gameplay::GetPlayerController(0));
            if(IsValid(TaskComponent))
            {
                TaskComponent.TaskSetGamePaused(true);
            }
        }
        _formView = true;
    }

    UFUNCTION()
    void InputTabActionFuc()
    {
        Log("UScoreboardMain_as InputTabActionFuc");
        Hide();
        UTaskDataProvider::Get().OpenTaskFinishCountListView(_reson, _score, _scoreStr);
    }

    UFUNCTION()
    void InputSpaceBarActionFuc()
    {
        Log("UScoreboardMain_as InputSpaceBarActionFuc OpenLevel");
         //退出房间请求
        if(UNeonClientSysMgr::Get() !=nullptr && UNeonClientSysMgr::Get().NeonRoomMgrSys != nullptr)
        {
            UC2SLeaveRoomMsgObject Data = Cast<UC2SLeaveRoomMsgObject>(NewObject(this, UC2SLeaveRoomMsgObject));
            UNeonClientSysMgr::Get().NeonRoomMgrSys.RequestC2SLeaveRoomMsg(Data);
            Log("UScoreboardMain_as InputSpaceBarActionFuc RequestC2SLeaveRoomMsg");
        }

        TSoftObjectPtr<UWorld> Level = DTConfigUtil::GetLevelByName(n"L_SplashScreen");
        Gameplay::OpenLevelBySoftObjectPtr(Level);
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        Log(f"{this} OnReceiveInputAction, Tag:{InputTag.ToString()}");
        if(InputTag == GameplayTags::UI_Action_Tab)
        {
            InputTabActionFuc();
        }
        else if(InputTag == GameplayTags::UI_Action_SPACE)
        {
            InputSpaceBarActionFuc();
        }
    }

    void SetTxtTime()
    {
        if(TaskUtil_ST::IsTaskMap())
        {
            UTaskGameStateComponent_ST TaskGameStateComp = TaskUtil_ST::GetTaskGameStateComponent();
            if(TaskGameStateComp != nullptr)
            {
                float LeftTime = TaskGameStateComp.TaskCountData.GameOverTime - TaskUtil::GetServerTime(); 
                FTaskLevelDesc_ST LevelData ;
                UTaskDataProvider::Get().GetLevelDataRef(LevelData);
                if(LeftTime <0){ LeftTime  = 0;}
                float useTime = LevelData.TotalTime - LeftTime;
                FString TimeText = TaskUtil::SecondsToHMS(useTime);
                TxtTime.SetText(FText::FromString(TimeText));
            }
        }
    }

    void PlayScoreboardMainAnimation()
    {
        showAllItems();
    }

    void showAllItems()
    {
        ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return;
        }
        InitWholeGameCountDatas();
        RowList.Reset();
        for(int32 i = 0; i < WholeGameCountDatas.Num(); ++i)
        {
            UScoreboardPlayerItem_as Item= Cast<UScoreboardPlayerItem_as>(RowList.CreateEntry());
            Item.ShowWholeCountDataUI(WholeGameCountDatas[i]);
        }
    }

    void InitWholeGameCountDatas()
    {
        SortPlayerList();
        PollPlayerStates();
    }

    void SortPlayerList()
    {
        ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return;
        }
        WholeGameCountDatas= GS.GetPlayerCountDatas();

        int32 size = WholeGameCountDatas.Num();
        for(int32 i = 0; i < size - 1; ++i)
        {
            int32 MaxIndex = i;
            for(int32 j = i + 1; j < size; ++j)
            {   
                if(WholeGameCountDatas[MaxIndex].WholeGameDamage < WholeGameCountDatas[j].WholeGameDamage)
                {
                    MaxIndex = j;
                }
                if(Math::IsNearlyEqual(WholeGameCountDatas[MaxIndex].WholeGameDamage, WholeGameCountDatas[j].WholeGameDamage, 0.00001) && WholeGameCountDatas[MaxIndex].PlayerUID > WholeGameCountDatas[j].PlayerUID)
                {
                    MaxIndex = j;
                }
            }
            if(MaxIndex != i)
            {
                WholeGameCountDatas.Swap(MaxIndex, i);
            }
        }
    }

    void PollPlayerStates()
    {
        int32 size = WholeGameCountDatas.Num();
        int32 LowDeathCount = MAX_int32;
        float MaxDamage = -1;
        int32 MaxKills = -1;
        float MaxHealing = -1;
        int32 LowDeathCountIndex = -1;
        int32 MaxDamageIndex  = -1;
        int32 MaxKillsIndex  = -1;
        int32 MaxHealingIndex  = -1;
        for(int32 i = 0; i < size; ++i)
        {
            if(WholeGameCountDatas[i].WholeGameDamage > MaxDamage)
            {
                MaxDamage = WholeGameCountDatas[i].WholeGameDamage;
                MaxDamageIndex = i;
            }
            if(WholeGameCountDatas[i].WholeGameKills > MaxKills)
            {
                MaxKills = WholeGameCountDatas[i].WholeGameKills;
                MaxKillsIndex = i;
            }
            if(WholeGameCountDatas[i].WholeGameHealing > MaxHealing)
            {
                MaxHealing = WholeGameCountDatas[i].WholeGameHealing;
                MaxHealingIndex = i;
            }
            if(WholeGameCountDatas[i].DeathCount < LowDeathCount)
            {
                LowDeathCount = WholeGameCountDatas[i].DeathCount;
                LowDeathCountIndex = i;
            }
        }
        
        for(int32 i = 0; i < size; ++i)
        {
            WholeGameCountDatas[i].IsMVP = i == MaxDamageIndex;
            WholeGameCountDatas[i].bHighestWholeGameDamage = (MaxDamage > 0) && Math::IsNearlyEqual(WholeGameCountDatas[i].WholeGameDamage, MaxDamage);
            WholeGameCountDatas[i].bHighestWholeGameKills =  (MaxKills > 0) && WholeGameCountDatas[i].WholeGameKills == MaxKills;
            WholeGameCountDatas[i].bHighestWholeGameHealing = (MaxHealing > 0) && Math::IsNearlyEqual(WholeGameCountDatas[i].WholeGameHealing, MaxHealing);
            WholeGameCountDatas[i].bLowestDeathCount = WholeGameCountDatas[i].DeathCount == LowDeathCountIndex;
        }
    }

    // 检查是否需要显示破产tip
    void CheckShowBankruptcyView()
    {
        if(LocalPlayerInfoUtil::IsPlayerBankruptcy())
        {

        }
    }
};