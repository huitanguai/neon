class UTaskSystemAwardWidget : UUserWidget
{
	UPROPERTY(BindWidget)
	ULoopScrollBox ListRewards;

	private UTaskSystemWnd ST_Wnd;
	private int32 MainTaskId;
	private TArray<UBackpackItemEntry> AwardEntryList;
	

	UFUNCTION(BlueprintOverride)
	void Construct()
	{
		ListRewards.OnRefreshItem.AddUFunction(this, n"RefreshAwardItem");
		ListRewards.bDelayLoad = false;
	}

	UFUNCTION(BlueprintOverride)
	void Destruct()
	{
		ListRewards.OnRefreshItem.Unbind(this, n"RefreshAwardItem");
	}

	void SetTaskSystemWnd(UTaskSystemWnd InWnd)
	{
		ST_Wnd = InWnd;
	}

	void SetData(int32 InMainTaskId)
	{
		ResetData();

		MainTaskId = InMainTaskId;
		const auto& TaskMap = UTaskSystemMgr::Get().GetTaskDataMap();
		if (TaskMap.Contains(InMainTaskId))
		{
			const int32 AwardId = TaskMap[InMainTaskId].GetRewardID();
			AwardEntryList = UNeonClientSysMgr::Get().AwardSubSystem.GetAwardItemEntryList(AwardId);
			ListRewards.SetItemCount(AwardEntryList.Num());
		}
	}

	UFUNCTION()
	void RefreshAwardItem(UWidget Item, int32 Index)
	{
		UItemSlot ItemSlot = Cast<UItemSlot>(Item);
		if (nullptr == ItemSlot || !AwardEntryList.IsValidIndex(Index))
		{
			return;
		}

		ItemSlot.SetData(AwardEntryList[Index]);

		const auto& TaskMap = UTaskSystemMgr::Get().GetTaskDataMap();
		bool bIsReceived = false;
		if (TaskMap.Contains(MainTaskId))
		{
			bIsReceived = TaskMap[MainTaskId].State == ETaskStateType::RewardClaimed;
			
		}
		ItemSlot.SetIsReceived(bIsReceived);
	}

	private void ResetData()
	{
		ListRewards.SetItemCount(0);
		ListRewards.ReleaseAllItems();
	}
}