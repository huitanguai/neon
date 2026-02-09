
/** 队伍界面 */
class URoomTeam : UWndBase
{
    /** 控件 */
    UCommonTextBlock TxtRoom;
    UCommonTextBlock TxtRoomName;
    UCommonTextBlock TxtPassword;
    UCommonTextBlock TxtGameMap;
    UButton BtnEditName;
    UButton BtnEditPassword;
    UButton BtnSwitch;
    UButton BtnDiffSelect;
    USelectList DiffSelectList;
    UCommonTextBlock TxtDiff;
    UCanvasPanel FramePop;
    UImage ImgBgRoom;
    UButton BtnOut;
    UCanvasPanel FrameRoom;

    URoomTeamMemberItem WBPTeamMember01;
    URoomTeamMemberItem WBPTeamMember02;
    URoomTeamMemberItem WBPTeamMember03;
    URoomTeamMemberItem WBPTeamMember04;

    UOverlay FrameDiffselectMap;

    UCommonTextBlock CommonTextBlock_72;

    /** 动画 */
	UWidgetAnimation AnimListOn;

    /** 临时变量 */
    private UNeonRoomMgrSubSystem RoomMgr;
    private UGameplayMessageSubsystem MessMgr;
    private UScriptNeonUIManagerSubsystem UIMgr;
    private UNeonEquipmentSubsystem EquipMgr;

    private URoomInfoObject RoomInfo;

    int32 SelectMapID = 0;
    int32 SelectDifficultyID = 0;
    private int32 SelectWarMapNameIndex = 0;
    private bool bPreDiffListVisity = false;
    private bool bDiffListVisity = false;
    private int32 ChangeType = 1;   //1:房间名字; 2:难度等级; 3:房间密码; 4:地图标识

    UPROPERTY(Category = "Config|Sound",meta = (DisplayName = "选择难度按钮点击音效"))
    TSoftObjectPtr<UAkAudioEvent> BtnDiffSelectClickSound;
    UPROPERTY(Category = "Config|Sound",meta = (DisplayName = "选择难度按钮悬停音效"))
    TSoftObjectPtr<UAkAudioEvent> BtnDiffSelectHoveredSound;
    UPROPERTY(Category = "Config|Sound",meta = (DisplayName = "选择难度按钮离开悬停音效"))
    TSoftObjectPtr<UAkAudioEvent> BtnDiffSelectUnhoveredSound;

    private FCommonVerifyPopupData _PopupWndTextData;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        TxtRoom = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtRoom"));
        TxtRoomName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtRoomName"));
        TxtPassword = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtPassword"));
        TxtGameMap = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtGameMap"));
        BtnEditName = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnEditName"));
        BtnEditPassword = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnEditPassword"));
        BtnSwitch = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSwitch"));
        BtnDiffSelect = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnDiffSelect"));
        DiffSelectList = Cast<USelectList>(UMGWidget.FindChildWidget(n"DiffSelectList"));
        TxtDiff = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtDiff"));
        FramePop = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FramePop"));
        ImgBgRoom = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgBgRoom"));
        BtnOut = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnOut"));
        FrameRoom = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameRoom"));

        UUMGExtUserWidget TeamMemberWidget01 = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBPTeamMember01"));
        if(IsValid(TeamMemberWidget01))
        {
            WBPTeamMember01 = Cast<URoomTeamMemberItem>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(URoomTeamMemberItem.Get(), TeamMemberWidget01));
        }
        UUMGExtUserWidget TeamMemberWidget02 = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBPTeamMember02"));
        if(IsValid(TeamMemberWidget02))
        {
            WBPTeamMember02 = Cast<URoomTeamMemberItem>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(URoomTeamMemberItem.Get(), TeamMemberWidget02));
        }
        UUMGExtUserWidget TeamMemberWidget03 = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBPTeamMember03"));
        if(IsValid(TeamMemberWidget03))
        {
            WBPTeamMember03 = Cast<URoomTeamMemberItem>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(URoomTeamMemberItem.Get(), TeamMemberWidget03));
        }
        UUMGExtUserWidget TeamMemberWidget04 = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBPTeamMember04"));
        if(IsValid(TeamMemberWidget04))
        {
            WBPTeamMember04 = Cast<URoomTeamMemberItem>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(URoomTeamMemberItem.Get(), TeamMemberWidget04));
        }

        // WBPTeamMember01 = Cast<URoomTeamMemberItem>(UMGWidget.FindChildWidget(n"WBPTeamMember01"));
        // WBPTeamMember02 = Cast<URoomTeamMemberItem>(UMGWidget.FindChildWidget(n"WBPTeamMember02"));
        // WBPTeamMember03 = Cast<URoomTeamMemberItem>(UMGWidget.FindChildWidget(n"WBPTeamMember03"));
        // WBPTeamMember04 = Cast<URoomTeamMemberItem>(UMGWidget.FindChildWidget(n"WBPTeamMember04"));

        FrameDiffselectMap = Cast<UOverlay>(UMGWidget.FindChildWidget(n"FrameDiffselectMap"));

        CommonTextBlock_72 = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"CommonTextBlock_72"));

        BtnSwitch.OnClicked.AddUFunction(this, n"OnBtnSwitchClick");
        BtnDiffSelect.OnClicked.AddUFunction(this, n"OnBtnDiffSelectClick");
        BtnDiffSelect.OnHovered.AddUFunction(this, n"OnBtnDiffSelectHovered");
        BtnDiffSelect.OnUnhovered.AddUFunction(this, n"OnBtnDiffSelectUnHovered");
        DiffSelectList.OnItemUpdate.AddUFunction(this, n"OnItemUpdateHandle");
        DiffSelectList.OnItemSelected.AddUFunction(this, n"OnItemSelectedHandle");
        BtnEditName.OnClicked.AddUFunction(this, n"OnBtnEditNameClick");
        BtnEditPassword.OnClicked.AddUFunction(this, n"OnBtnEditPasswordClick");;
        BtnOut.OnClicked.AddUFunction(this, n"OnBtnOutClick");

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
            Log("[Room] URoomTeam::OnShow RoomMgr Is InValid");
            return;
        }

        MessMgr = UGameplayMessageSubsystem::Get();
        if(!IsValid(MessMgr))
        {
            Log("[Room] URoomTeam::OnShow MessMgr Is InValid");
            return;
        }

        UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(!IsValid(UIMgr))
        {
            Log("[Room] URoomTeam::OnShow UIMgr Is InValid");
            return;
        }

        EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
        if(!IsValid(EquipMgr))
        {
            Log("[Room] URoomTeam::OnShow EquipMgr Is InValid");
            return;
        }

        // 切换到房间小队聊天
        auto NeonChatSystem = UNeonClientSysMgr::Get().NeonChatSys;
        if(!IsValid(NeonChatSystem))
        {
            Log("[Room] URoomTeam::OnShow NeonChatSystem Is InValid");
            return;
        }
        NeonChatSystem.SwitchChatView(EChatViewType::InTeam);

        FWidgetAnimationDynamicEvent BarAnimFinishEvent;
        BarAnimFinishEvent.BindUFunction(this, n"OnAnimListOnFinish");
        UMGWidget.BindToAnimationFinished(AnimListOn, BarAnimFinishEvent);

        RoomMgr.RoomLeaveEvent.AddUFunction(this, n"OnLeaveResponse");
        RoomMgr.RoomMemberListEvent.AddUFunction(this, n"OnMemberResponse");
        RoomMgr.NotifyRoomStartEvent.AddUFunction(this, n"OnNotifyStartResponse");
        RoomMgr.ModifyRoomEvent.AddUFunction(this, n"OnModifueResponse");
        RoomMgr.NotifyModifyRoomEvent.AddUFunction(this, n"OnNotifyModifueResponse");
        EquipMgr.SlotEquipEvent.AddUFunction(this, n"OnSlotEquipResponse");
        EquipMgr.SlotListEvent.AddUFunction(this, n"OnSlotEquipResponse");

        // TMap<int32, FText> ModeIDToNameDic = RoomMgr.GetModeIDToNameDic();
        // ModeIDToNameDic.GetKeys(WarModeIDListCfg);
        // ModeIDToNameDic.GetValues(WarMapNameTextCfg);
        // SetSelectModeID(WarModeIDListCfg[0]);
        // DiffSelectList_1.SetCount(WarModeIDListCfg.Num());

        // HUDUtil::ShowMouseAndFocusWidget(this);
        HUDUtil::PlayOpenSound(UMGWidget);

        ViewUtil::SetActive(FramePop, false);

        //默认显示4个空，防止UI闪烁
        TArray<URoomMemberInfoObject> TmpMemberList;
        TmpMemberList.Add(nullptr);
        TmpMemberList.Add(nullptr);
        TmpMemberList.Add(nullptr);
        TmpMemberList.Add(nullptr);
        OnMemberResponse(0,TmpMemberList);

        UC2SQueryRoomMemberMsgObject Data = Cast<UC2SQueryRoomMemberMsgObject>(NewObject(this, UC2SQueryRoomMemberMsgObject));
        RoomMgr.RequestC2SQueryRoomMemberMsg(Data);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        RoomMgr.RoomLeaveEvent.Unbind(this, n"OnLeaveResponse");
        RoomMgr.RoomMemberListEvent.Unbind(this, n"OnMemberResponse");
        RoomMgr.NotifyRoomStartEvent.Unbind(this, n"OnNotifyStartResponse");
        RoomMgr.ModifyRoomEvent.Unbind(this, n"OnModifueResponse");
        RoomMgr.NotifyModifyRoomEvent.Unbind(this, n"OnNotifyModifueResponse");
        EquipMgr.SlotEquipEvent.Unbind(this, n"OnSlotEquipResponse");
        EquipMgr.SlotListEvent.Unbind(this, n"OnSlotEquipResponse");
        
        // HUDUtil::HideMouseAndCancelFocusWidget(this);
        HUDUtil::PlayCloseSound(UMGWidget);
    }

    UFUNCTION(BlueprintOverride)
    private void OnPostShow()
    {
        Log("URoomTeam::OnPostShow");

        for(UWidget Widget : FrameRoom.GetAllChildren())
        {
            Widget.SetRenderOpacity(1.f);
        }
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if(InputTag == GameplayTags::UI_Action_Escape)
        {
            ShowVerifyPopup(NeonL10N::GetCodeText("ConfirmLeaveRoom"));
        }
    }

    void SetData(URoomInfoObject InRoomInfo)
    {
        RoomInfo = InRoomInfo;
        UpdateRoomInfo(InRoomInfo);
    }

    void ShowVerifyPopup(FText Title)
    {
        _PopupWndTextData.TitleText = Title;
        ViewUtil::HideWnd(GameMainWndName::CommonVerifyPopup);
        ViewUtil::ShowWndBack(GameMainWndName::CommonVerifyPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"_OnFinishCreateSecondConfirmWnd"));
    }

    UFUNCTION()
    private void _OnFinishCreateSecondConfirmWnd(UWndBase ConfirmWnd)
    {
        auto CommonVerifyPopup = Cast<UCommonVerifyPopup>(ConfirmWnd);
        if(IsValid(CommonVerifyPopup))
        {
            CommonVerifyPopup.SetData(_PopupWndTextData);
            CommonVerifyPopup.OnEnter.AddUFunction(this, n"OnVerifyEnterHandle");
            CommonVerifyPopup.OnCancel.AddUFunction(this, n"OnVerifyCancelHandle");
        }
    }

    void HideVerifyPopup()
    {
        ViewUtil::HideWnd(GameMainWndName::CommonVerifyPopup);
    }

    UFUNCTION()
    void OnVerifyEnterHandle()
    {
        UC2SLeaveRoomMsgObject Data = Cast<UC2SLeaveRoomMsgObject>(NewObject(this, UC2SLeaveRoomMsgObject));
        RoomMgr.RequestC2SLeaveRoomMsg(Data);
        HideVerifyPopup();
    }

    UFUNCTION()
    void OnVerifyCancelHandle()
    {
        HideVerifyPopup();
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
		UC2SModifueRoomMsgObject Data = Cast<UC2SModifueRoomMsgObject>(NewObject(this, UC2SModifueRoomMsgObject));
        Data.SetDataType(4);
        //Data.SetStrValue(FString(f"{InMapId}"));
        Data.SetIntValue(InMapId);
        RoomMgr.RequestC2SModifueRoomMsg(Data);
	}

    UFUNCTION()
    void OnBtnOutClick()
    {
        ShowVerifyPopup(NeonL10N::GetCodeText("ConfirmLeaveRoom"));
    }

    UFUNCTION()
    void OnBtnDiffSelectClick()
    {
        if(RoomMgr.IsRoomOwner(RoomInfo))
        {
            bPreDiffListVisity = ViewUtil::GetActive(DiffSelectList);
            if(bPreDiffListVisity)
            {
                // PlayAnimation(AnimListOn, 0.f, 1, EUMGSequencePlayMode::Reverse);
                PlayUIAnimation(n"AnimListOn", 1, EUMGSequencePlayMode::Reverse);
            }
            else
            {
                ViewUtil::SetActive(DiffSelectList, true);
                // PlayAnimation(AnimListOn, 0.f, 1, EUMGSequencePlayMode::Forward);
                PlayUIAnimation(n"AnimListOn", 1, EUMGSequencePlayMode::Forward);
            }
        }
        if(IsValid(BtnDiffSelectClickSound.Get()))
            AkGameplay::PostEvent(BtnDiffSelectClickSound.Get(), UMGWidget.GetOwningPlayer(), 0);
    }

    UFUNCTION()
    void OnBtnDiffSelectHovered()
    {
        //TxtDiff.SetColorAndOpacity(FLinearColor(0.00, 0.00, 0.00));
        if(IsValid(BtnDiffSelectHoveredSound.Get()))
            AkGameplay::PostEvent(BtnDiffSelectHoveredSound.Get(), UMGWidget.GetOwningPlayer(), 0);
    }

    UFUNCTION()
    void OnBtnDiffSelectUnHovered()
    {
        //TxtDiff.SetColorAndOpacity(FLinearColor(1.0, 1.0, 1.0, 1.0));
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
    void OnItemUpdateHandle(UWidget InItem, int32 InIndex)
    {
        TArray<FTableCfg_GameModeDifficulty> GameModeDifficultyCfgs = RoomMgr.GetMapRelatedDifficultyCfgs(SelectMapID);
        if (GameModeDifficultyCfgs.Num() <= InIndex)
            return;

        USelectItem Item = Cast<USelectItem>(InItem);
        if(!IsValid(Item))
            return;
        
        auto DiffID = GameModeDifficultyCfgs[InIndex].DifficultyID;
        Item.Text.SetText(CommonUtils::GetDifficulteDescTextByID(DiffID));

        int TicketValue = RoomMgr.GetMapTicketValue(GameModeDifficultyCfgs[InIndex].ID);
        ViewUtil::SetActive(Item.HBoxTickets, TicketValue >= 0);
        FText TicketText = Text::Conv_IntToText(TicketValue);
        Item.TxtNum.SetText(TicketText);

        int32 MoneyNum = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
        if(MoneyNum >= TicketValue)
        {
            Item.SetIsEnoughMoney(true); // 金币足够
        }
        else
        {
            Item.SetIsEnoughMoney(false); // 金币不足
        }

    }

    UFUNCTION()
    void OnItemSelectedHandle(UWidget InItem, int32 InIndex)
    {   
        UC2SModifueRoomMsgObject Data = Cast<UC2SModifueRoomMsgObject>(NewObject(this, UC2SModifueRoomMsgObject));
        Data.SetDataType(2);
        Data.SetIntValue(InIndex + 1);
        RoomMgr.RequestC2SModifueRoomMsg(Data);
    }

    UFUNCTION()
    void OnBtnEditNameClick()
    {
        if(RoomMgr.IsRoomOwner(RoomInfo))
        {
            //改房间名
            ChangeType = 1;
            FCommonInputPopupData InputData;
            InputData.MaxCharCount = RoomMgr.MaxRoomNameCount;
            InputData.TooLongTipText = NeonL10N::GetCodeText("RoomNameExceedsLimit");
            InputData.ListenerObject = this;
            InputData.BtnEnterFunc = n"OnInputEnterHandle";
            ClientGameUitls::ShowCommonInputPopup(InputData);
        }
    }

    UFUNCTION()
    void OnBtnEditPasswordClick()
    {
        if(RoomMgr.IsRoomOwner(RoomInfo))
        {
            //改密码       
            ChangeType = 3;
            FCommonInputPopupData InputData;
            InputData.MaxCharCount = RoomMgr.MaxRoomNameCount;
            InputData.TooLongTipText = NeonL10N::GetCodeText("RoomNameExceedsLimit");
            InputData.ListenerObject = this;
            ClientGameUitls::ShowCommonInputPopup(InputData);
        }
    }

    UFUNCTION()
    void OnInputEnterHandle(FText InInput)
    {
        ViewUtil::SetActive(FramePop, false);
        UC2SModifueRoomMsgObject Data = Cast<UC2SModifueRoomMsgObject>(NewObject(this, UC2SModifueRoomMsgObject));
        Data.SetDataType(ChangeType);
        Data.SetStrValue(Text::Conv_TextToString(InInput));
        RoomMgr.RequestC2SModifueRoomMsg(Data);
    }

    // FText PreRoomName;
    // UFUNCTION()
    // void OnRoomNameChangeHandle(const FText&in NewText)
    // {
    //     const FString Content = NewText.ToString();
    //     if(!RoomMgr.IsValidRoomName(Content))
    //     {
    //         WBP_Common_InputPopup.SetInputText(PreRoomName);
    //         ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("RoomNameExceedsLimit"));
    //         return;
    //     }
    //     PreRoomName = NewText;
    // }

    UFUNCTION()
    void OnInputBackHandle(FText InInput)
    {
        ViewUtil::SetActive(FramePop, false);
    }

    UFUNCTION()
    void OnLeaveResponse(int32 InErrorCode)
    {
        if(InErrorCode != UProtoErrorCode::Success())
        {
            Log(f"[Room] URoomTeam::OnLeaveResponse Leave Error ErrorCode={InErrorCode}");
            return;
        }

        Hide();
        ViewUtil::ShowWnd(GameMainWndName::PrepareHall);

        // 切换回大厅内聊天
        auto NeonChatSystem = UNeonClientSysMgr::Get().NeonChatSys;
        NeonChatSystem.SwitchChatView(EChatViewType::InLobby);
    }

    UFUNCTION()
    void OnNotifyStartResponse(FString InDSIP, int32 InDSPort)
    {
        // HUDUtil::HideMouseAndCancelFocusWidget(this);
    }

    UFUNCTION()
    void OnMemberResponse(int64 InRoomId, TArray<URoomMemberInfoObject> InMemberList)
    {
        //int64 OwnerPlayerId = RoomInfo.GetOwnerPlayerId();
        SetTeamMemberWidgetBy(WBPTeamMember01, InRoomId, InMemberList, 0);
        SetTeamMemberWidgetBy(WBPTeamMember02, InRoomId, InMemberList, 1);
        SetTeamMemberWidgetBy(WBPTeamMember03, InRoomId, InMemberList, 2);
        SetTeamMemberWidgetBy(WBPTeamMember04, InRoomId, InMemberList, 3);
    }

    void SetTeamMemberWidgetBy(URoomTeamMemberItem InMemberWidget, int64 InRoomId, TArray<URoomMemberInfoObject> InMemberList, int32 InIndex)
    {
        int32 Len = InMemberList.Num();
        URoomMemberInfoObject RoomMemberInfo = InIndex < Len ? InMemberList[InIndex] : nullptr;
        InMemberWidget.Show();
        InMemberWidget.SetData(RoomInfo, RoomMemberInfo);
    }

    UFUNCTION()
    void OnNotifyModifueResponse(URoomInfoObject InInfo)
    {
        RoomInfo = InInfo;
        UpdateRoomInfo(InInfo);
        CheckShowBankruptcyView();
    }

    UFUNCTION()
    void OnModifueResponse(int32 InErrorCode, URoomInfoObject InInfo)
    {
        RoomInfo = InInfo;
        UpdateRoomInfo(InInfo);
    }

    UFUNCTION()
    void OnSlotEquipResponse()
    {
        UC2SQueryRoomMemberMsgObject Data = Cast<UC2SQueryRoomMemberMsgObject>(NewObject(this, UC2SQueryRoomMemberMsgObject));
        RoomMgr.RequestC2SQueryRoomMemberMsg(Data);
    }

    void UpdateRoomInfo(URoomInfoObject InRoomInfo)
    {
        RoomInfo = InRoomInfo;
        SelectMapID = RoomInfo.GetMapId();
        SelectDifficultyID = RoomInfo.GetDifficulty();

        SelectWarMapNameIndex = RoomMgr.GetMapIndexByMapId(SelectMapID);
        if(SelectWarMapNameIndex == -1) SelectWarMapNameIndex = 0;
        DiffSelectList.SetCount(RoomMgr.GetMapRelatedDifficultyCfgs(SelectMapID).Num());

        TxtRoom.SetText(Text::Conv_Int64ToText(InRoomInfo.GetRoomId()));
        TxtRoomName.SetText(Text::Conv_StringToText(InRoomInfo.GetRoomName()));
        TxtPassword.SetText(Text::Conv_StringToText(InRoomInfo.GetPassword()));
        TxtGameMap.SetText(RoomMgr.GetMapNameByMapID(SelectMapID));
        WidgetFunc::SetImageBrushByUIResID(ImgBgRoom, SelectWarMapNameIndex == 0 ? n"T_Room_Bg_MainCenter01" : n"T_Room_Bg_MainCenter02");
        
        int32 NewDiffID = InRoomInfo.GetDifficulty();
        TxtDiff.SetText(RoomMgr.GetDiffNameBy(NewDiffID));

        int32 MapPlayCfgID = MapPlayUtils::GetMapPlayCfgID(SelectMapID, NewDiffID);
        int32 ResurrectCount = RoomMgr.GetResurrectCount(MapPlayCfgID);
        CommonTextBlock_72.SetText(FText::FromString("+" + ResurrectCount));
        Log(f"UpdateRoomInfo MapPlayCfgID:{MapPlayCfgID} MapID:{SelectMapID} DiffID:{NewDiffID} FreeRescurCount:{ResurrectCount}");
        if(SelectDifficultyID != -1 && ViewUtil::GetActive(DiffSelectList))
            OnBtnDiffSelectClick();
        SelectDifficultyID = NewDiffID;
        
    }

    private void CheckShowBankruptcyView()
    {
        if(LocalPlayerInfoUtil::IsPlayerBankruptcy())
        {

        }
    }
}