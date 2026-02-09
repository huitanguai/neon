class UTaskTimeMsgTip : UWndBase
{
    UCommonTextBlock TxtTime;
    UCommonTextBlock TxtTitle;
    UCanvasPanel FrameTop;

    TaskStateTreeType::FTaskLeftTimeMsgData MsgData;
    const FName _TickTag = n"UTaskTimeMsgTip_Tick";
    FVector2D FrameTopLocation = FVector2D::ZeroVector;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        TxtTime = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTime"));
        TxtTitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        FrameTop = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameTop"));
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        auto ThisWndData = Cast<UTaskTimeMsgTipData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData.MsgData);
            SetFrameTop(ThisWndData.WndName);
        }
        GetOrCreateTickContainer().RegisterTick(_TickTag, 0, FOnCommonTickFired(this, n"WndTick"));
    }

    void SetFrameTop(FName WndName)
    {
        if(WndName == NAME_None) return;
        FNeonHudTipLocation HudTipLocation = DTConfigUtil::GetHudTipLocationConfig(WndName);
        if(HudTipLocation.Pos != FVector2D::ZeroVector)
        {
            FrameTop.SetRenderTranslation(HudTipLocation.Pos);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        GetTickContainer().UnRegisterTick(_TickTag);
    }

    UFUNCTION()
    void WndTick(float32 RealDeltaSecSinceLastCall)
    {
        MsgData.LeftTime = MsgData.LeftTime - RealDeltaSecSinceLastCall;
        FString TimeStr = TaskUtil::SecondsToHMS(MsgData.LeftTime);
        TxtTime.SetText(FText::FromString(TimeStr));
    }


    UFUNCTION()
    void SetData(TaskStateTreeType::FTaskLeftTimeMsgData M_MsgData)
    {
        MsgData = M_MsgData;
        FString TimeStr = TaskUtil::SecondsToHMS(MsgData.LeftTime);
        TxtTime.SetText(FText::FromString(TimeStr));

        int32 Min = Math::FloorToInt(MsgData.LeftTime/60.0f);
        FText MsgText = FText::Format(MsgData.MsgText,FText::AsNumber(Min,FNumberFormattingOptions::DefaultNoGrouping()));
        TxtTitle.SetText(MsgText);

        System::SetTimer(this, "CloseTip", MsgData.ShowTime, false);
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/Music/Battle/StateCon/bgm_state_complete.bgm_state_complete"));
        AkGameplay::PostEvent(Event, nullptr, 0);
    }

    UFUNCTION()
    void CloseTip()
    {
        System::ClearTimer(this,f"CloseTip");
        ViewUtil::HideHudTipWnd(GameMainWndName::TaskTimeMsgTip1);
        ViewUtil::HideHudTipWnd(GameMainWndName::TaskTimeMsgTip2);
    }


}