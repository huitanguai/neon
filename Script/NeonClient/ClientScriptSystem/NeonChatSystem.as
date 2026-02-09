UENUM()
enum EChatViewType
{
    InLobby,
    InTeam,
    InGame,
};

struct FFriendChatInfo
{
    int64 FriendUID;
    FString FriendName;
    UTexture2D FriendIcon;
    TArray<FString> MsgList;
}

struct FChatMsgData
{
    int64 SenderUID;
    FString SenderName;
    int32 SenderTime;
    FString SenderText;
}

UCLASS()
class UChatSaveGame : USaveGame
{
    UPROPERTY()
    TArray<FFriendChatInfo> FriendChatList;
}

event void FWorldChatChanged();
event void FTeamChatChanged();
event void FFriendChatChanged();
event void FEnterFriendChat();

/** 聊天系统，管理聊天数据，贯穿局内外 */
class UNeonChatSystem : UScriptSystemBase
{
    FWorldChatChanged OnWorldChatChanged;
    FTeamChatChanged OnRoomChatChanged;
    FFriendChatChanged OnFriendChatChanged;
    FEnterFriendChat OnEnterFriendChat;

    // 记录当前最新消息对象
    UChatMsgDetailObject CurChatMsgDetailObject;

    // 好友未读消息统计
    UPROPERTY()
    private TArray<TObjectPtr<UFriendChatMsgCountObject>> FriendChatCountList;

    UPROPERTY()
    EChatViewType CurChatViewType = EChatViewType::InLobby;
    // 世界聊天消息列表
    private TArray<FChatMsgData> WorldChatList;
    // 房间聊天消息列表
    private TArray<FChatMsgData> RoomChatList;
    // 在聊好友列表
    private TArray<FFriendChatInfo> FriendChatList;

    private UChatSaveGame ChatSaveObject;
    private FString ChatSlotName;

    // 发聊天重复次数，默认发1次
    private int SendRepeatNum = 1;

    UFUNCTION(BlueprintOverride)
    private void OnPostInit()
    {
        Log("UNeonChatSystem::OnPostInit");
    }

    UFUNCTION(BlueprintOverride)
    private void OnAllScriptSysteFinishInit()
    {
        Log("UNeonChatSystem::OnAllScriptSysteFinishInit");
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {
        Log("UNeonChatSystem::OnPreDestroy");
        OnWorldChatChanged.Clear();
        OnRoomChatChanged.Clear();
        OnFriendChatChanged.Clear();
        OnEnterFriendChat.Clear();
    }

    void SetSendRepeatNum(int Num)
    {
        if (Num <= 0 )
        {
            SendRepeatNum = 1;
        }
        else
        {
            SendRepeatNum = Num;
        }
        Log(f"UNeonChatSystem::SetSendRepeatNum SendRepeatNum = {SendRepeatNum}");
    }

    int GetSendRepeatNum()
    {
        return SendRepeatNum;
    }

	// 保存聊天数据到本地
	bool SaveChatData()
	{
        ChatSaveObject.FriendChatList = FriendChatList;
		bool bIsSuccess = Gameplay::SaveGameToSlot(ChatSaveObject, ChatSlotName, 0);
		return bIsSuccess;
	}

	// 从本地读取聊天数据
	void LoadChatData()
	{
		if (!Gameplay::DoesSaveGameExist(ChatSlotName, 0))
		{
			Log("UNeonChatSystem::LoadChatData 聊天存档数据不存在");
            ChatSaveObject = Cast<UChatSaveGame>(Gameplay::CreateSaveGameObject(UChatSaveGame));
            return;
		}
		ChatSaveObject = Cast<UChatSaveGame>(Gameplay::LoadGameFromSlot(ChatSlotName, 0));
        FriendChatList = ChatSaveObject.FriendChatList;
        Log(f"UNeonChatSystem::LoadChatData ChatSlotName = {ChatSlotName}");
	}

	// 切换聊天：大厅内 /房间小队 /局内游戏
    UFUNCTION()
    void SwitchChatView(EChatViewType Target, bool isFirst = false)
    {
        auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
		int64 LocalPlayerId = LoginSys.GetPlayerUUID();
        //ChatSlotName = f"ChatData{LocalPlayerId}";
        ChatSlotName = f"ChatData/ChatData{LocalPlayerId}";
        LoadChatData();

        Log(f"UNeonChatSystem::SwitchChatView, Target = {Target}");
        CurChatViewType = Target;
        if(ViewUtil::IsShowWnd(GameMainWndName::ChatMain) == true)
        {
            ViewUtil::HideWnd(GameMainWndName::ChatMain);
        }
        ViewUtil::ShowWnd(GameMainWndName::ChatMain);

        // 从登录进大厅，请求一次好友未读消息
        if(isFirst == true)
        {  
            OnCSChatNewFriendMsgReq();
        }
    }

    TArray<FChatMsgData> GetWorldChatList()
    {
        return WorldChatList;
    }

    void ClearWorldChatList()
    {
        WorldChatList.Empty();
    }

    TArray<FChatMsgData> GetRoomChatList()
    {
        return RoomChatList;
    }

    void ClearRoomChatList()
    {
        RoomChatList.Empty();
    }

    TArray<TObjectPtr<UFriendChatMsgCountObject>> GetFriendChatCountList()
    {
        return FriendChatCountList;
    }

    // 获取对应uid的好友未读消息数量
    int32 GetFriendChatCountByID(int64 FriendUID)
    {
        int32 Count = 0;
        if(FriendChatCountList.IsEmpty()) return Count;

        int Len = FriendChatCountList.Num();
        for(int i = 0; i < Len; i++)
        {
            UFriendChatMsgCountObject FriendChatMsgCountObject = FriendChatCountList[i];
            int64 TargetFriendUID = FriendChatMsgCountObject.Getfriend_uid();
            if(TargetFriendUID == FriendUID)
            {
                Count = Count + FriendChatMsgCountObject.Getcount();
            }
        }
        return Count;
    }

    // 移除对应uid的好友未读消息数量
    void RemoveFriendChatCountByID(int64 FriendUID)
    {
        if(FriendChatCountList.IsEmpty()) return;

        int Len = FriendChatCountList.Num();
        Log(f"UNeonChatSystem::RemoveFriendChatCountByID 移除前 Len = {Len}");
        int TargetIndex = -1;
        for(int i = 0; i < Len; i++)
        {
            UFriendChatMsgCountObject FriendChatMsgCountObject = FriendChatCountList[i];
            int64 TargetFriendUID = FriendChatMsgCountObject.Getfriend_uid();
            if(TargetFriendUID == FriendUID)
            {
                TargetIndex = i;
            }
        }
        if(TargetIndex >= 0)
        {
            FriendChatCountList.RemoveAt(TargetIndex);
            Len = FriendChatCountList.Num();
            Log(f"UNeonChatSystem::RemoveFriendChatCountByID 移除后 Len = {Len}");
        }
    }

    // 获取在聊好友列表
    TArray<FFriendChatInfo> GetFriendChatList()
    {
        return FriendChatList;
    }

    // 获取对应uid的好友聊天信息
    FFriendChatInfo GetFriendChatInfoByID(int64 friend_uid)
    {
        FFriendChatInfo Info;
        for(auto FriendChatInfo : FriendChatList)
        {
            if(FriendChatInfo.FriendUID == friend_uid)
            {
                Info = FriendChatInfo;
                return Info;
            }
        }
        return Info;
    }

	// 获取在聊好友的索引值, -1即无在聊好友
	int GetFriendChatIndex(int64 friend_uid)
	{
        int index = -1;
        if(FriendChatList.IsEmpty()) return index;

        for( int i = 0; i < FriendChatList.Num(); i++)
        {
            if(FriendChatList[i].FriendUID == friend_uid)
            {
                index = i;
                return index;
            }
        }
        return index;
	}

	// 进入到对应uid的好友聊天频道
    void EnterFriendChat(int64 friend_uid)
    {
        AddFriendChat(friend_uid);
        OnEnterFriendChat.Broadcast();
    }

    // 新增好友聊天频道
    void AddFriendChat(int64 friend_uid)
    {
        if(GetFriendChatIndex(friend_uid) == -1)
        {
            auto FriendSys = UNeonClientSysMgr::Get().FriendMgrSys;
            if(!IsValid(FriendSys))
            {
                Log(f"UNeonChatSystem::AddFriendChat, FriendSys Is InValid");
                return;
            }
            auto FriendInfo = FriendSys.GetFriendInfoByID(friend_uid);
            FFriendChatInfo FriendChatInfo;
            FriendChatInfo.FriendUID = friend_uid;
            FriendChatInfo.FriendName = FriendInfo.PlayerName;
            FriendChatList.Add(FriendChatInfo);
        }
    }

    //发送频道聊天, ChannelType: 1世界频道，2房间频道，3好友频道
    void OnCSChatChannelMsgReq(int ChannelType, FString Msg, int64 FriendUID)
    {
        UCSChatChannelMsgReqObject MsgObject = Cast<UCSChatChannelMsgReqObject>(NewObject(this, UCSChatChannelMsgReqObject));
        MsgObject.Setchannel_type(ChannelType);
        MsgObject.Settext(Msg);
        if(FriendUID != 0)
        {
            MsgObject.Setfriend_uid(FriendUID);
        }
        for( int i = 0; i < SendRepeatNum; i++)
        {
            ClientGameUitls::SendPbMesgToGameServer(MsgObject);
        }
        Log(f"UNeonChatSystem::OnCSChatChannelMsgReq, ChannelType = {ChannelType}, Msg = {Msg}, FriendUID = {FriendUID}, SendRepeatNum = {SendRepeatNum}");
    }

    // 发送频道聊天 回包
    void OnCSChatChannelMsgRsp(UCSChatChannelMsgRspObject InMsgObj)
    {
		auto ErrorCode = InMsgObj.Geterror_code();
		if (ErrorCode != UProtoErrorCode::Success())
		{
			Warning(f"UNeonChatSystem OnCSChatChannelMsgRsp ErrorCode:{ErrorCode}");
			ClientGameUitls::ShowErrorCodeTip(ErrorCode);
		}
		auto ChannelType = InMsgObj.Getchannel_type();
		auto CD = InMsgObj.Getcd();
		auto FriendID = InMsgObj.Getfriend_uid();

		FDateTime DateTime = FDateTime::FromUnixTimestamp(CD);
		int Year = DateTime.GetYear();
		int Month = DateTime.GetMonth();
		int Day = DateTime.GetDay();
		int Hour = DateTime.GetHour();
		int Minute = DateTime.GetMinute();
		int Seconds = DateTime.GetSecond();
		Log(f"Year: {Year}, Month: {Month}, Day: {Day}, Hour: {Hour}, Minute: {Minute}, Seconds: {Seconds}");
		Log(f"UNeonChatSystem::OnCSChatChannelMsgRsp, ChannelType = {ChannelType}, CD = {CD}, FriendID = {FriendID}");
	}

    //客户端设置世界频道接收数据, Open: 1-开启，其他-关闭。服务器默认关闭，登录后需要发给服务器开启
    void OnCSChatSetWorldChannelReq(int32 Open)
    {
        UCSChatSetWorldChannelReqObject MsgObject = Cast<UCSChatSetWorldChannelReqObject>(NewObject(this, UCSChatSetWorldChannelReqObject));
        MsgObject.Setopen(Open);
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
        Log(f"UNeonChatSystem::OnCSChatSetWorldChannelReq, Open = {Open}");
    }

    //客户端设置世界频道接收数据,回包
    void OnCSChatSetWorldChannelRsp(UCSChatSetWorldChannelRspObject InMsgObj)
    {
        auto ErrorCode = InMsgObj.Geterror_code();
        if(ErrorCode != UProtoErrorCode::Success())
        {
            Warning(f"UNeonChatSystem OnCSChatSetWorldChannelRsp ErrorCode:{ErrorCode}");
            ClientGameUitls::ShowErrorCodeTip(ErrorCode);
        }
        Log("UNeonChatSystem::OnCSChatSetWorldChannelRsp");
    }

    //请求好友聊天记录
    void OnCSChatFriendMsgListReq(int64 FriendUID)
    {
        UCSChatFriendMsgListReqObject MsgObject = Cast<UCSChatFriendMsgListReqObject>(NewObject(this, UCSChatFriendMsgListReqObject));
        MsgObject.Setfriend_uid(FriendUID);
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
        Log(f"UNeonChatSystem::OnCSChatFriendMsgListReq, FriendUID = {FriendUID}");
    }

    //请求好友聊天记录 回包
    void OnCSChatFriendMsgListRsp(UCSChatFriendMsgListRspObject InMsgObj)
    {
        Log("UNeonChatSystem::OnCSChatFriendMsgListRsp");
        int ErrorCode = InMsgObj.Geterror_code();
        if(ErrorCode != UProtoErrorCode::Success())
        {
            Warning(f"UNeonChatSystem OnCSChatFriendMsgListRsp ErrorCode:{ErrorCode}");
            ClientGameUitls::ShowErrorCodeTip(ErrorCode);
            return;
        }
        int Len = InMsgObj.Sizemsg_list();
        int64 FriendUID = InMsgObj.Getfriend_uid();
        int32 Page = InMsgObj.Getpage();
        int32 MaxPage = InMsgObj.Getmax_page();
        
        for(int i = 0; i < Len; i++)
        {
            CurChatMsgDetailObject = InMsgObj.Getmsg_list(i);

            UChatSenderObject ChatSenderObject = CurChatMsgDetailObject.Mutablesender();
            int64 ChatSenderUID = ChatSenderObject.Getuid();
            FString ChatSenderName = ChatSenderObject.Getname();
            FString ChatText = f"【好友】{ChatSenderName}: {CurChatMsgDetailObject.Gettext()}";
            int CurFriendChatIndex = GetFriendChatIndex(ChatSenderUID);
			if (CurFriendChatIndex == -1)
			{
				FFriendChatInfo FriendChatInfo;
				FriendChatInfo.FriendUID = ChatSenderUID;
				FriendChatInfo.FriendName = ChatSenderName;
				FriendChatInfo.MsgList.Add(ChatText);
				FriendChatList.Add(FriendChatInfo);
			}
			else
			{
				FriendChatList[CurFriendChatIndex].MsgList.Add(ChatText);
			} 
		}
        SaveChatData();

        // 所有离线未读消息都收到后，将好友消息设置为已读，刷新界面数据
        if(Page != 0 && Page == MaxPage)
        {
            OnCSChatFriendMsgReadReq(FriendUID, 0);
            Log("UNeonChatSystem::OnCSChatFriendMsgListRsp 开始刷新好友聊天界面数据");
            OnFriendChatChanged.Broadcast();
        }
        
        //OnFriendChatChanged.Broadcast();
        Log(f"UNeonChatSystem::OnCSChatFriendMsgListRsp, FriendUID = {FriendUID}, Page = {Page}, MaxPage = {MaxPage}");
    }

    //好友信息设置为已读, MaxMsgID: 当前已读最大ID,0或者不发，服务器删除所有记录；否则删除小于等于max_id的记录
    void OnCSChatFriendMsgReadReq(int64 FriendUID, int32 MaxMsgID)
    {
        UCSChatFriendMsgReadReqObject MsgObject = Cast<UCSChatFriendMsgReadReqObject>(NewObject(this, UCSChatFriendMsgReadReqObject));
        MsgObject.Setfriend_uid(FriendUID);
        MsgObject.Setmax_id(MaxMsgID);
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
        Log(f"UNeonChatSystem::OnCSChatFriendMsgReadReq, FriendUID = {FriendUID}, MaxMsgID = {MaxMsgID}");
    }

    //好友信息设置为已读   回包
    void OnCSChatFriendMsgReadRsp(UCSChatFriendMsgReadRspObject InMsgObj)
    {
        int ErrorCode = InMsgObj.Geterror_code();
        if(ErrorCode != UProtoErrorCode::Success())
        {
            Warning(f"UNeonChatSystem OnCSChatFriendMsgReadRsp ErrorCode:{ErrorCode}");
            ClientGameUitls::ShowErrorCodeTip(ErrorCode);
            return;
        }
        int64 FriendUID = InMsgObj.Getfriend_uid();
        int32 MaxMsgID = InMsgObj.Getmax_id();
        Log(f"UNeonChatSystem OnCSChatFriendMsgReadRsp FriendUID = {FriendUID}, MaxMsgID = {MaxMsgID}");
    }

    //请求好友未读消息   只登录请求一次
    void OnCSChatNewFriendMsgReq()
    {
        Log(f"UNeonChatSystem OnCSChatNewFriendMsgReq 请求未读好友消息");
        UCSChatNewFriendMsgReqObject MsgObject = Cast<UCSChatNewFriendMsgReqObject>(NewObject(this, UCSChatNewFriendMsgReqObject));
        ClientGameUitls::SendPbMesgToGameServer(MsgObject);
    }

    //请求好友未读消息   回包
    void OnCSChatNewFriendMsgRsp(UCSChatNewFriendMsgRspObject InMsgObj)
    {
        int ErrorCode = InMsgObj.Geterror_code();
        if(ErrorCode != UProtoErrorCode::Success())
        {
            Warning(f"UNeonChatSystem OnCSChatNewFriendMsgRsp ErrorCode:{ErrorCode}");
            ClientGameUitls::ShowErrorCodeTip(ErrorCode);
            return;
        }
        int Len = InMsgObj.Sizecount_list();
        for(int i = 0; i < Len; i++)
        {
            UFriendChatMsgCountObject FriendChatMsgCountObject = InMsgObj.Getcount_list(i);
            FriendChatCountList.Add(FriendChatMsgCountObject);
            int64 FriendUID = FriendChatMsgCountObject.Getfriend_uid();
            // 
            AddFriendChat(FriendUID);
            int32 Count = FriendChatMsgCountObject.Getcount();
            Log(f"FriendUID: {FriendUID}, Count: {Count}");
        }
        
        Log(f"UNeonChatSystem OnCSChatNewFriendMsgRsp Len: {Len}");
    }

    // 服务器推送聊天信息
    void OnCSChatChannelMsgNtf(UCSChatChannelMsgNtfObject InMsgObj)
    {
        Log("UNeonChatSystem OnCSChatChannelMsgNtf Begin!");
        auto ChannelType = InMsgObj.Getchannel_type();
        int Len = InMsgObj.Sizemsg_list();
        int64 FriendUID = InMsgObj.Getfriend_uid();

        //世界聊天数据
		if (ChannelType == UProtoEChatChannelType::CHAT_CHANNEL_TYPE_WORLD())
		{
			for (int i = 0; i < Len; i++)
			{
				CurChatMsgDetailObject = InMsgObj.Getmsg_list(i);
                UChatSenderObject ChatSenderObject = CurChatMsgDetailObject.Mutablesender();

                FChatMsgData ChatMsgData;
                ChatMsgData.SenderName = ChatSenderObject.Getname();
                ChatMsgData.SenderUID = ChatSenderObject.Getuid();
                ChatMsgData.SenderText = CurChatMsgDetailObject.Gettext();
                ChatMsgData.SenderTime = CurChatMsgDetailObject.Getchat_at();
                WorldChatList.Add(ChatMsgData);
				Log(f"SenderTime: {ChatMsgData.SenderTime}, SenderText: {ChatMsgData.SenderText}, SenderUID: {ChatMsgData.SenderUID}, SenderName: {ChatMsgData.SenderName}");
			}
            OnWorldChatChanged.Broadcast();
		}
        //房间小队聊天数据
		if(ChannelType == UProtoEChatChannelType::CHAT_CHANNEL_TYPE_ROOM())
        {
            for (int i = 0; i < Len; i++)
			{
				CurChatMsgDetailObject = InMsgObj.Getmsg_list(i);
				UChatSenderObject ChatSenderObject = CurChatMsgDetailObject.Mutablesender();

                FChatMsgData ChatMsgData;
                ChatMsgData.SenderName = ChatSenderObject.Getname();
                ChatMsgData.SenderUID = ChatSenderObject.Getuid();
                ChatMsgData.SenderText = CurChatMsgDetailObject.Gettext();
                ChatMsgData.SenderTime = CurChatMsgDetailObject.Getchat_at();
                RoomChatList.Add(ChatMsgData);
				Log(f"SenderTime: {ChatMsgData.SenderTime}, SenderText: {ChatMsgData.SenderText}, SenderUID: {ChatMsgData.SenderUID}, SenderName: {ChatMsgData.SenderName}");
			}
            OnRoomChatChanged.Broadcast();
        }
        //好友聊天数据
        if(ChannelType == UProtoEChatChannelType::CHAT_CHANNEL_TYPE_FRIEND())
        {
            for (int i = 0; i < Len; i++)
			{
				CurChatMsgDetailObject = InMsgObj.Getmsg_list(i);

				int32 ChatMsgID = CurChatMsgDetailObject.Getid();
				int32 ChatMsgTime = CurChatMsgDetailObject.Getchat_at();
				UChatSenderObject ChatSenderObject = CurChatMsgDetailObject.Mutablesender();
				int64 ChatSenderUID = ChatSenderObject.Getuid();
				FString ChatSenderName = ChatSenderObject.Getname();
                FString ChatText = f"【好友】{ChatSenderName}: {CurChatMsgDetailObject.Gettext()}";
                Log(f"ChatMsgID: {ChatMsgID}, ChatMsgTime: {ChatMsgTime}, ChatText: {ChatText}, ChatSenderUID: {ChatSenderUID}, ChatSenderName: {ChatSenderName}");

				
				// 收到自己发的消息
                if(FriendUID == ChatSenderUID)
                {
                    int CurFriendChatIndex = GetFriendChatIndex(ChatSenderUID);
					if (CurFriendChatIndex == -1)
					{
						FFriendChatInfo FriendChatInfo;
						FriendChatInfo.FriendUID = ChatSenderUID;
						FriendChatInfo.FriendName = ChatSenderName;
						FriendChatInfo.MsgList.Add(ChatText);
						FriendChatList.Add(FriendChatInfo);
					}
					else
					{
						FriendChatList[CurFriendChatIndex].MsgList.Add(ChatText);
					}
                }
                else
                {
                    int CurFriendChatIndex = GetFriendChatIndex(FriendUID);
                    if(CurFriendChatIndex == -1)
                    {
                        FFriendChatInfo FriendChatInfo;
                        FriendChatInfo.FriendUID = ChatSenderUID;
                        FriendChatInfo.FriendName = ChatSenderName;
						FriendChatInfo.MsgList.Add(ChatText);
						FriendChatList.Add(FriendChatInfo);
                    }
                    else
                    {
                        FriendChatList[CurFriendChatIndex].MsgList.Add(ChatText);
                    }
					
				}
                

			}
            SaveChatData();
            OnFriendChatChanged.Broadcast();
        }
        
        Log(f"UNeonChatSystem OnCSChatChannelMsgNtf ChannelType = {ChannelType}, FriendUID = {FriendUID}, Len = {Len}");

    }
}