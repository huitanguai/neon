class URoomListWBPClass : UUMGExtUserWidget
{
    UPROPERTY(EditAnywhere)
    TSubclassOf<URoomListItem> SessionButtonClass;
}


class URoomList : UWndBase
{
    private UButton RefreshBtn;
    private UButton CreateBtn;
    private UButton JoinBtn;
    private UVerticalBox SessionList;
    private UOverlay FrameNullTips;
    private UCommonTextBlock TxtStart_1;
    private UCommonTextBlock TxtStart_2;
    private UCommonTextBlock TxtStart_3;
    private UCanvasPanel FramePop;
    UCommonVerifyPopup VerifyPopupWnd;

	UWidgetAnimation AnimStart;
	UWidgetAnimation AnimOut;

    private UButton BtnBack;

    TSubclassOf<USessionButton> SessionButtonClass;

    FLinearColor GaryColor = FLinearColor(0.135633, 0.135633, 0.135633, 1.0);
    FLinearColor HoveredColor;
    FLinearColor UnHoveredColor;
    
    UUserWidget SelectedButton;
    
    bool bIsSearching = false;
    
    UNeonRoomMgrSubSystem RoomMgr;
    UGameplayMessageSubsystem MessMgr;

    URoomInfoObject SelectRoomInfo;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        RefreshBtn = Cast<UButton>(UMGWidget.FindChildWidget(n"RefreshBtn"));
        CreateBtn = Cast<UButton>(UMGWidget.FindChildWidget(n"CreateBtn"));
        JoinBtn = Cast<UButton>(UMGWidget.FindChildWidget(n"JoinBtn"));
        SessionList = Cast<UVerticalBox>(UMGWidget.FindChildWidget(n"SessionList"));
        FrameNullTips = Cast<UOverlay>(UMGWidget.FindChildWidget(n"FrameNullTips"));
        TxtStart_1 = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtStart_1"));
        TxtStart_2 = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtStart_2"));
        TxtStart_3 = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtStart_3"));
        FramePop = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FramePop"));
        UUMGExtUserWidget VerifyPopup = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBP_Common_VerifyPopup"));
        VerifyPopupWnd = Cast<UCommonVerifyPopup>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(UCommonVerifyPopup.Get(), VerifyPopup));
        BtnBack = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnBack"));

        AnimStart = UMGWidget.GetAnimationByName(n"AnimStart");
        AnimOut = UMGWidget.GetAnimationByName(n"AnimOut");

        BtnBack.OnClicked.AddUFunction(this, n"_OnClickAtBackBtn");  

        HoveredColor = DTConfigUtil::GetLinearColorByName(n"TextHoverColor");
        UnHoveredColor = DTConfigUtil::GetLinearColorByName(n"TextUnHoverColor");

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
    }

    
    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        RoomMgr = UNeonClientSysMgr::Get().NeonRoomMgrSys;
        if(!IsValid(RoomMgr))
        {
            Log("[Room] URoomList::OnShow RoomMgr Is InValid");
        }

        MessMgr = UGameplayMessageSubsystem::Get();
        if(!IsValid(MessMgr))
        {
            Log("[Room] URoomList::OnShow MessMgr Is InValid");
        }

        // PlayUIAnimation(n"AnimStart", 1, EUMGSequencePlayMode::Forward);
        // PlayAnimation(AnimStart);

        RefreshBtn.OnClicked.AddUFunction(this, n"OnRefreshBtnClick");
        RefreshBtn.OnHovered.AddUFunction(this, n"OnRefreshBtnHovered");
        RefreshBtn.OnUnhovered.AddUFunction(this, n"OnRefreshBtnUnHovered");
        CreateBtn.OnClicked.AddUFunction(this, n"OnCreateBtnClick");
        CreateBtn.OnHovered.AddUFunction(this, n"OnCreateBtnHovered");
        CreateBtn.OnUnhovered.AddUFunction(this, n"OnCreateBtnUnHovered");
        JoinBtn.OnClicked.AddUFunction(this, n"OnJoinBtnClick");
        JoinBtn.OnHovered.AddUFunction(this, n"OnJoinBtnHovered");
        JoinBtn.OnUnhovered.AddUFunction(this, n"OnJoinBtnUnHovered");
        
        RoomMgr.RoomListEvent.AddUFunction(this, n"OnSearchFinish");
        RoomMgr.RoomJoinEvent.AddUFunction(this, n"OnJoinRoomResponse");

        SearchSession();
        ViewUtil::SetActive(FrameNullTips, SessionList.GetChildrenCount() <= 0);

        

        PlaySequenceAni();

        SelectedButton = nullptr;
        JoinBtn.SetIsEnabled(false);

        HUDUtil::PlayOpenSound(UMGWidget);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        RefreshBtn.OnClicked.Unbind(this, n"OnRefreshBtnClick");
        CreateBtn.OnClicked.Unbind(this, n"OnCreateBtnClick");
        JoinBtn.OnClicked.Unbind(this, n"OnJoinBtnClick");
        RoomMgr.RoomListEvent.Unbind(this, n"OnSearchFinish");
        RoomMgr.RoomJoinEvent.Unbind(this, n"OnJoinRoomResponse");

        // PlayUIAnimation(n"AnimOut", 1, EUMGSequencePlayMode::Forward);
        // PlayAnimation(AnimOut);

        //HUDUtil::HideMouseAndCancelFocusWidget(this);

        HUDUtil::PlayCloseSound(UMGWidget);
    }

    UFUNCTION()
    void OnRefreshBtnClick()
    {
        SearchSession();
        RefreshBtn.SetIsEnabled(false);
        //TxtStart_1.SetColorAndOpacity(FSlateColor(GaryColor));
    }

    UFUNCTION()
    void OnCreateBtnClick()
    {
        // UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        // if(!IsValid(UIMgr))
        // {
        //     Log("[Room] UGameStartMain::OnCreateBtnClick UIMgr Is InValid");
        //     return;
        // }
        Hide();
        ViewUtil::ShowWnd(GameMainWndName::CreateRoomDialog);
    }

    UFUNCTION()
    void OnJoinBtnClick()
    {
        Log("[Room] UGameStartMain::OnJoinBtnClick start");
        URoomListItem SBtn = Cast<URoomListItem>(SelectedButton);
        if(!IsValid(SBtn))
        {
            Log("[Room] UGameStartMain::OnJoinBtnClick SBtn Is InValid");
            return;
        }

        URoomInfoObject RoomInfo = SBtn.GetRoomInfo();
        if(JoinSession(RoomInfo, true))
        {
            if(RoomInfo.GetPassword().IsEmpty())
            {
                FCommonVerifyPopupData PopupData;
                VerifyPopupWnd.SetData(PopupData);
                VerifyPopupWnd.OnEnter.Clear();
                VerifyPopupWnd.OnEnter.AddUFunction(this, n"OnVerifyEnterHandle");
                VerifyPopupWnd.OnCancel.Clear();
                VerifyPopupWnd.OnCancel.AddUFunction(this, n"OnVerifyCancelHandle");
                VerifyPopupWnd.Show();
            }     
            else
            {
                // 需要输入房间密码：使用全局CommonInputPopup（便于通用复用）
                FCommonInputPopupData PopupData;
                PopupData.ListenerObject = this;
                PopupData.BtnEnterFunc = n"OnJoinRoomPasswordConfirm";
                PopupData.BtnBackFunc = n"OnJoinRoomPasswordCancel";
                PopupData.bAllowEmpty = false;

                ClientGameUitls::ShowCommonInputPopup(PopupData);
            }
        }
        
    }

    UFUNCTION()
    void OnRefreshBtnHovered() { TxtStart_1.SetColorAndOpacity(FSlateColor(HoveredColor)); }
    UFUNCTION()
    void OnRefreshBtnUnHovered() { TxtStart_1.SetColorAndOpacity(FSlateColor(UnHoveredColor)); }
    UFUNCTION()
    void OnCreateBtnHovered() { TxtStart_2.SetColorAndOpacity(FSlateColor(HoveredColor)); }
    UFUNCTION()
    void OnCreateBtnUnHovered() { TxtStart_2.SetColorAndOpacity(FSlateColor(UnHoveredColor)); }
    UFUNCTION()
    void OnJoinBtnHovered() { TxtStart_3.SetColorAndOpacity(FSlateColor(HoveredColor)); }
    UFUNCTION()
    void OnJoinBtnUnHovered() { TxtStart_3.SetColorAndOpacity(FSlateColor(UnHoveredColor)); }

    UFUNCTION()
    void OnJoinRoomPasswordConfirm(FText InInput)
    {
        RequestJoinRoom(InInput.ToString());
    }

    UFUNCTION()
    void OnJoinRoomPasswordCancel(FText InInput)
    {
        // do nothing
    }

    UFUNCTION()
    void OnVerifyEnterHandle()
    {
        RequestJoinRoom("");
        VerifyPopupWnd.Hide();
    }

    UFUNCTION()
    void OnVerifyCancelHandle()
    {
        VerifyPopupWnd.Hide();
    }

    void RequestJoinRoom(FString InInput)
    {
        UC2SJoinRoomMsgObject MsgObject = Cast<UC2SJoinRoomMsgObject>(NewObject(this, UC2SJoinRoomMsgObject));
        MsgObject.SetPassword(InInput);
        MsgObject.SetRoomId(SelectRoomInfo.GetRoomId());
        FNeonGameVersionInfo GameVersionInfo = Neon::GetGameVersionInfo();
        if(GameVersionInfo.IsDataValid)
        {
            MsgObject.SetBranch(GameVersionInfo.GameBranch);
            MsgObject.SetDSVersionFlag(GameVersionInfo.PipelineBuildNum);
            MsgObject.SetBuildType(GameVersionInfo.BuildType);
        }
        else
        {
            MsgObject.SetDSVersionFlag("");
            MsgObject.SetBuildType("");
            Log("[Room] URoomTeam::RequestJoinRoom BuildType Is InValid");
        }
        RoomMgr.RequestC2SJoinRoomMsg(MsgObject);
    }

    UFUNCTION()
    void OnJoinRoomResponse(int32 InErrorCode)
    {
        if(InErrorCode != UProtoErrorCode::Success())
        {
            Log(f"[Room] URoomTeam::OnJoinRoomResponse Leave Error ErrorCode={InErrorCode}");
            return;
        }

        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(!IsValid(UIMgr))
        {
            Log("[Room] UGameStartMain::OnJoinRoomResponse UIMgr Is InValid");
            return;
        }        

        Hide();
        ViewUtil::ShowWnd(GameMainWndName::RoomTeam);
    }

    UFUNCTION(BlueprintOverride)
	private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
	{
		if(InputTag == GameplayTags::UI_Action_Escape)
		{
            _OnClickAtBackBtn();
		}
	}

    UFUNCTION()
    private void _OnClickAtBackBtn()
    {
        Hide();
        ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);

        PlaySequenceAni_Reverse();
    }

    UFUNCTION()
    void SearchSession()
    {
        if(bIsSearching)
            return;

        RoomMgr.RequestC2SQueryRoomListMsg();        
    }

    UFUNCTION()
    void OnSearchFinish(int32 InErrorCode, TArray<URoomInfoObject> InList)
    {
        if(InErrorCode != UProtoErrorCode::Success())
        {
            Log(f"[Room] URoomList::OnSearchFinish QueryRoomList Error ErrorCode={InErrorCode}");
            return;
        }

        APlayerController PC = HUDUtil::GetLocalPC(UMGWidget);
        if(!IsValid(PC))
        {
            Log("[Room] UGameStartMain::OnSearchFinish GetLocalPC Fail");
            return;
        }

        SessionList.ClearChildren();
        TArray<URoomInfoObject> List = TArray<URoomInfoObject>();
        List = InList;
        int32 Len = List.Num();

        RoomMgr.SortRoomList(List);
        for(int32 i = 0; i < Len; i++)
        {
            URoomInfoObject Tmp = URoomInfoObject::CreateFrom(List[i],this); // copy data
            UUserWidget NewWidget = WidgetBlueprint::CreateWidget(Cast<URoomListWBPClass>(UMGWidget).SessionButtonClass, PC);
            URoomListItem NewSButton = IsValid(NewWidget) ? Cast<URoomListItem>(NewWidget) : nullptr;
            if(IsValid(NewSButton))
            {
                SessionList.AddChild(NewSButton);

                NewSButton.SetData(Tmp);

                NewSButton.OnButtonBaseDoubleClicked.AddUFunction(this, n"OnDoubleClicked");
                NewSButton.OnButtonBaseHovered.AddUFunction(this, n"OnHovered");
                NewSButton.OnButtonBaseClicked.AddUFunction(this, n"OnClicked");
            }
            else
            {
                Error(f"异常:无法根据SessionButtonClass创建房间条目ui");
            }
        }

        ViewUtil::SetActive(FrameNullTips, Len <= 0);
        if(!RefreshBtn.GetIsEnabled())
        {
            RefreshBtn.SetIsEnabled(true);
            //TxtStart_1.SetColorAndOpacity(FSlateColor(FLinearColor::White));
        }

        bIsSearching = false;
    }

    UFUNCTION()
    bool JoinSession(URoomInfoObject InInfo, bool InOnlyCheck)
    {
        SelectRoomInfo = InInfo;
        int32 CurMembers = InInfo.GetCurMembers();
        int32 MaxMembers = InInfo.GetMaxMembers();  
        if(CurMembers >= MaxMembers)
        {
            Log(f"[Room] UGameStartMain::JoinSession CurMembers More Than MaxMembers, CurMembers={CurMembers}, MaxMembers={MaxMembers}");
            return false;
        }

        APlayerController PC = HUDUtil::GetLocalPC(UMGWidget);
        if(!IsValid(PC))
        {
            Log("[Room] UGameStartMain::JoinSession GetLocalPC Fail");
            return false;
        }

        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(!IsValid(UIMgr))
        {
            Log("[Room] UGameStartMain::JoinSession UIMgr Is InValid");
            return false;
        }

        if(!IsValid(MessMgr))
        {
            Log("[Room] UGameStartMain::JoinSession MessMgr Is InValid");
            return false;
        }

        Log(f"[Room] UGameStartMain::JoinSession 111");
        //本地玩家是否满足当前房间的准入价值
        if(!RoomMgr.IsEnoughMoneyByCurrentRoom(InInfo))
        {
            int32 MapID = InInfo.GetMapId();
            int32 DiffID = InInfo.GetDifficulty();
            TArray<FTableCfg_GameModeDifficulty> TargetGameModeDifficultyCfgs = RoomMgr.GetMapRelatedDifficultyCfgs(MapID);
            int32 ModeID = TargetGameModeDifficultyCfgs[DiffID-1].ID;
            int32 CurMoney = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
            int32 TicketValue = RoomMgr.GetMapTicketValue(ModeID);
            FText Str1 =  ViewUtil::GetCodeText("MoneyNotEnoughToRoom");
            Str1 = FText::Format(Str1, FText::FromString(String::Conv_IntToString(TicketValue)));
            ClientGameUitls::ShowCommonTips(Str1);
            Log(f"[Room] UGameStartMain::JoinSession MapID={MapID}, DiffID={DiffID}, ModeID={ModeID}, CurMoney={CurMoney}, TicketValue={TicketValue}");
            return false;
        }
        
        if(!InOnlyCheck)
        {
            auto HeroID = UNeonClientSysMgr::Get().NeonCharDataSys.GetCurHeroConfigID();

            MessMgr.BroadcastMessage(GameplayTags::Event_Session_PreJoinSession, FPreJoinSessionParam());

            //显示确认面板
            if(InInfo.GetPassword().IsEmpty())
                RequestJoinRoom("");
            else
            {
                // 需要输入房间密码：使用全局CommonInputPopup（便于通用复用）
                FCommonInputPopupData PopupData;
                PopupData.ListenerObject = this;
                PopupData.BtnEnterFunc = n"OnJoinRoomPasswordConfirm";
                PopupData.BtnBackFunc = n"OnJoinRoomPasswordCancel";
                PopupData.bAllowEmpty = false;
                PopupData.bTrimWhitespace = true;
                PopupData.bAutoHideOnEnter = true;
                PopupData.bAutoHideOnBack = true;

                ClientGameUitls::ShowCommonInputPopup(PopupData);
            }
        }
        return true;
    }

    UFUNCTION()
    void OnHovered(UCommonButtonBase Button)
    {
        
    }

    UFUNCTION()
    void OnClicked(UCommonButtonBase Button)
    {
        Log(f"[Room] URoomList::OnClicked Button = {Button.GetName()}");
        //取消上一个选中态
        URoomListItem PreSelectBtn = Cast<URoomListItem>(SelectedButton);
        if(IsValid(PreSelectBtn))
        {
            PreSelectBtn.SetSelectState(false);
        }

        SelectedButton = Button;
        //选中态
        URoomListItem ItemBtn = Cast<URoomListItem>(Button);
        if(IsValid(ItemBtn))
        {
            ItemBtn.SetSelectState(true);
        }
        JoinBtn.SetIsEnabled(true);
    }

    UFUNCTION()
    void OnDoubleClicked(UCommonButtonBase Button)
    {
        Log(f"[Room] URoomList::OnDoubleClicked Button = {Button.GetName()}");
        URoomListItem ItemBtn = Cast<URoomListItem>(Button);
        if(!IsValid(ItemBtn))
        {
            Log("[Room] URoomList::OnDoubleClicked ItemBtn Is InValid");
            return;
        }

        URoomInfoObject RoomInfo = ItemBtn.GetRoomInfo();
        if(JoinSession(RoomInfo, false))
        {
            JoinBtn.SetIsEnabled(false);
            TxtStart_3.SetColorAndOpacity(FSlateColor(GaryColor));
        }
        else
        {
            JoinBtn.SetIsEnabled(true);
            TxtStart_3.SetColorAndOpacity(FSlateColor(FLinearColor::White));
        }
        
    }

    private void PlaySequenceAni()
	{
		ALevelSequenceActor EnterSequenceActor;
		TArray<AActor> ActorList;
		Gameplay::GetAllActorsOfClass(ALevelSequenceActor, ActorList);
		for (AActor& SceneActor : ActorList)
		{
			auto SequenceActor = Cast<ALevelSequenceActor>(SceneActor);
			if (SequenceActor != nullptr && IsValid(SequenceActor.LevelSequenceAsset) && SequenceActor.LevelSequenceAsset.GetName().IsEqual(n"SEQ_Transition01"))
			{
				EnterSequenceActor = SequenceActor;
				break;
			}
		}

		if (EnterSequenceActor != nullptr)
		{
			auto Player = EnterSequenceActor.GetSequencePlayer();
			Player.Play();

		}
		else
		{
			Error("Can't find enter sequence actor in level!");
		}
	}

    private void PlaySequenceAni_Reverse()
	{
		ALevelSequenceActor EnterSequenceActor;
		TArray<AActor> ActorList;
		Gameplay::GetAllActorsOfClass(ALevelSequenceActor, ActorList);
		for (AActor& SceneActor : ActorList)
		{
			auto SequenceActor = Cast<ALevelSequenceActor>(SceneActor);
			if (SequenceActor != nullptr && IsValid(SequenceActor.LevelSequenceAsset) && SequenceActor.LevelSequenceAsset.GetName().IsEqual(n"SEQ_Transition01"))
			{
				EnterSequenceActor = SequenceActor;
				break;
			}
		}

		if (EnterSequenceActor != nullptr)
		{
			auto Player = EnterSequenceActor.GetSequencePlayer();
			Player.PlayReverse();

		}
		else
		{
			Error("Can't find enter sequence actor in level!");
		}
	}
}