class UTaskSystemDetailWidget : UUserWidget
{
	UPROPERTY(BindWidget)
	UCommonTextBlock TxtTaskDetail;

	void SetData(int32 TaskId)
	{
		const auto& TaskMap = UTaskSystemMgr::Get().GetTaskDataMap();
		if(TaskMap.Contains(TaskId))
		{
			TxtTaskDetail.SetText(TaskMap[TaskId].GetTaskDesc());
		}
	}
}