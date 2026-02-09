
event void FOnConfirmSelectMap(int32 ModeId, int32 MapId);

class USelectMap : UWndBase
{
	private UNeonRoomMgrSubSystem RoomMgr;
	FOnConfirmSelectMap OnConfirmSelectMap;
	private TArray<FTableCfg_PlayMode> PlayModeCfgs;
	private int32 SelectedModeIndex = 0;
	private int32 HoverMapItemIndex = 0;
	private bool bFirstShow = false;
	private int32 CurrentModeMapsNum = 0;
	private int32 SelectedMapItemIndex = 0;

	UPROPERTY()
	private UCommonTextBlock TxtSubtitle;
	UPROPERTY()
	private ULoopAutoSizeScrollBox LoopScrollMap;
	UPROPERTY()
	private UCommonActivatableWidgetSwitcher TaskBtn;
	UPROPERTY()
	private UCommonActivatableWidgetSwitcher RandomBtn;
	UPROPERTY()
	private UCommonActivatableWidgetSwitcher TrainBtn;

	UPROPERTY()
	private UImage ImgNormalTaskIcon;
	UPROPERTY()
	private UImage ImgNormalRandomIcon;
	UPROPERTY()
	private UImage ImgTrainRandomIcon;

	private const FName _TickTag_SelectMap = n"SelectMap";
	
	UFUNCTION(BlueprintOverride)
	private void OnCreated()
	{
		TxtSubtitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtSubtitle"));
		LoopScrollMap = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"LoopScrollMap"));
		TaskBtn = Cast<UCommonActivatableWidgetSwitcher>(UMGWidget.FindChildWidget(n"TaskBtn"));
		RandomBtn = Cast<UCommonActivatableWidgetSwitcher>(UMGWidget.FindChildWidget(n"RandomBtn"));
		TrainBtn = Cast<UCommonActivatableWidgetSwitcher>(UMGWidget.FindChildWidget(n"TrainBtn"));

		UButton LeftBtn = Cast<UButton>(UMGWidget.FindChildWidget(n"LeftBtn"));
		LeftBtn.OnClicked.AddUFunction(this, n"OnLeftBtnClick");

		UButton RightBtn = Cast<UButton>(UMGWidget.FindChildWidget(n"RightBtn"));
		RightBtn.OnClicked.AddUFunction(this, n"OnRightBtnClick");

		UButton BtnSwitcherLeft = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSwitcherLeft"));
		BtnSwitcherLeft.OnClicked.AddUFunction(this, n"OnBtnSwitcherLeftClick");
		UButton BtnSwitcherRight = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSwitcherRight"));
		BtnSwitcherRight.OnClicked.AddUFunction(this, n"OnBtnSwitcherRightClick");

		UButton BtnQuit = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnQuit"));
		BtnQuit.OnClicked.AddUFunction(this, n"OnBtnQuitClick");
		UButton BtnTaskClick = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnTaskClick"));
		BtnTaskClick.OnClicked.AddUFunction(this, n"OnBtnTaskClick");
		UButton BtnRandomClick = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnRandomClick"));
		BtnRandomClick.OnClicked.AddUFunction(this, n"OnBtnRandomClick");
		UButton BtnTrainClick = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnTrainClick"));
		BtnTrainClick.OnClicked.AddUFunction(this, n"OnBtnTrainClick");

		ImgNormalTaskIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgNormalTaskIcon"));
		ImgNormalRandomIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgNormalRandomIcon"));
		ImgTrainRandomIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgTrainRandomIcon"));

		UMGWidget.bIsFocusable = false;
		RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
		RegisterUIInputActionByTag(GameplayTags::UI_Action_PreviousTab);
		RegisterUIInputActionByTag(GameplayTags::UI_Action_NextTab);
		RegisterUIInputActionByTag(GameplayTags::UI_Action_PreviousItem);
		RegisterUIInputActionByTag(GameplayTags::UI_Action_NextItem);
	}

	UFUNCTION(BlueprintOverride)
	private void OnShow()
	{
		LoopScrollMap.OnRefreshItemByStep.AddUFunction(this, n"OnItemFreshed");
		RoomMgr = UNeonClientSysMgr::Get().NeonRoomMgrSys;
		if (!IsValid(RoomMgr))
		{
			Log("UCreateRoomDialog::OnShow RoomMgr Is InValid");
			return;
		}
		//请求一次游戏模式配置
		RoomMgr.NotifyQueryPlayModeCfgMsgEvent.AddUFunction(this, n"OnNotifyQueryPlayModeCfg");
		UC2SQueryPlayModeCfgMsgObject Data = Cast<UC2SQueryPlayModeCfgMsgObject>(NewObject(this, UC2SQueryPlayModeCfgMsgObject));
		RoomMgr.RequestC2SQueryPlayModeCfgMsg(Data);

		auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag_SelectMap);
        TickMgr.RegisterTick(_TickTag_SelectMap, 0, FOnCommonTickFired(this, n"Tick"));
	}

	UFUNCTION()
    private void Tick(float32 InDeltaTime)
    {
		LoopScrollMap.CallTick();
	}

	UFUNCTION(BlueprintOverride)
	private void OnHide()
	{
		auto TickMgr = GetOrCreateTickContainer();
		TickMgr.UnRegisterTick(_TickTag_SelectMap);
		LoopScrollMap.OnRefreshItemByStep.Unbind(this, n"OnItemFreshed");
		LoopScrollMap.SetItemCount(0);
		LoopScrollMap.ReleaseAllItems();
	}

	UFUNCTION(BlueprintOverride)
	private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
	{
		if (InputTag == GameplayTags::UI_Action_Escape)
		{
			Hide();
		}

		else if (InputTag == GameplayTags::UI_Action_PreviousTab)
		{
			LeftSwitchMode();
		}

		else if (InputTag == GameplayTags::UI_Action_NextTab)
		{
			RightSwitchMode();
		}

		else if (InputTag == GameplayTags::UI_Action_PreviousItem)
		{
			OnBtnSwitcherLeftClick();
		}

		else if (InputTag == GameplayTags::UI_Action_NextItem)
		{
			OnBtnSwitcherRightClick();
		}
	}

	UFUNCTION()
	private void OnLeftBtnClick()
	{
		LeftSwitchMode();
	}

	UFUNCTION()
	private void OnRightBtnClick()
	{
		RightSwitchMode();
	}

	UFUNCTION()
	private void OnBtnQuitClick()
	{
		Hide();
	}

	UFUNCTION()
	private void OnBtnTaskClick()
	{
		if(PlayModeCfgs.IsValidIndex(0))
		{
			SwitchMode(PlayModeCfgs[0].ModeID);
		}
	}

	UFUNCTION()
	private void OnBtnRandomClick()
	{
		if(PlayModeCfgs.IsValidIndex(1))
		{
			SwitchMode(PlayModeCfgs[1].ModeID);
		}
	}

	UFUNCTION()
	private void OnBtnTrainClick()
	{
		if(PlayModeCfgs.IsValidIndex(2))
		{
			SwitchMode(PlayModeCfgs[2].ModeID);
		}
		
	}

	UFUNCTION()
	private void OnBtnSwitcherLeftClick()
	{
		if(HoverMapItemIndex > 0)
		{
			HoverMapItemIndex--;
			LoopScrollMap.RefreshAllItems();
		}
	}

	UFUNCTION()
	private void OnBtnSwitcherRightClick()
	{
		if(HoverMapItemIndex < CurrentModeMapsNum - 1)
		{
			HoverMapItemIndex++;
			LoopScrollMap.RefreshAllItems();
		}
	}

	private void LeftSwitchMode()
	{
		if (SelectedModeIndex > 0)
		{
			SwitchMode(PlayModeCfgs[SelectedModeIndex - 1].ModeID);
		}
	}

	private void RightSwitchMode()
	{
		if (SelectedModeIndex < PlayModeCfgs.Num() - 1)
		{
			SwitchMode(PlayModeCfgs[SelectedModeIndex + 1].ModeID);
		}
	}

	private void UpdateMapList(const int32& InModeId)
	{
		HoverMapItemIndex = 0;
		bFirstShow = true;
		LoopScrollMap.ReleaseAllItems();
		FServerSendedPlayModeCfg PlayModeCfg = RoomMgr.GetServerSendedPlayModeCfg(InModeId);
		CurrentModeMapsNum = PlayModeCfg.RelatedMapId.Num();
		// 至少四个图，没有显示为空图
		int32 ItemCount = 4;
		if (CurrentModeMapsNum > ItemCount)
		{
			ItemCount = CurrentModeMapsNum;
		}
		LoopScrollMap.SetItemCount(ItemCount);
	}

	private void SetSelectMode(int32 InModeID)
	{
		bool bFoundPlayModeCfg = false;
		FTableCfg_PlayMode SelectPlayModeCfg;
		for (int32 i = 0; i < PlayModeCfgs.Num(); i++)
		{
			if (PlayModeCfgs[i].ModeID == InModeID)
			{
				bFoundPlayModeCfg = true;
				SelectedModeIndex = i;
				SelectPlayModeCfg = PlayModeCfgs[i];
				break;
			}
		}

		if (bFoundPlayModeCfg)
		{
			TxtSubtitle.SetText(SelectPlayModeCfg.ModeDesc);
			UpdateMapList(GetCurrentSelectedModeID());
			TaskBtn.SetActiveWidgetIndex(SelectedModeIndex == 0 ? 1 : 0);
			RandomBtn.SetActiveWidgetIndex(SelectedModeIndex == 1 ? 1 : 0);
			TrainBtn.SetActiveWidgetIndex(SelectedModeIndex == 2 ? 1 : 0);
		}
		else
		{
			Error("USelectMap::SetSelectMode SelectPlayModeCfg Is not found");
		}
	}

	private void SwitchMode(int32 InModeID)
	{
		//重置选择的地图
		SelectedMapItemIndex = 0;
		SetSelectMode(InModeID);
	}

	private int32 GetCurrentSelectedModeID()
	{
		return PlayModeCfgs[SelectedModeIndex].ModeID;
	}

	UFUNCTION()
	private void OnItemFreshed(UWidget InItem, int32 InIndex)
	{
		USelectMapItem SelectMapItem = Cast<USelectMapItem>(InItem);
		if (!IsValid(SelectMapItem))
			return;
		int32 MapId = 0;
		FServerSendedPlayModeCfg PlayModeCfg = RoomMgr.GetServerSendedPlayModeCfg(GetCurrentSelectedModeID());
		if (PlayModeCfg.RelatedMapId.IsValidIndex(InIndex))
		{
			MapId = PlayModeCfg.RelatedMapId[InIndex];
		}
		bool InitHover = false;
		if(!bFirstShow && InIndex == HoverMapItemIndex) InitHover = true;
		SelectMapItem.SetData(InIndex, GetCurrentSelectedModeID(), MapId, InitHover, bFirstShow);
		if(bFirstShow)
		{
			if(InIndex == SelectedMapItemIndex)
			{
				SelectMapItem.SetMapDisplayType(EMapDisplayType::Select);
				bFirstShow = false;
			}
		}
		SelectMapItem.OnSelectMapItemConfirmEvent.AddUFunction(this, n"OnSelectMapItemConfirm");
		SelectMapItem.OnMouseEnterMapItemEvent.AddUFunction(this, n"OnMouseEnterMapItem");
	}

	
	UFUNCTION()
	private void OnSelectMapItemConfirm(int32 InIndex, int32 InModeId, int32 InMapId)
	{
		Log(f"SelectMap.OnSelectMapItemConfirm, 选择的ModeID:{InModeId}, 地图ID:{InMapId}");
		SelectedMapItemIndex = InIndex;
		OnConfirmSelectMap.Broadcast(InModeId, InMapId);
		Hide();
	}

	UFUNCTION()
	private void OnMouseEnterMapItem(int32 InIndex)
	{
		HoverMapItemIndex = InIndex;
		LoopScrollMap.RefreshAllItems();
	}

	UFUNCTION()
	private void OnNotifyQueryPlayModeCfg()
	{
		PlayModeCfgs = RoomMgr.GetPlayModeCfgs();

		if (!PlayModeCfgs.IsEmpty())
		{
			if(SelectedModeIndex != 0)
			{
				SetSelectMode(PlayModeCfgs[SelectedModeIndex].ModeID);
			}
			else
			{
				SetSelectMode(RoomMgr.GetDefaultSelectedModeID());
			}

			if(PlayModeCfgs.Num() < 2)
			{
				ImgNormalRandomIcon.SetRenderOpacity(0.3);
				ImgTrainRandomIcon.SetRenderOpacity(0.3);
			}
			else if(PlayModeCfgs.Num() < 3)
			{
				ImgTrainRandomIcon.SetRenderOpacity(0.3);
			}
		}
		else
		{
			Log("USelectMap::OnShow PlayMode Table Is Empty");
		}

	}
}
