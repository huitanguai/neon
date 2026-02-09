class UTaskTips1 : UTaskTipsBase
{
    UPROPERTY()
    UWidgetAnimation AnimInStart;

    UPROPERTY()
    UWidgetAnimation AnimInOut;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        AnimInStart = UMGWidget.GetAnimationByName(n"AnimInStart");
        AnimInOut = UMGWidget.GetAnimationByName(n"AnimInOut");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Super::OnShow();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Super::OnHide();
    }


    UFUNCTION()
    void SetData(UTaskData InTaskData)
    {
        DelayFuc();
        PlayUIAnimation(n"AnimInStart", 1, EUMGSequencePlayMode::Forward, 1);
        // PlayAnimation(AnimInStart, 0, 1, EUMGSequencePlayMode::Forward, 1);
        // UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/Music/Battle/StateCon/bgm_state_complete.bgm_state_complete"));
        // AkGameplay::PostEvent(Event, GetOwningPlayer(), 0);
    }

    

    UFUNCTION()
    void DelayFuc()
    {
        System::SetTimer(this, "AnimInOut_Delay", 5, false);
        System::SetTimer(this, "Hide_Delay", 6.5f, false);
    }

    UFUNCTION()
    void AnimInOut_Delay()
    {
        PlayUIAnimation(n"AnimInOut", 1, EUMGSequencePlayMode::Forward, 1);
        // PlayAnimation(AnimInOut, 0, 1, EUMGSequencePlayMode::Forward, 1);
        System::ClearTimer(this,f"AnimInOut_Delay");
    }

    UFUNCTION(BlueprintOverride)
    void Hide_Delay()
    {
        System::ClearTimer(this,f"Hide_Delay");
        Super::Hide_Delay();
    }
}