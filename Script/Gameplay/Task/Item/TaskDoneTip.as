class UTaskDoneTip : UWndBase
{
    private UTextBlock CommonTextBlock_80;

    private UWidgetAnimation Anim_in;

    private UTaskData TaskData;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        CommonTextBlock_80 = Cast<UTextBlock>(UMGWidget.FindChildWidget(n"CommonTextBlock_80"));
        Anim_in = UMGWidget.GetAnimationByName(n"Anim_in");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {

    }

    UFUNCTION()
    void SetData(UTaskData InTaskData)
    {
        TaskData = InTaskData;
        FText TaskStr = FText::Format(NeonL10N::GetCodeText("MissionComplete"), TaskData.GetTaskName());
        CommonTextBlock_80.SetText(TaskStr);
        //coroutine.resume(coroutine.create(self.DelayFuc), self)
        System::SetTimer(this, "Hide_Delay", 2.5f, false);
        PlayUIAnimation(n"Anim_in", 1, EUMGSequencePlayMode::Forward);
    }

    UFUNCTION()
    void Hide_Delay()
    {
        ViewUtil::HideWnd(GameMainWndName::TaskDoneTip);
    }
}