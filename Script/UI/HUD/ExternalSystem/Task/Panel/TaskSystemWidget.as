class UTaskSystemWidget : UUMGExtUserWidget
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTaskName;

    UPROPERTY(BindWidget)
    ULoopAutoSizeScrollBox ListTaskTab;

    UPROPERTY(BindWidget)
    UTaskSystemDetailWidget WBP_TaskDetail;

    UPROPERTY(BindWidget)
    UTaskSystemSubTaskWidget WBP_TaskSubTask;

    UPROPERTY(BindWidget)
    UTaskSystemAwardWidget WBP_TaskAward;

    UPROPERTY(BindWidget)
    UNButton BtnAcceptTask;

    UPROPERTY(BindWidget)
    UNButton BtnGetAward;
    
    
    void SetChildWnd()
    {
        UTaskSystemWnd Wnd = Cast<UTaskSystemWnd>(GetOwnerWnd());
        if(Wnd != nullptr)
        {
            WBP_TaskSubTask.SetTaskSystemWnd(Wnd);
            WBP_TaskAward.SetTaskSystemWnd(Wnd);
        }
    }

    void UpdateViewByTaskId(int32 MainTaskId)
    {
        WBP_TaskDetail.SetData(MainTaskId);
        WBP_TaskSubTask.SetData(MainTaskId);
        WBP_TaskAward.SetData(MainTaskId);
    }

}