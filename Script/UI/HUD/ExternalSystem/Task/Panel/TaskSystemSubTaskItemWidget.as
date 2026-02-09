class UTaskSystemSubTaskItemWidget : UUserWidget
{
	UPROPERTY(BindWidget)
	UCanvasPanel FrameTips;

	UPROPERTY(BindWidget)
	UCommonTextBlock TxtTips;

	UPROPERTY(BindWidget)
	UCommonVisibilitySwitcher CheckStateSwitcher;

	UPROPERTY(BindWidget)
	URichTextBox TxtTrack;

	UPROPERTY(BindWidget)
	URichTextBox TxtNmb;

	UPROPERTY(BindWidget)
	UNButton BtnPay;

	UPROPERTY(BindWidget)
	UCommonTextBlock TxtPay;

	private bool bIsListen = false;
	private int32 SubTaskId;

	UFUNCTION(BlueprintOverride)
	void Construct()
	{
		BtnPay.OnClicked.AddUFunction(this, n"OnBtnClicked");
	}

	UFUNCTION(BlueprintOverride)
	void Destruct()
	{
		BtnPay.OnClicked.Unbind(this, n"OnBtnClicked");
	}

	void SetData(int32 InSubTaskId)
	{
		ResetData();

		SubTaskId = InSubTaskId;
		const auto& SubTaskMap = UTaskSystemMgr::Get().GetSubTaskDataMap();
		if (SubTaskMap.Contains(SubTaskId))
		{
			TxtTrack.SetText(UTaskSystemMgr::Get().GetSubTaskDesc(SubTaskId));

			const bool bIsShowBtn = SubTaskMap[SubTaskId].TaskType == ETaskType::HandInItem;
			ViewUtil::SetActive(BtnPay, bIsShowBtn, true);
			ViewUtil::SetActive(TxtNmb, bIsShowBtn);
			auto TargetStr = String::Conv_IntToString(SubTaskMap[SubTaskId].TargetProgress);
			int32 CurrentProgress = SubTaskMap[SubTaskId].GetCurrentProgress();
			if (bIsShowBtn)
			{
				TxtPay.SetText(FText::FromString(FString::Format("{0}/{1}", String::Conv_IntToString(CurrentProgress), TargetStr)));
			}
			else
			{
				TxtNmb.SetText(FText::FromString(FString::Format("{0}/{1}", String::Conv_IntToString(CurrentProgress), TargetStr)));
			}

			CheckStateSwitcher.SetActiveWidgetIndex(Math::Min(SubTaskMap[SubTaskId].SerState, 2));
			const int32 ResetGameCount = SubTaskMap[SubTaskId].GetResetGameCount();
			ViewUtil::SetActive(FrameTips, ResetGameCount > 0);
			if (ResetGameCount > 0)
			{
				if (ResetGameCount == 1)
				{
					TxtTips.SetText(FText::Format(NeonL10N::GetCodeText(TaskSystemDef::TaskSystem_Sub_ResetTip), NeonL10N::GetCodeText(TaskSystemDef::TaskSystem_Once)));
				}
				else
				{
					TxtTips.SetText(FText::Format(NeonL10N::GetCodeText(TaskSystemDef::TaskSystem_Main_ResetTip), ResetGameCount));
				}
			}

			ESubTaskStetType StateType = SubTaskMap[SubTaskId].State;
			if (StateType < ESubTaskStetType::Completed && SubTaskMap[SubTaskId].TaskType == ETaskType::ReachMoney)
			{
				auto UIDataObserveSys = UNeonClientSysMgr::Get().UIDataObserveSys;
				if (UIDataObserveSys != nullptr)
				{
					bIsListen = true;
					UIDataObserveSys.AddListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this, n"OnMoneyDataChange");
				}
			}
		}
	}

	private void ResetData()
	{
		SubTaskId = 0;
		if (bIsListen)
		{
			auto UIDataObserveSys = UNeonClientSysMgr::Get().UIDataObserveSys;
			if (UIDataObserveSys != nullptr)
			{
				UIDataObserveSys.RemoveListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this);
			}
		}
	}

	UFUNCTION()
	void OnMoneyDataChange(int32 IntMoneyType, int32 MoneyCount)
	{
		if (IntMoneyType != int32(EMoneyType::Common)) return;

		const auto& SubTaskMap = UTaskSystemMgr::Get().GetSubTaskDataMap();
		if (SubTaskMap.Contains(SubTaskId))
		{
			auto TargetStr = String::Conv_IntToString(SubTaskMap[SubTaskId].TargetProgress);
			TxtNmb.SetText(FText::FromString(FString::Format("{0}/{1}", String::Conv_IntToString(MoneyCount), TargetStr)));
		}
	}

	UFUNCTION()
	void OnBtnClicked()
	{
		const auto& SubTaskMap = UTaskSystemMgr::Get().GetSubTaskDataMap();
		if (SubTaskMap.Contains(SubTaskId))
		{
			if(SubTaskMap[SubTaskId].GetIsInitiativeSubmit() && SubTaskMap[SubTaskId].State == ESubTaskStetType::InProgress)
			{
				if(SubTaskMap[SubTaskId].GetCurrentProgress() < SubTaskMap[SubTaskId].TargetProgress)
				{
					ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText(TaskSystemDef::TaskSystem_ItemDeficiency));
				}	
				else
				{
					UTaskSystemMgr::Get().RequestTaskFinishMsg(SubTaskMap[SubTaskId].ParentID, SubTaskId);
				}
			}
		}
	}
}