class UNeonLargeMapUserWidgetIconBase : UUserWidget
{
    //地图相关数据
    protected FNeonMapTaskInfo TaskInfo;

    //任务Guid
    protected FGuid TaskGuid;

     //动画是否完成
    private bool bCompleteAnimFinished = false;

    //图标对应的任务是否完成
    private bool bTaskFinished = false; 

    UNeonLargeMapDetailsWnd LargeMapWnd = nullptr;

    UPROPERTY(Category="Config",Meta=(ToolTip="图标缩放"))
    double IconScale = 1.0f;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        SetRenderScale(FVector2D(IconScale, IconScale));
    }

    UFUNCTION()
    bool GetCompleteAnimFinished()
    {
        return bCompleteAnimFinished;
    }

    UFUNCTION()
    void SetCompleteAnimFinished(bool bFinished)
    {
        bCompleteAnimFinished = bFinished;
    }

    UFUNCTION()
    void SetTaskGuid(FGuid Guid)
    {
        TaskGuid = Guid;
        TaskInfo = UNeonMapSubsystem::Get().GetMapTaskInfoByGuid(TaskGuid);
        UpdataTaskIcon();
    }

    //子类重写此方法，做相应表现
    UFUNCTION(BlueprintEvent)
    void UpdataTaskIcon()
    {

    }

    UFUNCTION()
    bool GetTaskFinished()
    {
        return bTaskFinished;
    }

    UFUNCTION()
    void SetTaskFinished(bool bFinished)
    {
        bTaskFinished = bFinished;
    }

    UFUNCTION(BlueprintEvent)
    void PlayScanedAnim()
    {

    }

    void SetLargeMapDetailsWnd(UNeonLargeMapDetailsWnd InWnd)
    {
        LargeMapWnd = InWnd;
    }
}