class UTaskSystemWnd : UWndBase
{
	private UTaskSystemWidget WBP_TS;
	private int32 CurSelMainTaskId;
	private TArray<int32> MainTasks;
	private int32 CurNpcID;
	

	UFUNCTION(BlueprintOverride)
	void OnCreated()
	{
		WBP_TS = Cast<UTaskSystemWidget>(UMGWidget);
		WBP_TS.ListTaskTab.OnRefreshItemByStep.AddUFunction(this, n"UpdateTaskTopItem");
		WBP_TS.BtnAcceptTask.SetOnClickExt(FOnNClickEvent(this, n"OnTaskBtnClick"), 1);
		WBP_TS.BtnGetAward.SetOnClickExt(FOnNClickEvent(this, n"OnTaskBtnClick"), 2);
		WBP_TS.SetChildWnd();
	}

	UFUNCTION(BlueprintOverride)
	void OnShow()
	{
		Log("UTaskSystemWnd, OnShow");
		UTaskSystemMgr::Get().OnAllTaskUpdateEvt.AddUFunction(this, n"OnUpdateAllTaskInfoEvent");
		UTaskSystemMgr::Get().OnTaskInfoUpdateEvt.AddUFunction(this, n"OnUpdateTaskInfoEvent");
	}

	UFUNCTION(BlueprintOverride)
	void OnHide()
	{
		CurNpcID = 0;
		MainTasks.Reset();
		WBP_TS.ListTaskTab.SetItemCount(0);
		WBP_TS.ListTaskTab.ReleaseAllItems();

		UTaskSystemMgr::Get().OnAllTaskUpdateEvt.Unbind(this, n"OnUpdateAllTaskInfoEvent");
		UTaskSystemMgr::Get().OnTaskInfoUpdateEvt.Unbind(this, n"OnUpdateTaskInfoEvent");
	}

	UFUNCTION()
	void OnTaskBtnClick(int32 State)
	{
		const auto& TaskMap = UTaskSystemMgr::Get().GetTaskDataMap();
		if (TaskMap.Contains(CurSelMainTaskId))
		{
			if (State == 1)
			{
				if (TaskMap[CurSelMainTaskId].State == ETaskStateType::Available)
				{
					UTaskSystemMgr::Get().RequestTaskAcceptMsg(CurSelMainTaskId);
				}
			}
			else
			{
				if (TaskMap[CurSelMainTaskId].State == ETaskStateType::RewardNotClaimed)
				{
					UTaskSystemMgr::Get().RequestTaskRewardMsg(CurSelMainTaskId);
				}
			}
		}
	}

	private void RefreshTopListView()
	{
		MainTasks = UTaskSystemMgr::Get().GetSortedMainTasks(CurNpcID);
		WBP_TS.ListTaskTab.SetItemCount(MainTasks.Num());
		WBP_TS.ListTaskTab.RefreshAllItems();
		if (MainTasks.Num() > 0)
		{
			CurSelMainTaskId = MainTasks[0];
			RefreshContentView();
		}
	}

	private void RefreshContentView()
	{
		TArray<UWidget> UserWidgetArr = WBP_TS.ListTaskTab.GetCanvasPanel().GetAllChildren();
		for (auto Tmp : UserWidgetArr)
		{
			UTaskSystemMainTaskTopItemWidget TmpItem = Cast<UTaskSystemMainTaskTopItemWidget>(Tmp);
			TmpItem.SetSelectState(CurSelMainTaskId);
		}

		WBP_TS.UpdateViewByTaskId(CurSelMainTaskId);

		const auto& TaskMap = UTaskSystemMgr::Get().GetTaskDataMap();
		if (TaskMap.Contains(CurSelMainTaskId))
		{
			const ETaskStateType TaskState = TaskMap[CurSelMainTaskId].State;
			const bool bIsAvailable = TaskState == ETaskStateType::Available;
			const bool bIsRewardGet = TaskState > ETaskStateType::Available && TaskState < ETaskStateType::RewardClaimed;
			ViewUtil::SetActive(WBP_TS.BtnAcceptTask, bIsAvailable, bIsAvailable);
			ViewUtil::SetActive(WBP_TS.BtnGetAward, bIsRewardGet, bIsRewardGet);
			WBP_TS.BtnGetAward.SetIsEnabled(TaskState > ETaskStateType::Completed);
		}
	}

	UFUNCTION()
	void UpdateTaskTopItem(UWidget Item, int32 Index)
	{
		if (MainTasks.IsValidIndex(Index))
		{
			UTaskSystemMainTaskTopItemWidget TopItem = Cast<UTaskSystemMainTaskTopItemWidget>(Item);
			if (TopItem != nullptr)
			{
				TopItem.SetData(MainTasks[Index]);
				TopItem.SetSelectState(CurSelMainTaskId);
				TopItem.OnClickAtTabItemEvent.AddUFunction(this, n"OnTopItemClick");
			}
		}
	}

	UFUNCTION()
	void OnTopItemClick(UTaskSystemMainTaskTopItemWidget InItem, int32 InMainTaskId)
	{
		if (CurSelMainTaskId != InMainTaskId)
		{
			CurSelMainTaskId = InMainTaskId;
			RefreshContentView();
		}
	}

	void SetNpcID(int32 InNpcId)
	{
		if (CurNpcID != InNpcId)
		{
			CurNpcID = InNpcId;
			RefreshTopListView();
		}
	}

	UFUNCTION()
	void OnUpdateAllTaskInfoEvent()
	{
		RefreshTopListView();
	}

	UFUNCTION()
	void OnUpdateTaskInfoEvent(int32 MainTaskId)
	{
		if (CurSelMainTaskId == MainTaskId)
		{
			RefreshContentView();
		}
		TArray<UWidget> UserWidgetArr = WBP_TS.ListTaskTab.GetCanvasPanel().GetAllChildren();
		for (auto Tmp : UserWidgetArr)
		{
			UTaskSystemMainTaskTopItemWidget TmpItem = Cast<UTaskSystemMainTaskTopItemWidget>(Tmp);
			TmpItem.UpdateTaskState();
		}
	}
}