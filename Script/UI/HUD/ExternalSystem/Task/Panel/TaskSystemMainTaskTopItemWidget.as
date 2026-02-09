event void FOnTaskSystemTabClickItemEvent(UTaskSystemMainTaskTopItemWidget InItem, int32 InMainTaskId);

class UTaskSystemMainTaskTopItemWidget : UUserWidget
{
    FOnTaskSystemTabClickItemEvent OnClickAtTabItemEvent;

    UPROPERTY(BindWidget)
    UButton BtnTab;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameSelect;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTitle;

    UPROPERTY(BindWidget)
    UNImage TaskState;

    private int32 MainTaskId;

    
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnTab.OnClicked.AddUFunction(this, n"OnBtnClicked");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnTab.OnClicked.Unbind(this, n"OnBtnClicked");
    }

    void SetData(int32 InMainTaskId)
    {
        MainTaskId = InMainTaskId;
        UpdateView();
    }

    UFUNCTION()
    void OnBtnClicked()
    {
        OnClickAtTabItemEvent.Broadcast(this, MainTaskId);
    }

    void SetSelectState(int32 InCurSelTaskId)
    {
        ViewUtil::SetActive(FrameSelect, MainTaskId == InCurSelTaskId);
    }

    private void UpdateView()
    {
        const auto& TaskMap = UTaskSystemMgr::Get().GetTaskDataMap();
		if(TaskMap.Contains(MainTaskId))
		{
			TxtTitle.SetText(TaskMap[MainTaskId].GetTaskDesc());
            ETaskStateViewSignType State = TaskSystemUtil::GetTaskViewStateType(TaskMap[MainTaskId].State);
            TaskState.SetCurrentIndex(int(State));
		}
    }

	void UpdateTaskState()
	{
		const auto& TaskMap = UTaskSystemMgr::Get().GetTaskDataMap();
		if(TaskMap.Contains(MainTaskId))
		{
            ETaskStateViewSignType State = TaskSystemUtil::GetTaskViewStateType(TaskMap[MainTaskId].State);
            TaskState.SetCurrentIndex(int(State));
		}
	}
}