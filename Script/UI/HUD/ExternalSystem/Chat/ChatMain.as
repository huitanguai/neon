/** 聊天主界面 WBP_Chat_ChatHomePanel*/
class UChatMain : UWndBase
{
    /** 控件 */
    UCanvasPanel FrameCrop;
    UCanvasPanel FrameExpand;
    UChatShrinkDetails WBP_Chat_ShrinkDetails;
    UChatExpandDetails WBP_Chat_ExpandDetails;

	private UWidgetAnimation AnimExpand;
	private UWidgetAnimation AnimExpandOut;
	private UWidgetAnimation AnimCrop;
	private UWidgetAnimation AnimCropOut;

    private bool bIsShrink = true;
    private bool bIsHideState = false;
    private FTimerHandle CountdownHandle;
    

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        Log("---------------UChatMain::OnCreated");
        FrameCrop = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameCrop"));
        FrameExpand = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameExpand"));
        WBP_Chat_ShrinkDetails = Cast<UChatShrinkDetails>(UMGWidget.FindChildWidget(n"WBP_Chat_ShrinkDetails"));
        WBP_Chat_ExpandDetails= Cast<UChatExpandDetails>(UMGWidget.FindChildWidget(n"WBP_Chat_ExpandDetails"));

        
        
        
        
        AnimExpand = UMGWidget.GetAnimationByName(n"AnimExpand");
        AnimExpandOut = UMGWidget.GetAnimationByName(n"AnimExpandOut");
        AnimCrop = UMGWidget.GetAnimationByName(n"AnimCrop");
        AnimCropOut = UMGWidget.GetAnimationByName(n"AnimCropOut");

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Confirm);
    }

    UFUNCTION(BlueprintOverride)
    private void OnShow()
    {
        auto NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        NeonChatSys.OnWorldChatChanged.AddUFunction(this, n"OnWorldChatChanged");
        NeonChatSys.OnRoomChatChanged.AddUFunction(this, n"OnRoomChatChanged");
        NeonChatSys.OnFriendChatChanged.AddUFunction(this, n"OnFriendChatChanged");
        NeonChatSys.OnEnterFriendChat.AddUFunction(this, n"OnEnterFriendChat");
        Log(f"---------------UChatMain::OnShow CurViewType: {NeonChatSys.CurChatViewType}");
        if(NeonChatSys.CurChatViewType == EChatViewType::InLobby)
        {
            //大厅无小队聊天
            NeonChatSys.ClearRoomChatList();
            WBP_Chat_ExpandDetails.OnLobbyChat();
        }
        if(NeonChatSys.CurChatViewType == EChatViewType::InTeam)
        {
            WBP_Chat_ExpandDetails.OnTeamChat();
        }
        if(NeonChatSys.CurChatViewType == EChatViewType::InGame)
        {
            // 局内游戏无世界聊天
            NeonChatSys.ClearWorldChatList();
            WBP_Chat_ExpandDetails.OnGameChat();
        }

        ShowShrinkChat();
    }

    UFUNCTION(BlueprintOverride)
    private void OnHide()
    {
        Log("---------------UChatMain::OnHide");
        System::ClearAndInvalidateTimerHandle(CountdownHandle);
        auto NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        NeonChatSys.OnWorldChatChanged.UnbindObject(this);
        NeonChatSys.OnRoomChatChanged.UnbindObject(this);
        NeonChatSys.OnFriendChatChanged.UnbindObject(this);
        NeonChatSys.OnEnterFriendChat.UnbindObject(this);
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {
        Log("---------------UChatMain::OnPreDestroy");
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if(InputTag == GameplayTags::UI_Action_Confirm)
        {
            OnBtnShrinkClick();
        }
    }

    UFUNCTION()
    private void OnWorldChatChanged()
    {
        Log("---------------UChatMain::OnWorldChatChanged");
        auto NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        // 局内无世界聊天
        if(NeonChatSys.CurChatViewType != EChatViewType::InGame)
        {
            UChatSenderObject ChatSenderObject = NeonChatSys.CurChatMsgDetailObject.Mutablesender();
            FString ChatSenderName = ChatSenderObject.Getname();
            FString ChatMsgText = NeonChatSys.CurChatMsgDetailObject.Gettext();
            WBP_Chat_ShrinkDetails.AddData(FText::FromString(f"【世界】{ChatSenderName}: {ChatMsgText}"));
            
            TArray<FChatMsgData> WorldChatList = NeonChatSys.GetWorldChatList();
			int Len = WorldChatList.Num();
			if (Len == 0)
			{
				WBP_Chat_ExpandDetails.OnTabItemSelected(0);
			}
			else
			{
				WBP_Chat_ExpandDetails.SetChatData();
			}
		}
    }

    UFUNCTION()
    private void OnRoomChatChanged()
    {
        Log("---------------UChatMain::OnRoomChatChanged");
        auto NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
		UChatSenderObject ChatSenderObject = NeonChatSys.CurChatMsgDetailObject.Mutablesender();
		FString ChatSenderName = ChatSenderObject.Getname();
		FString ChatMsgText = NeonChatSys.CurChatMsgDetailObject.Gettext();
        WBP_Chat_ShrinkDetails.AddData(FText::FromString(f"【小队】{ChatSenderName}: {ChatMsgText}"));
		// 
        TArray<FChatMsgData> RoomChatList = NeonChatSys.GetRoomChatList();
        int Len = RoomChatList.Num();
        if(Len == 0)
        {
            WBP_Chat_ExpandDetails.OnTabItemSelected(0);
        }
        else
        {
            WBP_Chat_ExpandDetails.SetChatData();
        }
    }

    UFUNCTION()
    private void OnFriendChatChanged()
    {
        Log("---------------UChatMain::OnFriendChatChanged");
        auto NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
		UChatSenderObject ChatSenderObject = NeonChatSys.CurChatMsgDetailObject.Mutablesender();
		FString ChatSenderName = ChatSenderObject.Getname();
		FString ChatMsgText = NeonChatSys.CurChatMsgDetailObject.Gettext();
		WBP_Chat_ShrinkDetails.AddData(FText::FromString(f"【好友】{ChatSenderName}: {ChatMsgText}"));

        WBP_Chat_ExpandDetails.SetChatData();
        WBP_Chat_ExpandDetails.SetFriendChatTab();
    }

    UFUNCTION()
    private void OnEnterFriendChat()
    {
        Log("---------------UChatMain::OnEnterFriendChat");
        ShowExpandChat();
    }

    // 10秒内没有新消息，进入隐藏状态
    UFUNCTION()
    void StartCountdown()
    {
        if(bIsHideState == false)
        {
            System::ClearAndInvalidateTimerHandle(CountdownHandle);
            CountdownHandle = System::SetTimer(this, f"ToHideState", 10, false);
        }
    }

    UFUNCTION()
    void OnBtnShrinkClick()
    {
        if(bIsShrink)
        {
            ShowExpandChat();
        }
        else
        {
            ShowShrinkChat();
        }
         Log(f"UChatMain::OnBtnShrinkClick, bIsShrink = {bIsShrink}");
    }

    // 进入隐藏状态
    UFUNCTION()
    void ToHideState()
    {
        Log("---------------UChatMain::ToHideState");
        bIsHideState = true;
        System::ClearAndInvalidateTimerHandle(CountdownHandle);
        ViewUtil::SetActive(UMGWidget, false);
    }


    // 收缩聊天框
    UFUNCTION()
    void ShowShrinkChat()
    {
        Log("---------------UChatMain::ShowShrinkChat");
        bIsShrink = true;
        bIsHideState = false;
        if(ViewUtil::GetActive(UMGWidget) == false)
        {
            ViewUtil::SetActive(UMGWidget, true);
        }
        ViewUtil::SetActive(FrameCrop, true);
        ViewUtil::SetActive(FrameExpand, false);
        UMGWidget.PlayAnimationForward(AnimCrop);
        UMGWidget.PlayAnimationForward(AnimExpandOut);
    }

    // 展开聊天框
    UFUNCTION()
    void ShowExpandChat()
    {
        Log("---------------UChatMain::ShowExpandChat");
        bIsShrink = false;
        bIsHideState = false;
        if(ViewUtil::GetActive(UMGWidget) == false)
        {
            ViewUtil::SetActive(UMGWidget, true);
        }
        ViewUtil::SetActive(FrameCrop, false);
        ViewUtil::SetActive(FrameExpand, true);
        ViewUtil::SetActive(WBP_Chat_ExpandDetails, true);
        WBP_Chat_ExpandDetails.FocusToEditBox();
        WBP_Chat_ExpandDetails.SetFriendChatTab();
        UMGWidget.PlayAnimationForward(AnimExpand);
        UMGWidget.PlayAnimationForward(AnimCropOut);
    }

}