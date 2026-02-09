

class UNeonDsLogicSubsystemAS : UNeonDsLogicSubsystem
{
	private bool IsFuncOpen = true;		// 本功能总开关
	private FString MyIp = "127.0.0.1"; // 这是默认值。实际值由命令行启动时输入，不用修改
	private int32 MyPort = 12300;		// 这是默认值。实际值由命令行启动时输入，不用修改
	private int32 MyDsId = 0;			// 固定填0,不用修改
	private bool IsTestMode = true;		// 暂时写死为true

	private FString DSIp;				// 作为DS时所在的IP
	private int32 DSPort;				// 作为DS时所用的端口
	private int32 DSId;					// 作为DS时获得分配的ID，由DSA分配
	private int32 DSPid;

	private FString _CachedServerIp;
	private int32 _CachedServerPort;

	private URoomInfoObject RoomInfo;   //房间数据
	private US2CDSNtyPullUpMsgObject MsgObj;
    // private TMap<int64, URoomMemberInfoObject> RoomMemberInfoMap;  //房间成员数据map
    private TMap<int64, bool> PlayerEquipInfoMap;  //玩家装备数据map，数据暂时使用bool类型，正式实现时使用正式的装备数据
	private bool HasConnect = false;	//是否已经连接DSA了
	private bool HasPostLoadMap = false;//是否已经地图加载完成
	private bool HasSendPullUp = false;	//是否已经报告过拉取成功了
	private bool IsInSendingPullUp = false;
	private bool IsInReConnecting = false;

	private int32 HeartBeatMark = 0;	//心跳次数标记，发出加1，收到回复减1
	private FTimerHandle _HeartbeatTickHandle;
	private FTimerHandle _ReConnectTickHandle;

	private int64 PullUpTime = 0;	//PullUp时的时间戳
	private int64 DsMaxTime = 3600 * 6;	//DS最长存活时间6小时

	private int32 ReconnectCount = 0;	//重连次数
	private int32 MaxReconnectCount = 3;	//最大重连次数

	private TArray<FTableCfg_GameModeDifficulty> GameModeDifficultyCfgs;

	UFUNCTION(BlueprintOverride)
	void OnPreDestroy()
	{
		MsgObj = nullptr;

		System::ClearAndInvalidateTimerHandle(_HeartbeatTickHandle);
		System::ClearAndInvalidateTimerHandle(_ReConnectTickHandle);
	}

	UFUNCTION(BlueprintOverride)
	void OnPostInit()
	{
		if (IsFuncOpen == false)
		{
			// 功能待实现完整，先屏蔽
			return;
		}

		int DSConnectMode = 0;
		FString DSAIp = "";
		int32 DSAPort = 0;
		int32 difficulty = 0;
		//下面数据不是必须输入的，不做强制
		int32 mapId = 0;
		FParse::Value(FCommandLine::Get(), "mapId=", mapId);
		int32 taskLineId = 0;
		FParse::Value(FCommandLine::Get(), "taskLineId=", taskLineId);
		FString dsFullPath = "";
		FParse::Value(FCommandLine::Get(), "dsFullPath=", dsFullPath);

		int32 noNetThreadParam = 0;
		FParse::Value(FCommandLine::Get(), "notNetThread=", noNetThreadParam);

		if (FParse::Value(FCommandLine::Get(), "DSConnectMode=", DSConnectMode) &&
			FParse::Value(FCommandLine::Get(), "DSAIp=", DSAIp) &&
			FParse::Value(FCommandLine::Get(), "DSAPort=", DSAPort) &&
			FParse::Value(FCommandLine::Get(), "DSIP=", MyIp) &&
			FParse::Value(FCommandLine::Get(), "port=", MyPort) &&
			FParse::Value(FCommandLine::Get(), "Difficulty=", difficulty))
		{

			Log(f"UNeonDsLogicSubsystemAS::Initialize, get command line, DSConnectMode={DSConnectMode}, DSAIp={DSAIp}, DSAPort={DSAPort}, MyIp={MyIp}, port={MyPort}, mapId={mapId}, Difficulty={difficulty}, taskLineId={taskLineId}, dsFullPath={dsFullPath}");
		}
		else
		{
			Log(f"UNeonDsLogicSubsystemAS::Initialize, get command line not full, so exit");
			return;
		}

		this.NoNetThread = noNetThreadParam != 0;
		this.DSIp = MyIp;
		this.DSPort = MyPort;
		this.DSId = MyDsId;
		this.DSPid = GetCurrentProcessID();

		if (DSConnectMode == 0 || DSAIp.IsEmpty() || DSAPort <= 0 || MyIp.IsEmpty() || MyPort <= 0)
		{
			Print(f"UNeonDsLogicSubsystemAS Init failure, DSAIP:{DSAIp}, DSAPort:{DSAPort}");
			return;
		}

		_CachedServerIp = DSAIp;
		_CachedServerPort = DSAPort;
		if (!ConnectToGameServer(DSAIp, DSAPort))
		{
			Print(f"UNeonDsLogicSubsystemAS  start ConnectServer failure, DSAIP:{_CachedServerIp}, DSAPort:{_CachedServerPort}");
			return;
		}
	}

	UFUNCTION(BlueprintOverride)
	private void OnConnectEvent(int ErrorCode, FString Reason)
	{
		Log(f"UNeonDsLogicSubsystemAS::OnConnectEvent, Target GameServer:{_CachedServerIp}:{_CachedServerPort}, IsReConnectSucc:{IsInReConnecting}");
		System::ClearAndInvalidateTimerHandle(_ReConnectTickHandle);
		this.HasConnect = true;
		_TrySendMsgNtyPullUp();

		if(IsInReConnecting)
		{
			// todo：网络重连成功，业务上要做什么操作？
			this.ReconnectCount = 0;
		}
		IsInReConnecting = false;
	}

	UFUNCTION(BlueprintOverride)
	private void OnDisConnectEvent(int ErrorCode, FString Reason)
	{
		this.HasConnect = false;
		Error(f"UNeonDsLogicSubsystemAS::OnDisConnectEvent, Target GameServer:{_CachedServerIp}:{_CachedServerPort}");

		// 启动重连流程
		_StartReConnect();
	}

	UFUNCTION(BlueprintOverride)
	private void OnConnectFailEvent(int ErrorCode, FString Reason)
	{
		IsInReConnecting = false;
		this.HasConnect = false;
		Print(f"UNeonDsLogicSubsystemAS::OnConnectFailEvent, ErrorCode:{ErrorCode}, Reason:{Reason}");

		if (this.ReconnectCount >= this.MaxReconnectCount)
		{
			auto exitReason = FString::Format("DsExitReason: Connect DS fail, already try {0} times" , this.ReconnectCount);
			RequestExit(exitReason);

		} else 
		{
			_StartReConnect();
		}
	}

	UFUNCTION(BlueprintOverride)
	void PostLoadMap(const FString& MapName)
	{
		Log(f"UNeonDsLogicSubsystemAS::PostLoadMapExt {MapName}");
		this.HasPostLoadMap = true;
		_TrySendMsgNtyPullUp();
	}

	private void _StartReConnect()
	{
		System::ClearAndInvalidateTimerHandle(_ReConnectTickHandle);
		_ReConnectTickHandle = System::SetTimer(this, "_TryReConnect", 3.0, true);
		this.ReconnectCount++;
	}

	UFUNCTION()
	private void _TryReConnect()
	{
		ForceCloseConnectToGameServer();
		
		IsInReConnecting = true;
		if (!ConnectToGameServer(_CachedServerIp, _CachedServerPort))
		{
			Error(f"UNeonDsLogicSubsystemAS start ReConnectServer failure, DSAIP:{_CachedServerIp}, DSAPort:{_CachedServerPort}");
			return;
		}
	}

	private void _TrySendMsgNtyPullUp()
	{
		if(HasPostLoadMap && HasConnect && !HasSendPullUp)
		{
			if(!IsInSendingPullUp) // 防止等回复的过程中重入
			{
				IsInSendingPullUp = SendMsgNtyPullUp();
				if (IsInSendingPullUp == false)
				{
					Error(f"_TrySendMsgNtyPullUp, SendMsgNtyPullUp fail");
				}
			}
		}
	}
	
	private bool SendMsgNtyPullUp()
	{
		auto inst = GetGameInstance();
		auto msg = NewObject(inst, UC2SDSNtyPullUpMsgObject);
		msg.SetDSID(this.DSId);
		msg.SetIP(this.DSIp);
		msg.SetPort(this.DSPort);
		msg.SetPid(String::Conv_IntToString(this.DSPid));
		msg.SetUniqueId("");
		int cmdId = UProtoMsgId::MSG_ID_C2SDSNtyPullUpMsg();
		bool res = SendMessage(cmdId, msg.SerializeToTArray());
		Log(f"UNeonDsLogicSubsystemAS::SendMsgNtyPullUp, cmdId:{cmdId}, DSID:{this.DSId}, DSIp:{this.DSIp}, DSPort:{this.DSPort}, Pid:{this.DSPid}, IsSendCmdSucc:{res}");
		return res;
	}
	
	void HandleMsgNtyPullUp(US2CDSNtyPullUpMsgObject msg)
	{
		IsInSendingPullUp = false;
		this.HasSendPullUp = true;
		auto dsid = msg.GetDSID();
		auto ip = msg.GetIP();
		auto port = msg.GetPort();
		auto uniqueId = msg.GetUniqueId();
		auto pid = msg.GetPid();
		Log(f"UNeonDsLogicSubsystemAS::HandleMsgNtyPullUp, DSID:{dsid}, IP:{ip}, Port:{port}, UniqueId:{uniqueId}, Pid:{pid}");
		// Print(f"S2CDSNtyPullUpMsg Handler, DSID:{packet.GetDSID()}, IP:{packet.GetIP()}, Port:{packet.GetPort()}, UniqueId:{packet.GetUniqueId()}, Pid:{packet.GetPid()}");
		if (this.DSId == 0)
		{
			this.DSId = dsid;
		}
		this.RoomInfo = msg.MutableRoomInfo();
        int playerCount = msg.SizeRoomMemberInfoList();
		auto RoomId = RoomInfo.GetRoomId();
		auto RoomName = RoomInfo.GetRoomName();
		auto DiffLevel = RoomInfo.GetDifficulty();
		auto MapId = RoomInfo.GetMapId();
		auto OwnerUID = RoomInfo.GetOwnerPlayerId();
		//打印房间信息
		Log(f"UNeonDsLogicSubsystemAS::HandleMsgNtyPullUp, RoomInfo: RoomId:{RoomId} RoomName:{RoomName} DiffLevel:{DiffLevel} MapId:{MapId} OwnerPlayerId:{OwnerUID}");
		MsgObj = nullptr;
		this.RoomMemberInfoMap.Empty();
		MsgObj = NewObject(this, US2CDSNtyPullUpMsgObject);
		MsgObj.CopyFrom(msg);
        for (int32 i = 0; i < playerCount; i++)
        {
            auto memberInfo = MsgObj.GetRoomMemberInfoList(i);
            auto playerId = memberInfo.MutableRoleInfo().GetPlayerUUID();
            this.RoomMemberInfoMap.Add(playerId, memberInfo);
            this.PlayerEquipInfoMap.Add(playerId, false);


			//打印带入局内物品信息
			auto PlayerName = memberInfo.MutableRoleInfo().GetPlayerName();
			int Len = memberInfo.SizeBagItemList();
			for(int32 j = 0; j < Len; j++)
			{
				UInventoryItemInfoObject BagItemInfo = memberInfo.GetBagItemList(j);
				if(IsValid(BagItemInfo))
				{
					int32 ItemCfgID = BagItemInfo.GetItemCfgID();
					int32 ItemNum = BagItemInfo.GetItemNum();
					int32 ItemPos = BagItemInfo.GetPosition();
					Log(f"UNeonDsLogicSubsystemAS::HandleMsgNtyPullUp, PlayerUID:{playerId} PlayerName:{PlayerName} ItemID:{ItemCfgID} ItemNum:{ItemNum} ItemPos:{ItemPos}");
				}
			}
        }

		OnPullUp();

		//屏蔽但保留，预防之后由于消息过大，需要改为使用以下方式
        //bool res = SendMsgQueryEquip();
        //if (res == false) {
        //    Log(f"UNeonDsLogicSubsystemAS::SendMsgQueryEquip fail");
        //}
		//
		//US2CDSNtyPullUpMsg 消息保证不会过大，可以直接发 NtyReady
		bool res = SendMsgNtyReady();
		if (res == false) {
			Error(f"SendMsgNtyReady fail");
		}
		_HeartbeatTickHandle = System::SetTimerByName(this, n"HeartBeatTick", 5.0f, true, false, 1.0f);

		this.PullUpTime = MarkUtil::GetServerTime();
	}
	
	bool SendMsgQueryEquip() const 
    {   
        auto inst = GetWorld().GetGameInstance(); 
        auto msg = NewObject(inst, UC2SDSQueryEquipMsgObject); 
        
        int oncePlayerCount = 1;    //每个消息拉取几个玩家的数据
        int count = 0;
        for (auto Element : this.PlayerEquipInfoMap)
		{
            auto playerId = Element.GetKey();
            auto data = Element.GetValue();
			if (data == false)  //temp,暂时，之后采用正式数据类型之后，这里要改
            {   
                msg.AddPlayerUidList(playerId);
                count++;
                if (count >= oncePlayerCount)
                {
                    break;
                }
            }
		}

        int cmdId = UProtoMsgId::MSG_ID_C2SDSQueryEquipMsg();
        //bool res = NeonConnector.SendData(cmdId, msg.SerializeToTArray()); 
        bool res = SendMessage(cmdId, msg.SerializeToTArray());
        return res;
    }

    void HandleMsgQueryEquip(US2CDSQueryEquipMsgObject msg) 
    {
        int playerCount = msg.SizePlayerUidList();
        for (int32 i = 0; i < playerCount; i++)
        {
            auto playerId = msg.GetPlayerUidList(i);
            this.PlayerEquipInfoMap[playerId] = true;
        }

        bool allPlayerHaveData = true;
        for (auto Element : this.PlayerEquipInfoMap)
		{
            auto data = Element.GetValue();
			if (data == false)  //temp,暂时，之后采用正式数据类型之后，这里要改
            {   
                allPlayerHaveData = false;
                break;
            }
		}
        if (allPlayerHaveData == false) 
        {
            bool res = SendMsgQueryEquip();
            if (res == false) {
                Log(f"SendMsgQueryEquip fail");
            }
        } else {
            bool res = SendMsgNtyReady();
            if (res == false) {
                Log(f"SendMsgQueryEquip fail");
            }
			System::SetTimerByName(this, n"HeartBeatTick", 5.0f, true, false, 1.0f);
        }
    }

    bool SendMsgNtyReady() const
    {   
		auto inst = GetWorld().GetGameInstance(); 
        auto msg = NewObject(inst, UC2SDSNtyReadyMsgObject); 
		msg.SetDSID(this.DSId);
        int cmdId = UProtoMsgId::MSG_ID_C2SDSNtyReadyMsg();
        //bool res = NeonConnector.SendData(cmdId, msg.SerializeToTArray()); 
        bool res = SendMessage(cmdId, msg.SerializeToTArray()); 
        return res;

    }
    void HandleMsgNtyReady(US2CDSNtyReadyMsgObject msg) 
    {
        Log(f"UNeonDsLogicSubsystemAS::HandleMsgNtyReady Handler");
    }
	
	UFUNCTION()
	void HeartBeatTick()
	{
		CheckDsTimeOunt();
		if (this.HasConnect == false)
		{
			this.HeartBeatMark = 0;
			return;
		}
		SendMsgNtyHeartBeat();
	}

	void CheckDsTimeOunt()
	{
		int64 NowTime = MarkUtil::GetServerTime();
		if (NowTime - this.PullUpTime > this.DsMaxTime)
		{
			auto exitReason = FString::Format("DsExitReason: DsTimeOunt, DS max time is {0} seconds" , this.DsMaxTime);
			RequestExit(exitReason);
		}
	}

	bool SendMsgNtyHeartBeat()
	{
		Log(f"UNeonDsLogicSubsystemAS::SendMsgNtyHeartBeat, start");
		auto msg = NewObject(this, UC2SDSNtyHeartBeatMsgObject);
		msg.SetDSID(this.DSId);
		int cmdId = UProtoMsgId::MSG_ID_C2SDSNtyHeartBeatMsg();

		bool bRes = SendMessage(cmdId, msg.SerializeToTArray());
		Log(f"UNeonDsLogicSubsystemAS::SendMsgNtyHeartBeat, end");

		this.HeartBeatMark++;
		if (this.HeartBeatMark > 10)
		{
			Error(f"SendMsgNtyHeartBeat, 异常:当前累积{HeartBeatMark}个心跳包未收到回应");
		}
		return bRes;
	}
	void HandleMsgNtyHeartBeat(US2CDSNtyHeartBeatMsgObject msg) 
    {
        Log(f"UNeonDsLogicSubsystemAS::HandleMsgNtyHeartBeat");
		this.HeartBeatMark--;
    }

	/**发送结算数据 */
	bool SendMsgNtySettlement(TMap<int64, FPlayerDSBagData> PlayerToBagListDic, TMap<int64, FPlayerDSSettlementData> PlayerSettlementDataList)
	{
		Log(f"UNeonDsLogicSubsystemAS::SendMsgNtySettlement, start");
		auto msg = NewObject(this, UC2SDSNtySettlementMsgObject);
		msg.SetDSID(this.DSId);

		//玩家名-玩家装备列表
		for(auto Elem : PlayerToBagListDic)
		{
			int64 PlayerUID = Elem.GetKey();
			auto SettleObj = msg.AddSettleInfoList();
			SettleObj.SetPlayerUid(PlayerUID);

			//结算信息:对决结果，对局开始事件，结束时间，收获，盈亏，评级
			if(PlayerSettlementDataList.Contains(PlayerUID))
			{
				FPlayerDSSettlementData Data = PlayerSettlementDataList[PlayerUID];
				SettleObj.SetResult(int32(Data.Result));
				SettleObj.SetStartTime(Data.StartTime);
				SettleObj.SetEndTime(Data.EndTime);
				SettleObj.SetObtain(Data.Obtain);
				SettleObj.SetBenefit(Data.Benefit);
				SettleObj.SetLevel(int32(Data.Level));
			}
			
			if(Elem.GetValue().ItemList.IsEmpty()) continue;

			//带出装备列表	
			for(auto Item : Elem.GetValue().ItemList)
			{
				auto RewadItemObj = SettleObj.AddRewardItemList();
				RewadItemObj.SetCfgID(Item.ItemCfgID);
				FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(Item.ItemCfgID);
				RewadItemObj.SetCount(Item.ItemNum);
				RewadItemObj.SetDurability(Item.CurDuraitity);
				Log(f"UNeonDsLogicSubsystemAS::SendMsgNtySettlement, PlayerUid:{PlayerUID} PlayerName:{Elem.GetValue().PlayerName} DetailType:{ItemCfg.DetailType} ItemId:{Item.ItemCfgID} ItemNum:{Item.ItemNum} CurDuraitity:{Item.CurDuraitity}");
			}
		}

		int cmdId = UProtoMsgId::MSG_ID_C2SDSNtySettlementMsg();
		//bool bRes = NeonConnector.SendData(cmdId, msg.SerializeToTArray());
		bool bRes = SendMessage(cmdId, msg.SerializeToTArray());
		Log(f"UNeonDsLogicSubsystemAS::SendMsgNtySettlement, end");
		return bRes;
	}

	/**结算回包 */
	void HandleMsgNtySettlement(US2CDSNtySettlementMsgObject msg) 
    {
        Log(f"UNeonDsLogicSubsystemAS::HandleMsgNtySettlement Handler");
		if(msg.IsNull_())
		{
			Warning("OnReceiveS2CDSNtySettlementMsg Msg Is NULL");
			return;
		}

		int32 ErrorCode = msg.GetErrorCode();
		int32 DSID = msg.GetDSID();
		Log(f"UNeonDsLogicSubsystemAS OnReceiveS2CDSNtySettlementMsg ErrorCode:{ErrorCode} DSID:{DSID}");
    }

	void HandleMsgNtyCommand(US2CGSNtyCommandMsgObject msg)
	{
		Log(f"UNeonDsLogicSubsystemAS::HandleMsgNtyCommand");
		FString commandText = msg.GetCommandText();
		Log(f"commandText = {commandText}");

		
	}

	void CloseConnect()
	{
		this.HasConnect = false;
		Print(f"UNeonDsLogicSubsystemAS::CloseConnect");
	}

	UFUNCTION(BlueprintOverride)
	bool SendMsgNtyJoin(int64 playerId) const
	{
		auto inst = GetWorld().GetGameInstance();
		auto msg = NewObject(inst, UC2SDSNtyJoinMsgObject);
		msg.SetDSID(this.DSId);
		msg.SetPlayerUid(playerId);
		int cmdId = UProtoMsgId::MSG_ID_C2SDSNtyJoinMsg();
		//bool res = NeonConnector.SendData(cmdId, msg.SerializeToTArray());
		bool res = SendMessage(cmdId, msg.SerializeToTArray());
		Log(f"UNeonDsLogicSubsystemAS::SendMsgNNtyJoin, cmdId:{cmdId}, DSID:{this.DSId}, playerId:{playerId}, res:{res}");
		return res;
	}

	UFUNCTION(BlueprintOverride)
	bool SendMsgNtyLeave(int64 playerId, int32 reason) const
	{
		auto inst = GetWorld().GetGameInstance();
		auto msg = NewObject(inst, UC2SDSNtyLeaveMsgObject);
		msg.SetDSID(this.DSId);
		msg.SetPlayerUid(playerId);
		msg.SetReason(reason);
	
		int cmdId = UProtoMsgId::MSG_ID_C2SDSNtyLeaveMsg();
		//bool res = NeonConnector.SendData(cmdId, msg.SerializeToTArray());
		bool res = SendMessage(cmdId, msg.SerializeToTArray());
		Log(f"UNeonDsLogicSubsystemAS::SendMsgNNtyLeave, cmdId:{cmdId}, DSID:{this.DSId}, playerId:{playerId}, reason:{reason}, res:{res}");
		return res;
	}

	bool SendPbMsgToGameServer(int32 PbMesgID, UBaseProtobufMsgObject Msg)
    {
		//bool bRes = NeonConnector.SendData(PbMesgID, Msg.SerializeToTArray());
		bool bRes = SendMessage(PbMesgID, Msg.SerializeToTArray());
        return bRes;
    }

	void HandleMsgKickOutMember(US2CNtyKickOutMemberMsgObject msg)
	{
		Log(f"UNeonDsLogicSubsystemAS::HandleMsgKickOutMember");
		auto playerUUID = msg.GetPlayerUUID();
		auto reason = msg.GetKickOutReason();
		HandleDsaKickPlayer(playerUUID, reason);
	}
	
	UFUNCTION(BlueprintOverride)
	void GmKickPlayer(int64 playerId)
	{
		int reason = 4;	//QMR_GmKicked
		HandleDsaKickPlayer(playerId, reason);
	}

	//本局成员信息
	URoomMemberInfoObject GetRoomMemberInfo(int64 PlayerUID)
	{
		if(this.RoomMemberInfoMap.Contains(PlayerUID))
		{
			return this.RoomMemberInfoMap[PlayerUID];
		}

		return nullptr;
	}

	//是否主动放弃本局
	bool IsAbandonMatch(int64 PlayerUID)
	{
		URoomMemberInfoObject RoomMemberInfo = GetRoomMemberInfo(PlayerUID);
		if(RoomMemberInfo !=nullptr)
		{
			return EMemberEnterStatus(RoomMemberInfo.GetEnterStatus()) == EMemberEnterStatus::EMemberEnterStatus_Abandon;
		}

		return false;
	}

	//本局房间信息
	URoomInfoObject GetRoomInfo()
	{
		return this.RoomInfo;
	}

	void InitCfg()
	{
		UDTAccessSystem DTMgr = UDTAccessSystem::Get();
		if(!IsValid(DTMgr))
		{
			Log("UNeonDsLogicSubsystemAS::OnPostInit DTMgr Is InValid");
			return;
		}
		// 加载GameModeDifficulty配置
		GameModeDifficultyCfgs.Empty();
		TArray<FName> GameModeDifficultyRowNames = DTMgr.GetAllRowNames(n"GameModeDifficulty");
		for (auto& RowName : GameModeDifficultyRowNames)
		{
			FTableCfg_GameModeDifficulty GameModeDifficultyCfg;
			DTMgr.FindRow(n"GameModeDifficulty", RowName, GameModeDifficultyCfg);
			GameModeDifficultyCfgs.Add(GameModeDifficultyCfg);
		}
	}
	
	/** 获取难度配置 */
	FTableCfg_GameModeDifficulty GetTableCfg_GameModeDifficulty(const int32& InDiffID)
	{
		if(GameModeDifficultyCfgs.IsEmpty()) 
		{
			InitCfg();
		}

		for (auto& GameModeDifficultyCfg : GameModeDifficultyCfgs)
		{
			if (GameModeDifficultyCfg.ID == InDiffID)
			{
				return GameModeDifficultyCfg;
			}
		}
		
		return FTableCfg_GameModeDifficulty();
	}
}


