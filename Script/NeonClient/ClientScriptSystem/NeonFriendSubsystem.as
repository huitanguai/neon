
event void FFriendSearchEvent(FFriendSearchInfo FriendSearchInfo);
event void FReceiveApplyFriendInfoEvent();
event void FFriendChangeEvent();
event void FFriendStatusChangeEvent(FFriendInfo NewFriendInfo);

enum EFriendSceneStatus
{
    None = 0,
    Lobby = 1,
    Room = 2,
    InGameMap = 3
}

struct FFriendInfo
{
	int64 PlayerUUID;
    FString PlayerName;
    int32 Level;                            //等级
    FString AvataUri;                       //头像地址
    int32 Sex;                              //性别
    bool IsOnline;                          //是否在线
    int32 CurRoomMemberNum;                 //好友在自建房时，当前的人数，不在为0
    int32 MaxRoomMemberNum;                 //好友在自建房时，房间最大人数
    EFriendSceneStatus FriendState;         //好友场景状态
    FText MapName;                          //好友所在地图名称
}

struct FApplyFriendInfo
{
    int64 PlayerUUID;
    FString PlayerName;
}

struct FFriendSearchInfo
{
	int64 PlayerUUID;
    FString PlayerName;
}

struct FFriendInvitationInfo
{
    int64 PlayerUUID;
    FString PlayerName;
    int64 RoomID;
}


class UNeonFriendMgrSubsystem : UScriptSystemBase
{

    UPROPERTY()
	private TArray<FTableCfg_GameModeMap> GameModeMapCfgs;          //用来查找好友所在地图名称

    private TArray<FFriendInfo> OnlineFriendList;                   //在线好友列表
    private TArray<FFriendInfo> OfflineFriendList;                  //离线好友列表
    
    private TArray<FApplyFriendInfo> ApplyFriendList;               //申请的好友列表

    private FFriendInvitationInfo LastCachedFriendInvitationInfo;     //缓存最近一次的好友邀请
   
    private UNeonRoomMgrSubSystem RoomMgr; 
    private int64 RoomID = 0;

    /** 代理 */
    FFriendSearchEvent FriendSearchEvent;
    FReceiveApplyFriendInfoEvent ReceiveApplyFriendInfoEvent;
    FFriendChangeEvent FriendChangeEvent;
    FFriendStatusChangeEvent FriendStatusChangeEvent;

    UFUNCTION(BlueprintOverride)
    void OnPostInit()
    {
        Log("UNeonFriendSubsystem::OnPostInit");

        UDTAccessSystem DTMgr = UDTAccessSystem::Get();
		if(!IsValid(DTMgr))
		{
			Log("UNeonFriendSubsystem::OnPostInit DTMgr Is InValid");
			return;
		}

        // 加载GameModeMap配置
		GameModeMapCfgs.Empty();
		TArray<FName> GameModeMapRowNames = DTMgr.GetAllRowNames(n"GameModeMap");
		for (auto& RowName : GameModeMapRowNames)
		{
			FTableCfg_GameModeMap GameModeMap;
			DTMgr.FindRow(n"GameModeMap", RowName, GameModeMap);
			GameModeMapCfgs.Add(GameModeMap);
		}

    }

    UFUNCTION(BlueprintOverride)
    void OnAllScriptSysteFinishInit()
    {
        Log("UNeonFriendSubsystem::OnAllScriptSysteFinishInit");

        RoomMgr = UNeonClientSysMgr::Get().NeonRoomMgrSys;
        if(!IsValid(RoomMgr))
        {
            Log("UNeonFriendMgrSubsystem::OnAllScriptSysteFinishInit RoomMgr Is InValid");
            return;
        }
        RoomMgr.RoomJoinEvent.AddUFunction(this, n"OnJoinRoomResponse");

    }

    TArray<FFriendInfo> GetOnlineFriendInfoList()
    {
        return OnlineFriendList;
    }

    TArray<FFriendInfo> GetOfflineFriendInfoList()
    {
        return OfflineFriendList;
    }

    TArray<FApplyFriendInfo> GetApplyFriendList()
    {
        return ApplyFriendList;
    }

    FApplyFriendInfo GetApplyFriendInfoByIndex(int32 InIndex)
    {
        return  GetApplyFriendList()[InIndex];
    }

    // 通过ID获取该好友信息
    FFriendInfo GetFriendInfoByID(int64 PlayerUUID)
    {
        FFriendInfo Info;
        for(auto FriendInfo : OnlineFriendList)
        {
            if(FriendInfo.PlayerUUID == PlayerUUID)
            {
                Info = FriendInfo;
                return Info;
            }
        }
        for(auto FriendInfo : OfflineFriendList)
        {
            if(FriendInfo.PlayerUUID == PlayerUUID)
            {
                Info = FriendInfo;
                return Info;
            }
        }
        return Info;
    }

    void InitRequestFriendList()
    {
        Log("请求好友数据");
        UCSFriendQueryDataReqObject ReqObject = Cast<UCSFriendQueryDataReqObject>(NewObject(this, UCSFriendQueryDataReqObject));
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    private bool RemoveFriend(int64 InPlayerUUID)
    {
        
        for(int32 i = 0; i < OnlineFriendList.Num(); i++)
        {
            if(OnlineFriendList[i].PlayerUUID == InPlayerUUID)
            {
                OnlineFriendList.RemoveAt(i);
                return true;
            }
        }

        for(int32 i = 0; i < OfflineFriendList.Num(); i++)
        {
            if(OfflineFriendList[i].PlayerUUID == InPlayerUUID)
            {
                OfflineFriendList.RemoveAt(i);
                return true;
            }
        }

        return false;
    }

    private void SortFriendList()
    {
        _SortFriendList(OnlineFriendList);
        _SortFriendList(OfflineFriendList);;
    }

    private void _SortFriendList(TArray<FFriendInfo>& InFriendList)
    {
        if (InFriendList.Num() <= 1) return;
        QuickSortRecursive(InFriendList, 0, InFriendList.Num() - 1);
    }

    //快速排序
    //分区函数
    private int Partition(TArray<FFriendInfo>& arr, int low, int high)
    {
        FFriendInfo pivot = arr[high];
        int i = low - 1;
    
        for (int j = low; j <= high - 1; j++)
        {
            if (CompareFriendInfo(arr[j], pivot))
            {
                i++;
                // 交换元素
                FFriendInfo temp = arr[i];
                arr[i] = arr[j];
                arr[j] = temp;
            }
        }
    
        // 交换pivot到正确位置
        FFriendInfo temp = arr[i + 1];
        arr[i + 1] = arr[high];
        arr[high] = temp;
    
        return i + 1;
    }

    // 快速排序递归函数
    private void QuickSortRecursive(TArray<FFriendInfo>& arr, int low, int high)
    {
        if (low < high)
        {
            int pi = Partition(arr, low, high);
        
            QuickSortRecursive(arr, low, pi - 1);
            QuickSortRecursive(arr, pi + 1, high);
        }
    }

    // 好友排序比较函数
    bool CompareFriendInfo(FFriendInfo InA, FFriendInfo InB)
    {
        if(InA.IsOnline)
        {
            if(InB.IsOnline)
            {
                if(InA.FriendState == InB.FriendState)
                {
                    return InA.PlayerUUID > InB.PlayerUUID;
                }
                else
                {
                    return InA.FriendState < InB.FriendState;
                }
            }
            else
            {
                return true;
            }
        }
        else
        {
            if(InB.IsOnline)
            {
                return false;
            }
            else
            {
                return InA.PlayerUUID > InB.PlayerUUID;
            }
        }
    }

    FText GetMapNameByMapID(int32 InMapID)
    {
        for (auto& GameModeMapCfg : GameModeMapCfgs)
		{
			if (GameModeMapCfg.MapID == InMapID)
			{
				return GameModeMapCfg.MapName;
			}
		}

        return FText::FromString("");
    }

    private void AddFriendInternal(UFriendInfoObject FriendInfoObject)
    {
        FFriendInfo FriendInfo = ConstructFriendInfo(FriendInfoObject);

        if(FriendInfo.IsOnline)
        {
            OnlineFriendList.Add(FriendInfo);
        }
        else
        {
            OfflineFriendList.Add(FriendInfo);
        }
    }

    private FFriendInfo ConstructFriendInfo(UFriendInfoObject FriendInfoObject)
    {
        if(!IsValid(FriendInfoObject))
            return FFriendInfo();
        UAccountRoleInfoObject RoleInfoObject = FriendInfoObject.MutableRoleInfo();
        if(!IsValid(RoleInfoObject))
            return FFriendInfo();

        FFriendInfo FriendInfo;
        FriendInfo.PlayerUUID = RoleInfoObject.GetPlayerUUID();
        FriendInfo.PlayerName = RoleInfoObject.GetPlayerName();
        FriendInfo.Level = FriendInfoObject.GetLevel();
        FriendInfo.AvataUri = FriendInfoObject.GetAvatarUri();
        FriendInfo.Sex = FriendInfoObject.GetSex();
        FriendInfo.IsOnline = FriendInfoObject.GetIsOnline() == 1;
        FriendInfo.CurRoomMemberNum = FriendInfoObject.GetCurMember();
        FriendInfo.MaxRoomMemberNum = FriendInfoObject.GetMaxMember();
        int32 SceneStatus = FriendInfoObject.GetSceneStatus();
        if(SceneStatus == 1)
        {
            FriendInfo.FriendState = EFriendSceneStatus::Lobby;
        }
        else if(SceneStatus == 2)
        {
            FriendInfo.FriendState = EFriendSceneStatus::Room;
        }
        else if(SceneStatus == 3)
        {
            FriendInfo.FriendState = EFriendSceneStatus::InGameMap;
        }

        int32 MapId = FriendInfoObject.GetMapId();
        if(MapId != 0)
        {
            FriendInfo.MapName = GetMapNameByMapID(MapId);
        }
        else
        {
            FriendInfo.MapName = FText::FromString("");
        }

        return FriendInfo;
    }

    
//#region 协议

    void OnReceiveFriendListMsg(UCSFriendQueryDataRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        int32 FriendListNum = InMsgObj.SizeFriendInfoList();
        for(int32 i = 0; i < FriendListNum; i++)
        {
            UFriendInfoObject FriendInfoObject = InMsgObj.GetFriendInfoList(i);
            AddFriendInternal(FriendInfoObject);
        }

        SortFriendList();

        Log("接收好友数据完成");
    }

    //搜索好友
    void RequestSearchFriendMsg(FString InFriendName)
    {
        UCSRoleSearchReqObject ReqObject = Cast<UCSRoleSearchReqObject>(NewObject(this, UCSRoleSearchReqObject));
        ReqObject.SetPlayerName(InFriendName);
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    void OnReceiveSearchFriendMsg(UCSRoleSearchRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

         UAccountRoleInfoObject RoleInfoObject = InMsgObj.MutableRoleInfo();
            if(!IsValid(RoleInfoObject))
                return;
        
         bool bSearchSuccess = InMsgObj.GetSearchResult() == 1;
         if(bSearchSuccess)
         {
            FFriendSearchInfo SearchResult;
            SearchResult.PlayerName = RoleInfoObject.GetPlayerName();
            SearchResult.PlayerUUID = RoleInfoObject.GetPlayerUUID();
            FriendSearchEvent.Broadcast(SearchResult);
         }
    }

    //添加好友
    void RequestAddFriendMsg(int64 InPlayerUUID, FString InPlayerName)
    {
        UCSFriendApplyAddReqObject ReqObject = Cast<UCSFriendApplyAddReqObject>(NewObject(this, UCSFriendApplyAddReqObject));
        ReqObject.SetPlayerUUID(InPlayerUUID);
        ReqObject.SetPlayerName(InPlayerName);
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    void OnReceiveAddFriendMsg(UCSFriendApplyAddRspObject InMsgObj)
    {
        int32 res = InMsgObj.GetErrorCode();
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        //提示申请成功
        ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("ApplySuccessful"));
    }

    //请求申请好友列表
    void RequestApplyFriendListMsg()
    {
        UCSFriendQueryApplyInfoReqObject ReqObject = Cast<UCSFriendQueryApplyInfoReqObject>(NewObject(this, UCSFriendQueryApplyInfoReqObject));
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    void OnReceiveApplyFriendListMsg(UCSFriendQueryApplyInfoRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        ApplyFriendList.Empty();

        int32 ListNumber = InMsgObj.SizeApplyInfoList();
        for(int i = 0; i < ListNumber; i++)
        {
            UFriendApplyInfoObject ApplyInfoObject = InMsgObj.GetApplyInfoList(i);
            if(!IsValid(ApplyInfoObject))
                continue;
            UAccountRoleInfoObject RoleInfoObject = ApplyInfoObject.MutableApplyRoleInfo();
            if(!IsValid(RoleInfoObject))
                continue;
            FApplyFriendInfo ApplyFriendInfo;
            ApplyFriendInfo.PlayerUUID = RoleInfoObject.GetPlayerUUID();
            ApplyFriendInfo.PlayerName = RoleInfoObject.GetPlayerName();
            ApplyFriendList.Add(ApplyFriendInfo);
        }

        ReceiveApplyFriendInfoEvent.Broadcast();
        Log("接收申请好友数据完成");

    }
   
    //删除好友
    void RequestRemoveFriendMsg(int64 InPlayerUUID)
    {
        UCSFriendRemoveReqObject ReqObject = Cast<UCSFriendRemoveReqObject>(NewObject(this, UCSFriendRemoveReqObject));
        ReqObject.SetPlayerUUID(InPlayerUUID);
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    void OnReceiveRemoveFriendMsg(UCSFriendRemoveRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

    }

    //邀请好友游戏
    void RequestInviteFriend(int64 InPlayerUUID)
    {
        UCSFriendInviteRoomReqObject ReqObject = Cast<UCSFriendInviteRoomReqObject>(NewObject(this, UCSFriendInviteRoomReqObject));
        ReqObject.SetPlayerUUID(InPlayerUUID);
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    void OnReceiveInviteFriend(UCSFriendInviteRoomRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }
    }

    //答复好友是否接受邀请
    void RequestReplyFriendInvitation(FFriendInvitationInfo InFriendInvitationInfo, bool InAccept)
    {
        UCSFriendReplyRoomReqObject ReqObject = Cast<UCSFriendReplyRoomReqObject>(NewObject(this, UCSFriendReplyRoomReqObject));
        ReqObject.SetPlayerUUID(InFriendInvitationInfo.PlayerUUID);
        ReqObject.SetRoomId(InFriendInvitationInfo.RoomID);
        ReqObject.SetPlayerName(InFriendInvitationInfo.PlayerName);
        ReqObject.SetReplyResult(InAccept ? 1 : 2);
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    void OnReceiveReplyFriendInvitaion(UCSFriendReplyRoomRspObject InMsgObj)
    {
        int ErrorCode = InMsgObj.GetErrorCode();
        //Print(f"邀请错误码：{ErrorCode}");
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        //打开RoomTeam界面
		ViewUtil::ShowWnd(GameMainWndName::RoomTeam);
        URoomTeam RoomTeam = Cast<URoomTeam>(ViewUtil::GetWnd(GameMainWndName::RoomTeam));
        if(IsValid(RoomTeam))
        {
            RoomTeam.SetData(InMsgObj.MutableRoomInfo());
        }
    }


    //处理好友请求
    void RequestReplyFriend(int64 InPlayerUUID, bool InAgree)
    {
        UCSFriendReplyReqObject ReqObject = Cast<UCSFriendReplyReqObject>(NewObject(this, UCSFriendReplyReqObject));
        ReqObject.SetPlayerUUID(InPlayerUUID);
        ReqObject.SetReplyResult(InAgree ? 1 : 2);
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    void OnReceiveReplyFriend(UCSFriendReplyRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        //好友答复后，重新请求一下好友申请列表数据来刷新
        RequestApplyFriendListMsg();
    }

    //请求查询好友房间信息
    void RequestQueryFriendRoomInfoMsg(int64 InPlayerUUID)
    {
        UCSFriendQueryFriendRoomReqObject ReqObject = Cast<UCSFriendQueryFriendRoomReqObject>(NewObject(this, UCSFriendQueryFriendRoomReqObject));
        ReqObject.SetPlayerUUID(InPlayerUUID);
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    void OnReceiveQueryFriendRoomInfoMsg(UCSFriendQueryFriendRoomRspObject InMsgObj)
    {
        //0代表成功
        if(InMsgObj.GetErrorCode() == 0)
        {
            URoomInfoObject RoomInfo = InMsgObj.MutableRoomInfo();
            OnReceiveQueryFriendRoomInfo(RoomInfo);
        }
    }

    //好友数据变化通知
    void OnNtyFriendChangeMsg(UCSFriendChangeNtfObject InMsgObj)
    {
        int32 ChangeType = InMsgObj.GetChangeType();
        bool bAddFriend = ChangeType == 1;
        bool bRemoveFriend = ChangeType == 2;

        UFriendInfoObject FriendInfoObject = InMsgObj.MutableChangeFriendInfo();
        if(!IsValid(FriendInfoObject))
            return;

        if(bAddFriend)
        {
            AddFriendInternal(FriendInfoObject);
            SortFriendList();
            FriendChangeEvent.Broadcast();
        }

        if(bRemoveFriend)
        {
            UAccountRoleInfoObject RoleInfoObject = FriendInfoObject.MutableRoleInfo();
            if(!IsValid(RoleInfoObject))
                return;
            if(RemoveFriend(RoleInfoObject.GetPlayerUUID()))
            {
                SortFriendList();
                FriendChangeEvent.Broadcast();
            }
        }
    }

    //好友申请列表变化通知
    void OnNtyFriendApplyListChangeMsg(UCSFriendApplyAddNtfObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        //好友申请列表变化后，重新拉取
        RequestApplyFriendListMsg();

    }

    //好友状态变化通知(单个好友状态变化时下发通知)
    void OnNtyFriendStatusChangeMsg(UCSFriendStatusNtfObject InMsgObj)
    {
        UFriendInfoObject FriendInfoObject = InMsgObj.MutableFriendInfo();
        if(!IsValid(FriendInfoObject))
            return;
        UAccountRoleInfoObject RoleInfoObj = FriendInfoObject.MutableRoleInfo();
         if(!IsValid(RoleInfoObj))
            return;

        //是否为在线好友状态发生变化
        for(int32 i = 0; i < OnlineFriendList.Num(); i++)
        {
            if(OnlineFriendList[i].PlayerUUID == RoleInfoObj.GetPlayerUUID())
            {
                FFriendInfo NewFriendInfo = ConstructFriendInfo(FriendInfoObject);
                //好友从在线状态变为离线状态
                if(NewFriendInfo.IsOnline == false)
                {
                    OnlineFriendList.RemoveAt(i);
                    AddFriendInternal(FriendInfoObject);
                    SortFriendList();
                }
                else
                {
                    OnlineFriendList[i] = NewFriendInfo;
                }
                FriendStatusChangeEvent.Broadcast(NewFriendInfo);
                break;
            }
        }

        //是否为离线好友状态发生变化
        for(int32 i = 0; i < OfflineFriendList.Num(); i++)
        {
            if(OfflineFriendList[i].PlayerUUID == RoleInfoObj.GetPlayerUUID())
            {
                OfflineFriendList.RemoveAt(i);
                AddFriendInternal(FriendInfoObject);
                SortFriendList();
                FriendChangeEvent.Broadcast();
                break;
            }
        }
    }

    //好友被邀请通知
    void OnNtyFriendInviteRoomMsg(UCSFriendInviteRoomNtfObject InMsgObj)
    {
        UAccountRoleInfoObject RoleInfoObj = InMsgObj.MutableInviterInfo();
        if(!IsValid(RoleInfoObj)) return;
        URoomInfoObject RoomInfoObj = InMsgObj.MutableRoomInfo();
        if(!IsValid(RoomInfoObj)) return;

        LastCachedFriendInvitationInfo.PlayerUUID = RoleInfoObj.GetPlayerUUID();
        LastCachedFriendInvitationInfo.PlayerName = RoleInfoObj.GetPlayerName();
        LastCachedFriendInvitationInfo.RoomID = RoomInfoObj.GetRoomId();

        FOnFinishAsyncCreateAndShowGameMainWnd BackCreate;
        BackCreate.BindUFunction(this, n"OnCreateFriendInvitation");
        ViewUtil::ShowWndBack(GameMainWndName::FriendInvitation, BackCreate);

    }

    //好友答复是否接受邀请进入房间通知
    void OnNtyFriendReplyRoomMsg(UCSFriendReplyRoomNtfObject InMsgObj)
    {
        int32 ReplyResult = InMsgObj.GetReplyResult();
        //1代表接受，2代表拒绝
        OnFriendReplyInviteRoom(InMsgObj.MutableReplierInfo(), InMsgObj.MutableRoomInfo(), ReplyResult == 1);
    }

//#region 房间

    UFUNCTION()
    void OnJoinRoomResponse(int32 InErrorCode)
    {
        if(InErrorCode != UProtoErrorCode::Success())
        {
            Log(f"UNeonFriendMgrSubsystem::OnJoinRoomResponse Leave Error ErrorCode={InErrorCode}");
            return;
        }
        ViewUtil::ShowWnd(GameMainWndName::RoomTeam);
    }

    UFUNCTION()
	void OnReceiveQueryFriendRoomInfo(URoomInfoObject InRoomInfoObject)
	{
		if(!IsValid(InRoomInfoObject))
		{
			Log("UNeonFriendMgrSubsystem::OnReceiveQueryFriendRoomInfo InRoomInfoObject Is InValid");
			return;
		}
		
		RoomID = InRoomInfoObject.GetRoomId();

		if(!InRoomInfoObject.GetPassword().IsEmpty())
		{
			// 需要输入房间密码：使用全局CommonInputPopup（便于通用复用）
            FCommonInputPopupData PopupData;
            PopupData.ListenerObject = this;
            PopupData.BtnEnterFunc = n"OnJoinRoomPasswordConfirm";
            PopupData.bAllowEmpty = false;

            ClientGameUitls::ShowCommonInputPopup(PopupData);
		}
		else
		{
			 RequestJoinRoom("");
		}
	}

	UFUNCTION()
	void OnFriendReplyInviteRoom(UAccountRoleInfoObject InRoleInfoObj, URoomInfoObject InRoomInfoObj, bool InAccept)
	{
		if(InAccept)
		{
			//判断玩家当前是否在自建房
			if(RoomMgr.IsPlayerInRoom())
			{
				//Print("玩家在房间");
			}
			else
			{
				//Print("玩家不在房间");
				// 打开RoomTeam界面
				ViewUtil::ShowWnd(GameMainWndName::RoomTeam);
        		URoomTeam RoomTeam = Cast<URoomTeam>(ViewUtil::GetWnd(GameMainWndName::RoomTeam));
        		if(IsValid(RoomTeam))
        		{
            		RoomTeam.SetData(InRoomInfoObj);
        		}
			}
		}
		else
		{
			
		}

	}

	UFUNCTION()
    void OnJoinRoomPasswordConfirm(FText InInput)
    {
        RequestJoinRoom(InInput.ToString());
    }

    void RequestJoinRoom(FString InInput)
    {
        UC2SJoinRoomMsgObject MsgObject = Cast<UC2SJoinRoomMsgObject>(NewObject(this, UC2SJoinRoomMsgObject));
        MsgObject.SetPassword(InInput);
        MsgObject.SetRoomId(RoomID);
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
        }
        RoomMgr.RequestC2SJoinRoomMsg(MsgObject);
    }
//#endregion

    UFUNCTION()
	void OnCreateFriendInvitation(UWndBase NewWndObject)
	{
		UFriendInvitation FriendInvitation = Cast<UFriendInvitation>(NewWndObject);
		if (!IsValid(FriendInvitation))
			return;
		FriendInvitation.SetData(LastCachedFriendInvitationInfo);
	}
}