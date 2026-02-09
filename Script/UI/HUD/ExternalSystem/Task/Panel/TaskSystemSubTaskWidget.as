class UTaskSystemSubTaskWidget : UUserWidget
{
	UPROPERTY(BindWidget)
	UCanvasPanel FrameTips;

	UPROPERTY(BindWidget)
	UCanvasPanel FrameOneTimeTips;

	UPROPERTY(BindWidget)
	UCanvasPanel FrameFreeTips;

	UPROPERTY(BindWidget)
	UCommonTextBlock TxtTips;

	UPROPERTY(BindWidget)
	UCommonActivatableWidgetSwitcher SwitchTaskMode;

	UPROPERTY(BindWidget)
	ULoopAutoSizeScrollBox ListTrack;

	UPROPERTY(BindWidget)
	ULoopAutoSizeScrollBox ListTrackA;

	UPROPERTY(BindWidget)
	ULoopAutoSizeScrollBox ListTrackB;

	private UTaskSystemWnd ST_Wnd;
	private int32 MainTaskId;
	private bool bIsOption;
	private TArray<int32> SubTaskListOne;
	private TArray<int32> SubTaskListTwo;

	UFUNCTION(BlueprintOverride)
	void Construct()
	{
		ListTrack.OnRefreshItemByStep.AddUFunction(this, n"UpdateSubTaskItem");
		ListTrackA.OnRefreshItemByStep.AddUFunction(this, n"UpdateSubTaskItem");
		ListTrackB.OnRefreshItemByStep.AddUFunction(this, n"UpdateSubTaskItemB");
	}

	UFUNCTION(BlueprintOverride)
	void Destruct()
	{
	}

	void SetTaskSystemWnd(UTaskSystemWnd InWnd)
	{
		ST_Wnd = InWnd;
	}

	void SetData(int32 InMainTask)
	{
		ResetData();
		MainTaskId = InMainTask;
		auto& TaskMap = UTaskSystemMgr::Get().GetTaskDataMap();
		if (!TaskMap.Contains(InMainTask))
		{
			return;
		}

		const bool bIsShowResetTip = TaskMap[InMainTask].ResetGameCount > 0;
		ViewUtil::SetActive(FrameTips, bIsShowResetTip);
		ViewUtil::SetActive(FrameOneTimeTips, bIsShowResetTip);
		if (bIsShowResetTip)
		{
			if (TaskMap[InMainTask].ResetGameCount == 1)
			{
				TxtTips.SetText(FText::Format(NeonL10N::GetCodeText(TaskSystemDef::TaskSystem_Main_ResetTip), NeonL10N::GetCodeText(TaskSystemDef::TaskSystem_Once)));
			}
			else
			{
				TxtTips.SetText(FText::Format(NeonL10N::GetCodeText(TaskSystemDef::TaskSystem_Main_ResetTip), TaskMap[InMainTask].ResetGameCount));
			}
		}

		SubTaskListOne = TaskMap[InMainTask].SubTaskOne;
		SubTaskListTwo = TaskMap[InMainTask].SubTaskTwo;

		bIsOption = SubTaskListTwo.Num() > 0;
		ViewUtil::SetActive(FrameFreeTips, bIsOption);
		SwitchTaskMode.SetActiveWidgetIndex(bIsOption ? 1 : 0);
		if (bIsOption)
		{
			ListTrackA.SetItemCount(SubTaskListOne.Num());
			ListTrackB.SetItemCount(SubTaskListTwo.Num());
		}
		else
		{
			ListTrack.SetItemCount(SubTaskListOne.Num());
		}
	}

	void ResetData()
	{
		if (bIsOption)
		{
			ListTrackA.SetItemCount(0);
			ListTrackA.ReleaseAllItems();
			ListTrackB.SetItemCount(0);
			ListTrackB.ReleaseAllItems();
		}
		else
		{
			ListTrack.SetItemCount(0);
			ListTrack.ReleaseAllItems();
		}
		bIsOption = false;
	}

	UFUNCTION()
	void UpdateSubTaskItem(UWidget Item, int32 Index)
	{
		if (SubTaskListOne.IsValidIndex(Index))
		{
			UTaskSystemSubTaskItemWidget SubTaskItem = Cast<UTaskSystemSubTaskItemWidget>(Item);
			SubTaskItem.SetData(SubTaskListOne[Index]);
		}
	}

	UFUNCTION()
	void UpdateSubTaskItemB(UWidget Item, int32 Index)
	{
		if (SubTaskListTwo.IsValidIndex(Index))
		{
			UTaskSystemSubTaskItemWidget SubTaskItem = Cast<UTaskSystemSubTaskItemWidget>(Item);
			SubTaskItem.SetData(SubTaskListTwo[Index]);
		}
	}
}