// 结算列表
class USSettlementCounts_as : UWndBase
{
    EGameOverReson _reson;
    int32 _score = 0;
    FString _scoreStr;

	UCommonTextBlock Title_1;
	UCommonTextBlock TitleFail;
    UButton BtnDetails;
    UButton BtnHome;
    TArray<uint32> ActionEventBindingList;

    bool isFristShow = true;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        Title_1 = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"Title_1"));
        TitleFail = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TitleFail"));
        BtnDetails = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnDetails"));
        BtnHome = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnHome"));

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_SPACE);
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Tab);
        ViewUtil::BindBtnClick(BtnDetails, this, n"InputTabActionFuc");
        ViewUtil::BindBtnClick(BtnHome, this, n"InputSpaceBarActionFuc");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        auto ThisWndData = Cast<USettlementCountListData>(WndData);
        if (ThisWndData.IsValid_())
        {
            _reson = ThisWndData.GameOverReson;
            _score = ThisWndData.Score;
            _scoreStr = ThisWndData.ScoreStr;
        }

        if(_reson == EGameOverReson::WIN)
        {
            Title_1.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            TitleFail.SetVisibility(ESlateVisibility::Collapsed);
            
            FText Str1 = ViewUtil::GetCodeText("EndViewStr1");
            Str1 = FText::Format(Str1,FText::FromString(_scoreStr));
            Title_1.SetText(Str1);
        }
        else
        {
            Title_1.SetVisibility(ESlateVisibility::Collapsed);
            TitleFail.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

            FText Str1 = ViewUtil::GetCodeText("EndViewStr2");
            Str1 = FText::Format(Str1,FText::FromString(_scoreStr));
            TitleFail.SetText(Str1);

        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        ViewUtil::UnbindBtnClick(BtnDetails, this, n"InputTabActionFuc");
        ViewUtil::UnbindBtnClick(BtnHome, this, n"InputSpaceBarActionFuc");
    }

    UFUNCTION()
    void InputTabActionFuc()
    {
        Log("USSettlementCounts_as InputTabActionFuc");
        Hide();
        UTaskDataProvider::Get().OpenTaskFinishCountView(_reson, _score, _scoreStr, true);
    }

     UFUNCTION()
    void InputSpaceBarActionFuc()
    {
        Log("USSettlementCounts_as InputSpaceBarActionFuc OpenLevel");
         //退出房间请求
        if(UNeonClientSysMgr::Get() !=nullptr && UNeonClientSysMgr::Get().NeonRoomMgrSys != nullptr)
        {
            UC2SLeaveRoomMsgObject Data = Cast<UC2SLeaveRoomMsgObject>(NewObject(this, UC2SLeaveRoomMsgObject));
            UNeonClientSysMgr::Get().NeonRoomMgrSys.RequestC2SLeaveRoomMsg(Data);
            Log("USSettlementCounts_as InputSpaceBarActionFuc RequestC2SLeaveRoomMsg");
        }

        TSoftObjectPtr<UWorld> Level = DTConfigUtil::GetLevelByName(n"L_SplashScreen");
        Gameplay::OpenLevelBySoftObjectPtr(Level);
    }  

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        Log(f"OnReceiveInputAction, Tag:{InputTag.ToString()}");
        if(InputTag == GameplayTags::UI_Action_Tab)
        {
            Log("USSettlementCounts_as Input_Action Scoreboard_Tab");
            InputTabActionFuc();
        }
        else if(InputTag == GameplayTags::UI_Action_SPACE)
        {
            Log("USSettlementCounts_as Input_Action Scoreboard_SpaceBar");
            InputSpaceBarActionFuc();
        }
    }
};