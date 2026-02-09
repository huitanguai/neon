

USTRUCT()
struct FChatTabInfo
{
    UPROPERTY(BlueprintReadWrite, DisplayName = "图标")
    UTexture2D TabIcon;
    UPROPERTY(BlueprintReadWrite, DisplayName = "名字")
    FText TabName;
}

/** 展开状态的聊天框 */
class UChatExpandDetails : UUserWidget
{
    // 控制Tab隐藏时适用
    UPROPERTY(BindWidget)
    USizeBox SBoxTab;
    // Tab列表，配置Tab数量
    UPROPERTY(BindWidget)
    ULoopScrollGrid LoopScrollTab;
    // 展开收缩Tab切换器
    UPROPERTY(BindWidget)
    UButton BtnSwitcher;
    // 箭头切换器，0代表收缩，1代表展开 
    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher ImgSwitcher;
    // Tab文本内容
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtChannel;
    // 聊天内容列表
    UPROPERTY(BindWidget)
    ULoopAutoSizeScrollBox LoopScrollTxtList;
    // 邀请展开收缩按钮
    UPROPERTY(BindWidget)
    UCommonBackBtn WBP_BtnTeamInvitation;
    // 配置文本
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtChatChannel;
    // 文本输入框
    UPROPERTY(BindWidget)
    UEditableTextBox EditableTextBoxContent;
    // 回车发送按钮
    UPROPERTY(BindWidget)
    UCommonBackBtn WBP_BtnSend;
    // 信息过多跳转按钮，默认折叠
    UPROPERTY(BindWidget)
    UButton BtnJump;
    // 信息数量文本
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtQuantity;
    // 列表控制显隐用
    UPROPERTY(BindWidget)
    UCanvasPanel FrameList;
    // 邀请列表
    UPROPERTY(BindWidget)
    ULoopAutoSizeScrollBox LoopScrollBtn;
    // 空状态文本
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtEmpty;

    UPROPERTY(BlueprintReadWrite, Category = "Config")
    TArray<FChatTabInfo> ConfigTabInfo;
    UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "组队/邀请" )
    TArray<FText> PullUpListInfo;

    // 通用聊天Tab列表，世界，小队
    private TArray<FChatTabInfo> UsedTabInfo;
    // 好友聊天Tab列表
    private TArray<FChatTabInfo> FriendTabInfoList;
    private bool bIsShowTabList = true;
    private bool bIsShowInvitationList = false;
    EChatViewType CurChatView = EChatViewType::InLobby;
    TArray<UChatTabBtnItem> ChatTabBtnList;
    private int32 CurTabIndex = -1;
    private int32 FirstFriendTabIndex = -1;
    // 记录当前聊天频道内消息总数量
    private int32 CurMsgNum = 0;


    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Log(f"---------------UChatExpandDetails::Construct TabNum = {ConfigTabInfo.Num()}");
        BtnSwitcher.OnClicked.AddUFunction(this, n"OnBtnSwitcherClick");
        WBP_BtnTeamInvitation.Button.OnClicked.AddUFunction(this, n"OnBtnTeamInvitationClick");
        WBP_BtnSend.Button.OnClicked.AddUFunction(this, n"OnBtnSendClick");
        
        BtnJump.OnClicked.AddUFunction(this, n"OnBtnJumpClick");
        EditableTextBoxContent.OnTextCommitted.AddUFunction(this, FName("OnTextCommittedHandle"));
        LoopScrollTab.OnRefreshItemByStep.AddUFunction(this, FName("UpdateTabItem"));
        LoopScrollTxtList.OnRefreshItemByStep.AddUFunction(this, FName("UpdateChatExpandItem"));
        LoopScrollBtn.OnRefreshItemByStep.AddUFunction(this, FName("UpdatePullUpItem"));
    
        int PullUpItemNum = PullUpListInfo.Num();
        if(PullUpItemNum != 0)
        {
            LoopScrollBtn.SetItemCount(PullUpItemNum);
        }
        
        HideInvitationList();
    }
    
    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Log("---------------UChatExpandDetails::Destruct");
        LoopScrollTab.OnRefreshItemByStep.Unbind(this, FName("UpdateTabItem"));
        LoopScrollTxtList.OnRefreshItemByStep.Unbind(this, FName("UpdateChatExpandItem"));
        LoopScrollBtn.OnRefreshItemByStep.Unbind(this, FName("UpdatePullUpItem"));
        ChatTabBtnList.Empty();
    }

    // 大厅内聊天，（世界/好友）
    UFUNCTION()
    void OnLobbyChat()
    {
        Log("---------------UChatExpandDetails::OnLobbyChat");
        UsedTabInfo.Empty();
        UsedTabInfo.Add(ConfigTabInfo[0]);
        FirstFriendTabIndex = 1;
        CurTabIndex = 0;
        SetFriendChatTab();
    }

    // 房间小队聊天，（小队/世界/好友）
    UFUNCTION()
    void OnTeamChat()
    {
        Log("---------------UChatExpandDetails::OnTeamChat");
        UsedTabInfo.Empty();
        UsedTabInfo.Add(ConfigTabInfo[0]);
        UsedTabInfo.Add(ConfigTabInfo[1]);
        FirstFriendTabIndex = 2;
        CurTabIndex = 1;
        SetFriendChatTab();
    }

    // 局内游戏聊天，（小队/好友）
    UFUNCTION()
    void OnGameChat()
    {
        Log("---------------UChatExpandDetails::OnGameChat");
        UsedTabInfo.Empty();
        UsedTabInfo.Add(ConfigTabInfo[1]);
        FirstFriendTabIndex = 1;
        CurTabIndex = 0;
        SetFriendChatTab();
    }

    UFUNCTION()
    void SetFriendChatTab()
    {
        Log("---------------UChatExpandDetails::SetFriendChatTab");
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        TArray<FFriendChatInfo> FriendChatList = NeonChatSys.GetFriendChatList();
        int FriendChatNum = FriendChatList.Num();
        Log(f"在聊好友数量：{FriendChatNum}");
        FriendTabInfoList.Empty();
        if(FriendChatNum != 0)
        {
            FChatTabInfo FriendTabInfo;
            for(auto FriendChatInfo : FriendChatList)
            {
                FriendTabInfo.TabIcon = ConfigTabInfo[2].TabIcon;
                FriendTabInfo.TabName = FText::FromString(FriendChatInfo.FriendName);
                FriendTabInfoList.Add(FriendTabInfo);
            }
        }
        int AllTabNum = UsedTabInfo.Num() + FriendTabInfoList.Num();
        Log(f"所有Tab数量：{AllTabNum}");
        ChatTabBtnList.Empty();
        LoopScrollTab.SetItemCount(AllTabNum);
    }

    UFUNCTION()
    void SetChatData()
    {
        Log(f"---------------UChatExpandDetails::SetChatData CurTabIndex={CurTabIndex}");
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        // 在大厅
        if (NeonChatSys.CurChatViewType == EChatViewType::InLobby)
        {
            // 刷新世界频道聊天
            if(CurTabIndex == 0)
            {
                SetWorldChannelData();
            }
            // 刷新好友频道聊天
            if(CurTabIndex >= 1)
            {
                SetFriendChannelData();
            }
        }
        // 在房间小队
        if (NeonChatSys.CurChatViewType == EChatViewType::InTeam)
        {
            // 刷新世界频道聊天
            if(CurTabIndex == 0)
            {
                SetWorldChannelData();
            }
            // 刷新小队频道聊天
            if(CurTabIndex == 1)
            {
                SetRoomChannelData();
            }
            // 刷新好友频道聊天
            if(CurTabIndex >= 2)
            {
                SetFriendChannelData();
            }
        }
        // 在局内游戏
        if (NeonChatSys.CurChatViewType == EChatViewType::InGame)
        {
            // 刷新小队频道聊天
            if(CurTabIndex == 0)
            {
                SetRoomChannelData();
            }
            // 刷新好友频道聊天
            if(CurTabIndex >= 1)
            {
                SetFriendChannelData();
            }
        }
    }

    UFUNCTION()
    void SetWorldChannelData()
    {
        Log(f"---------------UChatExpandDetails::SetWorldChannelData CurTabIndex={CurTabIndex}");
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        TArray<FChatMsgData> WorldChatList = NeonChatSys.GetWorldChatList();
        int Len = WorldChatList.Num();
        Log(f"World消息长度Len：{Len}");
        CurMsgNum = Len;
        LoopScrollTxtList.SetItemCount(Len);
        if(Len < 6)
        {
            HideBtnJump();
        }
        SetEmptyState(Len == 0);
    }

    UFUNCTION()
    void SetRoomChannelData()
    {
        Log(f"---------------UChatExpandDetails::SetRoomChannelData CurTabIndex={CurTabIndex}");
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        TArray<FChatMsgData> RoomChatList = NeonChatSys.GetRoomChatList();
        int Len = RoomChatList.Num();
        Log(f"Room消息长度Len：{Len}");
        CurMsgNum = Len;
        LoopScrollTxtList.SetItemCount(Len);
        if(Len < 6)
        {
            HideBtnJump();
        }
        SetEmptyState(Len == 0);
    }

    UFUNCTION()
    void SetFriendChannelData()
    {
        int CurFriendIndex = CurTabIndex - FirstFriendTabIndex;
        Log(f"---------------UChatExpandDetails::SetFriendChannelData CurTabIndex={CurTabIndex}, CurFriendIndex={CurFriendIndex}");
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        FFriendChatInfo CurFriendChatInfo = NeonChatSys.GetFriendChatList()[CurFriendIndex];
        int Len = CurFriendChatInfo.MsgList.Num();
        Log(f"消息长度Len：{Len}");
        CurMsgNum = Len;
        LoopScrollTxtList.SetItemCount(Len);
        if(Len < 6)
        {
            HideBtnJump();
        }
        SetEmptyState(Len == 0);
    }

    UFUNCTION()
    void SetWorldChatItemData(UChatExpandItem Item, int32 Index)
    {
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        TArray<FChatMsgData> WorldChatList = NeonChatSys.GetWorldChatList();
		int Len = WorldChatList.Num();
		Log(f"World消息长度：{Len}, 当前索引：{Index}");
		FChatMsgData CurChatMsg = WorldChatList[Index];
        Item.SetIndex(Index);
        Item.SetData(FText::FromString(f"【世界】{CurChatMsg.SenderName}: {CurChatMsg.SenderText}"));
	}
    
    UFUNCTION()
    void SetRoomChatItemData(UChatExpandItem Item, int32 Index)
    {
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        TArray<FChatMsgData> RoomChatList = NeonChatSys.GetRoomChatList();
		int Len = RoomChatList.Num();
		Log(f"Room消息长度：{Len}, 当前索引：{Index}");
		FChatMsgData CurChatMsg = RoomChatList[Index];
        Item.SetIndex(Index);
        Item.SetData(FText::FromString(f"【小队】{CurChatMsg.SenderName}: {CurChatMsg.SenderText}"));
	}

    UFUNCTION()
    void SetFriendChatItemData(UChatExpandItem Item, int32 Index)
    {
        int CurFriendIndex = CurTabIndex - FirstFriendTabIndex;
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        FFriendChatInfo CurFriendChatInfo = NeonChatSys.GetFriendChatList()[CurFriendIndex];
        int Len = CurFriendChatInfo.MsgList.Num();
        Log(f"消息长度：{Len}, 当前索引：{Index}");
        FString ChatMsgText = CurFriendChatInfo.MsgList[Index];
        Item.SetIndex(Index);
        Item.SetData(FText::FromString(ChatMsgText));
    }

    UFUNCTION()
    void OnBtnSwitcherClick()
    {
        if(bIsShowTabList)
        {
            HideTabList();
        }
        else
        {
            ShowTabList();
        }
        Log(f"---------------UChatExpandDetails::OnBtnSwitcherClick, bIsShowTabList={bIsShowTabList}");
    }

    UFUNCTION()
    void OnBtnTeamInvitationClick()
    {
        if(bIsShowInvitationList)
        {
            HideInvitationList();
        }
        else
        {
            ShowInvitationList();
        }
        Log(f"---------------UChatExpandDetails::OnBtnTeamInvitationClick, bIsShowInvitationList={bIsShowInvitationList}");
    }

    UFUNCTION()
    void FocusToEditBox()
    {
        EditableTextBoxContent.SetFocus();
    }

    UFUNCTION()
    void OnTextCommittedHandle(const FText&in InText, ETextCommit Type)
    {
        Log(f"UChatExpandDetails::OnTextCommittedHandle: {InText} {Type}");
        if(Type == ETextCommit::OnEnter)
        {
            OnBtnSendClick();
        }
        if(Type == ETextCommit::OnCleared)
        {
            FocusToEditBox();
        }

    }

    UFUNCTION()
    void OnBtnSendClick()
    {
        UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        Log(f"---------------UChatExpandDetails::OnBtnSendClick CurChatViewType: {NeonChatSys.CurChatViewType}, CurTabIndex: {CurTabIndex}");
        FText MsgTxt = EditableTextBoxContent.GetText();
        if(MsgTxt.IsEmpty()) 
        {
            SetFocus();
            return;
        }
		Log(f"MsgTxt = {MsgTxt}");
        
		// 在大厅
		if (NeonChatSys.CurChatViewType == EChatViewType::InLobby)
		{
			// 发世界频道聊天
			if (CurTabIndex == 0)
			{
                Log("UChatExpandDetails::OnBtnSendClick 在大厅 发世界聊天");
				NeonChatSys.OnCSChatChannelMsgReq(UProtoEChatChannelType::CHAT_CHANNEL_TYPE_WORLD(), Text::Conv_TextToString(MsgTxt), 0);
			}
			// 发好友频道聊天
			if (CurTabIndex >= 1)
			{
                int CurFriendIndex = CurTabIndex - FirstFriendTabIndex;
                FFriendChatInfo CurFriendChatInfo = NeonChatSys.GetFriendChatList()[CurFriendIndex];
                int64 CurFriendUID = CurFriendChatInfo.FriendUID;
                Log(f"UChatExpandDetails::OnBtnSendClick 在大厅 发好友聊天 CurFriendUID: {CurFriendUID}");
				NeonChatSys.OnCSChatChannelMsgReq(UProtoEChatChannelType::CHAT_CHANNEL_TYPE_FRIEND(), Text::Conv_TextToString(MsgTxt), CurFriendUID);
			}
		}
		// 在房间小队
		if (NeonChatSys.CurChatViewType == EChatViewType::InTeam)
		{
			// 发世界频道聊天
			if (CurTabIndex == 0)
			{
                Log("UChatExpandDetails::OnBtnSendClick 在房间 发世界聊天");
				NeonChatSys.OnCSChatChannelMsgReq(UProtoEChatChannelType::CHAT_CHANNEL_TYPE_WORLD(), Text::Conv_TextToString(MsgTxt), 0);
			}
			// 发小队频道聊天
			if (CurTabIndex == 1)
			{
                Log("UChatExpandDetails::OnBtnSendClick 在房间 发小队聊天");
				NeonChatSys.OnCSChatChannelMsgReq(UProtoEChatChannelType::CHAT_CHANNEL_TYPE_ROOM(), Text::Conv_TextToString(MsgTxt), 0);
			}
			// 发好友频道聊天
			if (CurTabIndex >= 2)
			{
                int CurFriendIndex = CurTabIndex - FirstFriendTabIndex;
                FFriendChatInfo CurFriendChatInfo = NeonChatSys.GetFriendChatList()[CurFriendIndex];
                int64 CurFriendUID = CurFriendChatInfo.FriendUID;
                Log("UChatExpandDetails::OnBtnSendClick 在房间 发好友聊天 CurFriendUID: {CurFriendUID}");
				NeonChatSys.OnCSChatChannelMsgReq(UProtoEChatChannelType::CHAT_CHANNEL_TYPE_FRIEND(), Text::Conv_TextToString(MsgTxt), CurFriendUID);
			}
		}
		// 在局内游戏
		if (NeonChatSys.CurChatViewType == EChatViewType::InGame)
		{
			// 发小队频道聊天
			if (CurTabIndex == 0)
			{
                Log("UChatExpandDetails::OnBtnSendClick 在局内游戏 发小队聊天");
				//NeonChatSys.OnCSChatChannelMsgReq(UProtoEChatChannelType::CHAT_CHANNEL_TYPE_ROOM(), Text::Conv_TextToString(MsgTxt), 0);
			}
			// 发好友频道聊天
			if (CurTabIndex >= 1)
			{
                int CurFriendIndex = CurTabIndex - FirstFriendTabIndex;
                FFriendChatInfo CurFriendChatInfo = NeonChatSys.GetFriendChatList()[CurFriendIndex];
                int64 CurFriendUID = CurFriendChatInfo.FriendUID;
                Log("UChatExpandDetails::OnBtnSendClick 在局内游戏 发好友聊天 CurFriendUID: {CurFriendUID}");
				//NeonChatSys.OnCSChatChannelMsgReq(UProtoEChatChannelType::CHAT_CHANNEL_TYPE_FRIEND(), Text::Conv_TextToString(MsgTxt), CurFriendUID);
			}
		}
		EditableTextBoxContent.SetText(FText());
	}

    UFUNCTION()
    void OnBtnJumpClick()
    {
        Log("---------------UChatExpandDetails::OnBtnJumpClick");
        LoopScrollTxtList.RefreshAllItems();
        LoopScrollTxtList.ScrollToEnd();
        
    }

    UFUNCTION()
    void ShowTabList()
    {
        bIsShowTabList = true;
        ViewUtil::SetActive(SBoxTab, bIsShowTabList);
        ImgSwitcher.SetActiveWidgetIndex(1);
    }

    UFUNCTION()
    void HideTabList()
    {
        bIsShowTabList = false;
        ViewUtil::SetActive(SBoxTab, bIsShowTabList);
        ImgSwitcher.SetActiveWidgetIndex(0);
    }

    UFUNCTION()
    void ShowInvitationList()
    {
        bIsShowInvitationList = true;
        ViewUtil::SetActive(FrameList, bIsShowInvitationList);
    }

    UFUNCTION()
    void HideInvitationList()
    {
        bIsShowInvitationList = false;
        ViewUtil::SetActive(FrameList, bIsShowInvitationList);
    }

    UFUNCTION()
    void ShowBtnJump()
    {
        ViewUtil::SetActive(BtnJump, true, true);
    }

    UFUNCTION()
    void HideBtnJump()
    {
        ViewUtil::SetActive(BtnJump, false);
    }

    UFUNCTION()
    void SetEmptyState(bool isEmpty)
    {
        ViewUtil::SetActive(TxtEmpty, isEmpty);
    }

    UFUNCTION()
    void UpdateTabItem(UWidget Item, int32 Index)
    {
        Log(f"---------------UChatExpandDetails::UpdateTabItem Index={Index} FriendTabInfoList.Num{FriendTabInfoList.Num()}");
        UChatTabBtnItem TabItem = Cast<UChatTabBtnItem>(Item);
        if(TabItem == nullptr)
        {
            Log("---------------UChatExpandDetails::UpdateTabItem TabItem == nullptr");
            return;
        }
		TabItem.OnChatTabBtnSelected.AddUFunction(this, n"OnTabItemSelected");
		TabItem.SetIndex(Index);
        Log(f"---------------UChatExpandDetails::UpdateTabItem UsedTabInfo.Num={UsedTabInfo.Num()}");
        if(Index < UsedTabInfo.Num())
        {
            TabItem.SetTipsName(UsedTabInfo[Index].TabName);
			if (UsedTabInfo[Index].TabIcon != nullptr)
			{
				TabItem.SetIcon(UsedTabInfo[Index].TabIcon);
			}
		}
        else
        {
            Log(f"---------------UChatExpandDetails::UpdateTabItem 好友Tab, Index{Index}, FirstFriendTabIndex{FirstFriendTabIndex}");
            TabItem.SetTipsName(FriendTabInfoList[Index-FirstFriendTabIndex].TabName);
			if (FriendTabInfoList[Index-FirstFriendTabIndex].TabIcon != nullptr)
			{
				TabItem.SetIcon(FriendTabInfoList[Index-FirstFriendTabIndex].TabIcon);
			}
		}
		ChatTabBtnList.Add(TabItem);

		int AllTabNum = UsedTabInfo.Num() + FriendTabInfoList.Num();
        Log(f"---------------UChatExpandDetails::UpdateTabItem UsedTabInfo.Num{UsedTabInfo.Num()} FriendTabInfoList.Num{FriendTabInfoList.Num()}");
        // 所有Tab生成后
        if(Index == AllTabNum -1)
        {
            OnTabItemSelected(CurTabIndex);
        }
    }

    UFUNCTION()
    void OnTabItemSelected(int32 Index)
    {
        Log(f"---------------UChatExpandDetails::OnTabItemSelected Index={Index}, CurTabIndex={CurTabIndex}");
        CurTabIndex = Index;
		Log(f"TabNum: {ChatTabBtnList.Num()}");
		for (auto ChatTabItem : ChatTabBtnList)
		{
			ChatTabItem.SetSelectState(false);
		}
		ChatTabBtnList[Index].SetSelectState(true);
		if (Index < UsedTabInfo.Num())
		{
			TxtChannel.SetText(UsedTabInfo[Index].TabName);
		}
		else
		{
			TxtChannel.SetText(FriendTabInfoList[Index - FirstFriendTabIndex].TabName);
            UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
            int CurFriendIndex = CurTabIndex - FirstFriendTabIndex;
            FFriendChatInfo CurFriendChatInfo = NeonChatSys.GetFriendChatList()[CurFriendIndex];
            Log(f"UChatExpandDetails::OnTabItemSelected CurFriendIndex = {CurFriendIndex} FriendName = {CurFriendChatInfo.FriendName} FriendUID = {CurFriendChatInfo.FriendUID}");
            
            int32 MsgCount = NeonChatSys.GetFriendChatCountByID(CurFriendChatInfo.FriendUID);
            // 有该好友的未读聊天
            if(MsgCount != 0)
            {
                Log(f"---------------UChatExpandDetails::OnTabItemSelected MsgCount={MsgCount}");
                // 先移除再请求，确保只请求一次
                NeonChatSys.RemoveFriendChatCountByID(CurFriendChatInfo.FriendUID);
                NeonChatSys.OnCSChatFriendMsgListReq(CurFriendChatInfo.FriendUID);
            }
		}

		SetChatData();
	}

    UFUNCTION()
    void UpdateChatExpandItem(UWidget Item, int32 Index)
    {
        Log(f"---------------UChatExpandDetails::UpdateChatExpandItem Index={Index}, CurTabIndex={CurTabIndex}, CurMsgNum={CurMsgNum}");
        UChatExpandItem ChatExpandItem = Cast<UChatExpandItem>(Item);
        if(ChatExpandItem == nullptr) return;

		UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        // 在大厅
        if(NeonChatSys.CurChatViewType == EChatViewType::InLobby)
        {
            // 刷新世界频道聊天
            if(CurTabIndex == 0)
            {
                SetWorldChatItemData(ChatExpandItem, Index);
            }
            // 刷新好友频道聊天
            if(CurTabIndex >= 1)
            {
                SetFriendChatItemData(ChatExpandItem, Index);
            }
        }
        // 在房间小队
        if(NeonChatSys.CurChatViewType == EChatViewType::InTeam)
        {
            // 刷新世界频道聊天
            if(CurTabIndex == 0)
            {
                SetWorldChatItemData(ChatExpandItem, Index);
            }
            // 刷新小队频道聊天
            if(CurTabIndex == 1)
            {
                SetRoomChatItemData(ChatExpandItem, Index);
            }
            // 刷新好友频道聊天
            if(CurTabIndex >= 2)
            {
                SetFriendChatItemData(ChatExpandItem, Index);
            }
        }
        // 在局内游戏
        if(NeonChatSys.CurChatViewType == EChatViewType::InGame)
        {
            // 刷新小队频道聊天
            if(CurTabIndex == 0)
            {
                SetRoomChatItemData(ChatExpandItem, Index);
            }
            // 刷新好友频道聊天
            if(CurTabIndex >= 1)
            {
                SetFriendChatItemData(ChatExpandItem, Index);
            }
        }
        
        if(CurMsgNum - Index > 6)
        {
            ShowBtnJump();
            TxtQuantity.SetText(FText::FromString(f"{CurMsgNum - 5 - Index}+"));
        }
        else
        {
            HideBtnJump();
        }
	}

    UFUNCTION()
    void UpdatePullUpItem(UWidget Item, int32 Index)
    {
        Log(f"---------------UChatExpandDetails::UpdatePullUpItem Index={Index}");
        UChatBtnPullUpItem PullUpItem = Cast<UChatBtnPullUpItem>(Item);
        if(PullUpItem != nullptr)
        {
            PullUpItem.OnPullUpItemClick.AddUFunction(this, n"OnPullUpItemClick");
            PullUpItem.SetIndex(Index);
            PullUpItem.SetData(PullUpListInfo[Index]);
        }
    }

    UFUNCTION()
    void OnPullUpItemClick(UChatBtnPullUpItem Item, int32 Index)
    {
        Log(f"---------------UChatExpandDetails::OnPullUpItemClick Index={Index}");
        OnBtnTeamInvitationClick();
        if(Index != 0)
        {
            TxtChatChannel.SetText(PullUpListInfo[Index]);
        }
        else
        {
            TxtChatChannel.SetText(FText());
        }
        
    }
}