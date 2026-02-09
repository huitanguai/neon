class UTaskTips2 : UTaskTipsBase
{
    private UTextBlock TxtTitle;

    private UWidgetAnimation AnimInStart;

    private UWidgetAnimation AnimInOut;

    UTaskData TaskData;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        TxtTitle = Cast<UTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));

        AnimInStart = UMGWidget.GetAnimationByName(n"AnimInStart");
        AnimInOut = UMGWidget.GetAnimationByName(n"AnimInOut");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Super::OnShow();
        auto ThisWndData = Cast<UTaskTipWndData>(WndData);
        if(ThisWndData != nullptr && ThisWndData.TaskData != nullptr)
        {
            SetData(ThisWndData.TaskData);
            ThisWndData.TaskData = nullptr;
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Super::OnHide();
    }

    UFUNCTION()
    void SetData(UTaskData InTaskData)
    {
        TaskData = InTaskData;

        FText TaskStr = FText::Format(NeonL10N::GetCodeText("MissionComplete"), TaskData.GetTaskName());
        TxtTitle.SetText(TaskStr);


        DelayFuc();
        
        PlayUIAnimation(n"AnimInStart", 1, EUMGSequencePlayMode::Forward);
        // PlayAnimation(AnimInStart, 0, 1, EUMGSequencePlayMode::Forward, 1);
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/Music/Battle/StateCon/bgm_state_complete.bgm_state_complete"));
        AkGameplay::PostEvent(Event, UMGWidget.GetOwningPlayer(), 0);
    }

    UFUNCTION(BlueprintOverride)
    void SetData_ST(TaskStateTreeType::UTaskData_ST InTaskData)
    {
        Super::SetData_ST(InTaskData);

        FText TaskStr = InTaskData.TaskConfig.TaskEndBannerContentDesc.IsEmpty() ? FText::Format(NeonL10N::GetCodeText("MissionComplete"), TaskData_ST.TaskConfig.Name) : InTaskData.TaskConfig.TaskEndBannerContentDesc;
        TxtTitle.SetText(TaskStr);


        DelayFuc();
        
        PlayUIAnimation(n"AnimInStart", 1, EUMGSequencePlayMode::Forward);
        // PlayAnimation(AnimInStart, 0, 1, EUMGSequencePlayMode::Forward, 1);
        // UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/Music/Battle/StateCon/bgm_state_complete.bgm_state_complete"));
        // AkGameplay::PostEvent(Event, GetOwningPlayer(), 0);
    }

    UFUNCTION()
    void DelayFuc()
    {
        this.UMGWidget.StopAllAnimations();
        System::SetTimer(this, "AnimInOut_Delay", 5, false);
        System::SetTimer(this, "Hide_Delay", 6.5f, false);
    }

    UFUNCTION()
    void AnimInOut_Delay()
    {
        System::ClearTimer(this,f"AnimInOut_Delay");
        PlayUIAnimation(n"AnimInOut", 1, EUMGSequencePlayMode::Forward);
        // PlayAnimation(AnimInOut, 0, 1, EUMGSequencePlayMode::Forward, 1);
    }

    UFUNCTION(BlueprintOverride)
    void Hide_Delay()
    {
        System::ClearTimer(this,f"Hide_Delay");
        Super::Hide_Delay();
    }
}