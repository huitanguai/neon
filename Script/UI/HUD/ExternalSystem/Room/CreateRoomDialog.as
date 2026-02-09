class UCreateRoomDialog : UWndBase
{
    UCommonTextBlock WarMapNameText;
    UCommonTextBlock IPText;
    UCommonTextBlock TxtDiff;
    UEditableTextBox WarNameInBox;
    UEditableTextBox PasswordInBox;
    UButton CreateBtn;
    UButton BtnSwitch;
    UButton BtnDiffSelect;
    UImage ImgUnfold;
    USelectList DiffSelectList;
    UButton Btn_Esc;
    UCommonTextBlock TxtStart_1;

    // UPROPERTY(BindWidgetAnim, Transient)
	// UWidgetAnimation AnimStart;
    // UPROPERTY(BindWidgetAnim, Transient)
	// UWidgetAnimation AnimOut;
	UWidgetAnimation AnimSwitch;
	UWidgetAnimation AnimListOn;

    UPROPERTY(Transient, EditAnywhere, Category = "Config")
    UTexture2D TNormal;
    UPROPERTY(Transient, EditAnywhere, Category = "Config")
    UTexture2D TClick;

    UPROPERTY(Transient, Category = "Config|Sound",meta = (DisplayName = "选择难度按钮点击音效"))
    TSoftObjectPtr<UAkAudioEvent> BtnDiffSelectClickSound;
    UPROPERTY(Transient, Category = "Config|Sound",meta = (DisplayName = "选择难度按钮悬停音效"))
    TSoftObjectPtr<UAkAudioEvent> BtnDiffSelectHoveredSound;
    UPROPERTY(Transient, Category = "Config|Sound",meta = (DisplayName = "选择难度按钮离开悬停音效"))
    TSoftObjectPtr<UAkAudioEvent> BtnDiffSelectUnhoveredSound;

    int32 SelectModeID = 0;
    int32 SelectMapID = 0;
    int32 SelectDifficultyID = 0;
    bool bPreDiffListVisity = false;

    FGameplayMessageListenerHandle OnCreateResponseH;
    UNeonRoomMgrSubSystem RoomMgr;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        CreateBtn = Cast<UButton>(UMGWidget.FindChildWidget(n"CreateBtn"));
        BtnSwitch = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSwitch"));
        BtnDiffSelect = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnDiffSelect"));
        DiffSelectList = Cast<USelectList>(UMGWidget.FindChildWidget(n"DiffSelectList"));
        WarMapNameText = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"WarMapNameText"));
        IPText = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"IPText"));
        TxtDiff = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtDiff"));
        WarNameInBox = Cast<UEditableTextBox>(UMGWidget.FindChildWidget(n"WarNameInBox"));
        PasswordInBox = Cast<UEditableTextBox>(UMGWidget.FindChildWidget(n"PasswordInBox"));
        Btn_Esc = Cast<UButton>(UMGWidget.FindChildWidget(n"Btn_Esc"));
        TxtStart_1 = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtStart_1"));

        CreateBtn.OnClicked.AddUFunction(this, n"OnCreateBtnClick");
        CreateBtn.OnHovered.AddUFunction(this, n"OnCreateBtnHovered");
        CreateBtn.OnUnhovered.AddUFunction(this, n"OnCreateBtnUnHovered");
        BtnSwitch.OnClicked.AddUFunction(this, n"OnBtnSwitchClick");
        BtnDiffSelect.OnClicked.AddUFunction(this, n"OnBtnDiffSelectClick");
        BtnDiffSelect.OnHovered.AddUFunction(this, n"OnBtnDiffSelectHovered");
        BtnDiffSelect.OnUnhovered.AddUFunction(this, n"OnBtnDiffSelectUnHovered");
        DiffSelectList.OnItemUpdate.AddUFunction(this, n"OnItemUpdateHandle");
        DiffSelectList.OnItemSelected.AddUFunction(this, n"OnItemSelectedHandle");
        WarNameInBox.OnTextChanged.AddUFunction(this, n"OnWarNameChangeHandle");
        Btn_Esc.OnClicked.AddUFunction(this, n"OnBtn_EscClick");

        AnimSwitch = UMGWidget.GetAnimationByName(n"AnimSwitch");
        AnimListOn = UMGWidget.GetAnimationByName(n"AnimListOn");

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        RoomMgr = UNeonClientSysMgr::Get().NeonRoomMgrSys;
        if(!IsValid(RoomMgr))
        {
            Log("UCreateRoomDialog::OnShow RoomMgr Is InValid");
            return;
        }
        RoomMgr.NotifyQueryPlayModeCfgMsgEvent.AddUFunction(this, n"OnNotifyQueryPlayModeCfg");

        UC2SQueryPlayModeCfgMsgObject Data = Cast<UC2SQueryPlayModeCfgMsgObject>(NewObject(this, UC2SQueryPlayModeCfgMsgObject));
		RoomMgr.RequestC2SQueryPlayModeCfgMsg(Data);

        //PlayAnimation(AnimStart);
        FWidgetAnimationDynamicEvent BarAnimFinishEvent;
        BarAnimFinishEvent.BindUFunction(this, n"OnAnimListOnFinish");
        UMGWidget.BindToAnimationFinished(AnimListOn, BarAnimFinishEvent);
        
        RoomMgr.RoomCreateEvent.AddUFunction(this, n"OnCreateResponse");

        WarNameInBox.SetHintText(NeonL10N::GetCodeText("Room_WorkMiracles"));
        
        UMGWidget.bIsFocusable = true;
        HUDUtil::PlayOpenSound(UMGWidget);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        auto RoomMgrSys = UNeonClientSysMgr::Get().NeonRoomMgrSys;
        RoomMgrSys.RoomCreateEvent.UnbindObject(this);

        HUDUtil::PlayCloseSound(UMGWidget);
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if(InputTag == GameplayTags::UI_Action_Escape)
        {
            Back();
        }
    }

    private void Back()
    {
        Hide();
        ViewUtil::ShowWnd(GameMainWndName::PrepareHall);
    }

    UFUNCTION()
    void OnItemUpdateHandle(UWidget InItem, int32 InIndex)
    {
        TArray<FTableCfg_GameModeDifficulty> GameModeDifficultyCfgs = RoomMgr.GetMapRelatedDifficultyCfgs(SelectMapID);
		if (GameModeDifficultyCfgs.Num() <= InIndex)
			return;

		USelectItem Item = Cast<USelectItem>(InItem);
		if (!IsValid(Item))
			return;

		Item.Text.SetText(CommonUtils::GetDifficulteDescTextByID(GameModeDifficultyCfgs[InIndex].DifficultyID));

		int TicketValue = GameModeDifficultyCfgs[InIndex].TicketValue;
		FText TicketText = Text::Conv_IntToText(TicketValue);
		Item.TxtNum.SetText(TicketText);

        // 十月CE版本可以强制获取8001铁东币来作为门票的币种，后续需要根据配置表优化
        //---------------------------- TODO ----------------------------
        int32 MoneyNum = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
        if(MoneyNum >= TicketValue)
        {
            Item.SetIsEnoughMoney(true); // 金币足够
        }
        else
        {
            Item.SetIsEnoughMoney(false); // 金币不足
        }

        // FButtonStyle NewStyle = Item.Button.WidgetStyle;
        // NewStyle.Normal.ResourceObject = Item.GetIndex() == DiffSelectList.GetSelectedIndex() ? TClick : TNormal;
        // NewStyle.Normal.TintColor = Item.GetIndex() == DiffSelectList.GetSelectedIndex() ? FLinearColor(1.0, 1.0, 1.0, 1.0) : FLinearColor(0.23074, 0.278894, 0.300544, 1.0);
        // Item.Button.SetStyle(NewStyle);
    }

    UFUNCTION()
    void OnItemSelectedHandle(UWidget InItem, int32 InIndex)
    {
        TArray<FTableCfg_GameModeDifficulty> GameModeDifficultyCfgs = RoomMgr.GetMapRelatedDifficultyCfgs(SelectMapID);
		if (GameModeDifficultyCfgs.Num() <= InIndex)
			return;

		USelectItem Item = Cast<USelectItem>(InItem);
		if(!IsValid(Item))
		    return;

		SelectDifficultyID = GameModeDifficultyCfgs[InIndex].DifficultyID;
		TxtDiff.SetText(RoomMgr.GetDiffNameBy(InIndex + 1));
        OnBtnDiffSelectClick();
    }

    FText PreWarName;
    UFUNCTION()
    void OnWarNameChangeHandle(const FText&in NewText)
    {
        const FString Content = NewText.ToString();
        if(!RoomMgr.IsValidRoomName(Content))
        {
            WarNameInBox.SetText(PreWarName);
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("RoomNameExceedsLimit"));
            return;
        }
        PreWarName = NewText;
    }

    UFUNCTION()
    void OnBtn_EscClick()
    {
        Back();
    }

    UFUNCTION()
    void OnCreateBtnClick()
    {
        if(!IsValid(RoomMgr))
        {
            Log(f"[Room] UCreateRoomDialog::OnCreateBtnClick RoomMgr Is InValid");
            return;
        }
        
        int32 DiffIndex = DiffSelectList.GetSelectedIndex();
        RoomMgr.RequestC2SCreateRoomMsg(
			DiffIndex,
			SelectDifficultyID,
			WarMapNameText.GetText().ToString(),
			WarNameInBox.GetText().ToString(),
			PasswordInBox.GetText().ToString(),
			SelectMapID);
    }

    UFUNCTION()
    void OnCreateBtnHovered()
    {
        CreateBtn.SetColorAndOpacity(DTConfigUtil::GetLinearColorByName(n"TextHoverColor"));
        TxtStart_1.SetColorAndOpacity(DTConfigUtil::GetLinearColorByName(n"TextHoverColor"));
    }

    UFUNCTION()
    void OnCreateBtnUnHovered()
    {
        CreateBtn.SetColorAndOpacity(DTConfigUtil::GetLinearColorByName(n"TextUnHoverColor"));
        TxtStart_1.SetColorAndOpacity(DTConfigUtil::GetLinearColorByName(n"TextUnHoverColor"));
    }

    UFUNCTION()
    void OnBtnSwitchClick()
    {
        FOnFinishAsyncCreateAndShowGameMainWnd BackCreate;
		BackCreate.BindUFunction(this, n"OnCreateSelectMap");
		ViewUtil::ShowWndBack(GameMainWndName::SelectMap, BackCreate);
    }

    UFUNCTION()
	void OnCreateSelectMap(UWndBase NewWndObject)
	{
		USelectMap SelectMap = Cast<USelectMap>(NewWndObject);
		if (!IsValid(SelectMap))
			return;
		SelectMap.OnConfirmSelectMap.AddUFunction(this, n"OnSelectMapItemConfirm");
	}

	UFUNCTION()
	private void OnSelectMapItemConfirm(int32 InModeId, int32 InMapId)
	{
		SetSelectModeID(InModeId);
        SetSelectMapID(InMapId);
	}

    UFUNCTION()
	private void OnNotifyQueryPlayModeCfg()
	{
		SetSelectModeID(RoomMgr.GetDefaultSelectedModeID());
		TArray<int32> DefaultMapIds = RoomMgr.GetPlayModeRelatedMapIds(RoomMgr.GetDefaultSelectedModeID());
		if (!DefaultMapIds.IsEmpty())
		{
			SetSelectMapID(DefaultMapIds[0]);
		}
	}

    UFUNCTION()
    void OnBtnDiffSelectClick()
    {
        bPreDiffListVisity = ViewUtil::GetActive(DiffSelectList);
        if(bPreDiffListVisity)
        {
            PlayUIAnimation(n"AnimListOn", 1, EUMGSequencePlayMode::Reverse);
        }
        else
        {
            ViewUtil::SetActive(DiffSelectList, true);
            PlayUIAnimation(n"AnimListOn", 1, EUMGSequencePlayMode::Forward);
        }
        
        if(IsValid(BtnDiffSelectClickSound.Get()))
            AkGameplay::PostEvent(BtnDiffSelectClickSound.Get(), UMGWidget.GetOwningPlayer(), 0); 
    }

    UFUNCTION()
    void OnBtnDiffSelectHovered()
    {
        FLinearColor HoverColor = DTConfigUtil::GetLinearColorByName(n"TextHoverColor");
        TxtDiff.SetColorAndOpacity(HoverColor);
        if(IsValid(BtnDiffSelectHoveredSound.Get()))
            AkGameplay::PostEvent(BtnDiffSelectHoveredSound.Get(), UMGWidget.GetOwningPlayer(), 0);
    }

    UFUNCTION()
    void OnBtnDiffSelectUnHovered()
    {
        FLinearColor UnHoverColor = DTConfigUtil::GetLinearColorByName(n"TextUnHoverColor");
        TxtDiff.SetColorAndOpacity(UnHoverColor);
        if(IsValid(BtnDiffSelectUnhoveredSound.Get()))
            AkGameplay::PostEvent(BtnDiffSelectUnhoveredSound.Get(), UMGWidget.GetOwningPlayer(), 0);
    }

    UFUNCTION()
    void OnAnimListOnFinish()
    {
        if(bPreDiffListVisity)
            ViewUtil::SetActive(DiffSelectList, false);
    }

    UFUNCTION()
    void OnCreateResponse(int32 InErrorCode, URoomInfoObject InInfo)
    {
        if(InErrorCode != UProtoErrorCode::Success())
        {
            Log(f"[Room] URoomTeam::OnCreateResponse Leave Error ErrorCode={InErrorCode}");
            return;
        }

        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(!IsValid(UIMgr))
        {
            PrintError("UCreateRoomDialog::OnCreateResponse UIMgr Is InValid");
            return;
        }
        Hide();

        // 打开RoomTeam界面
		ViewUtil::ShowWnd(GameMainWndName::RoomTeam);
        URoomTeam RoomTeam = Cast<URoomTeam>(ViewUtil::GetWnd(GameMainWndName::RoomTeam));
        if(IsValid(RoomTeam))
        {
            RoomTeam.SetData(InInfo);
        }
    }

    void SetSelectModeID(int32 InID)
	{
        SelectModeID = InID;
		IPText.SetText(RoomMgr.GetPlayModeCfgByModeID(InID).ModeName);
	}

	void SetSelectMapID(int32 InID)
	{
		SelectMapID = InID;
		WarMapNameText.SetText(RoomMgr.GetMapNameByMapID(InID));
		DiffSelectList.SetCount(RoomMgr.GetMapRelatedDifficultyCfgs(InID).Num());
        //默认选第一个难度
        USelectItemBase Item = DiffSelectList.GetItemByIndex(0);
        if(IsValid(Item))
        {
            Item.Select();
        }
        ViewUtil::SetActive(DiffSelectList, false);
	}
}