delegate void FOnHideAnimFinishDelegate();
class UTaskTipsBase : UWndBase
{
    UPROPERTY()
    TaskStateTreeType::UTaskData_ST TaskData_ST;

    FOnHideAnimFinishDelegate OnHideAnimFinish;

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Log(n"LogStateTree", f"[Widget] OnShow TipsName {GetGameMainWndName()} SetData_ST called at {System::GetGameTimeInSeconds()}");
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Log(n"LogStateTree", f"[Widget] OnHide TipsName {GetGameMainWndName()} SetData_ST called at {System::GetGameTimeInSeconds()}");
    }

    UFUNCTION(BlueprintEvent)
    void SetData_ST(TaskStateTreeType::UTaskData_ST InTaskData)
    {
        TaskData_ST = InTaskData;
        Log(n"LogStateTree", f"[Widget] TaskId {String::Conv_IntToString(TaskData_ST.TaskId)} TipsName {GetGameMainWndName()} SetData_ST called at {System::GetGameTimeInSeconds()}");
    }

    UFUNCTION(BlueprintEvent)
    void PlaySound_ST(UAkAudioEvent InEvent)
    {
        AkGameplay::PostEvent(InEvent, UMGWidget.GetOwningPlayer(), 0);
    }

    UFUNCTION(BlueprintEvent)
    void Hide_Delay()
    {
        StopAllAnimations();
        ViewUtil::HideWnd(GetGameMainWndName());
        OnHideAnimFinish.ExecuteIfBound();
    }
}