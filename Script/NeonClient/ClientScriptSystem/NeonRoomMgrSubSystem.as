
struct FMapDiffs
{
	TMap<int32, FTableCfg_GameModeDifficulty> GameModeDifficultyDic;
}

struct FServerSendedPlayModeCfg
{
	int32 ModeID;
	TArray<int32> RelatedMapId;
	int32 SelectMode;
	int32 IsShow;
}

enum ERoomStatus
{
	None = 1,
	CanStart = 2,
	NotEquipmentEnough = 3,
	NotAllReady = 4,
	NotMoneyEnough = 5
}

event void FRoomListEvent(int32 InErrorCode, TArray<URoomInfoObject> InList);
event void FRoomInfoEvent(int32 InErrorCode, URoomInfoObject InInfo);
event void FRoomErrorCodeEvent(int32 InErrorCode);
event void FRoomMemberListEvent(int64 InRoomId, TArray<URoomMemberInfoObject> InMemberList);
event void FNotifyRoomStartEvent(FString InDSIP, int32 InDSPort);
event void FNotifyModifyRoomEvent(URoomInfoObject InInfo);
event void FNotifyQueryPlayModeCfgMsgEvent();

class UNeonRoomMgrSubSystem : UNeonRoomSubsystem
{
	/** 记录数据 */
	UPROPERTY()
	private TArray<TObjectPtr<URoomMemberInfoObject>> RoomMemberList;	//当前所在房间成员列表
	UPROPERTY()
	private TObjectPtr<URoomInfoObject> CurrentRoomInfo;	//当前所在房间信息
	UPROPERTY()
	private TMap<int32, FMapDiffs> ModeIDToDifficultyDic; //有效的地图难度配置 {ModeID -> {DifficultyID -> FTableCfg_GameModeDifficulty}}
	UPROPERTY()
	private TMap<int32, FText> ModeIDToNameDic; //有效的地图名称 {ModeID -> MapName}
	UPROPERTY()
	private TArray<FServerSendedPlayModeCfg> ServerSendedPlayModeCfgs; // 服务器下发的游戏模式配置
	UPROPERTY()
	private TArray<FTableCfg_PlayMode> PlayModeCfgs;				   
	UPROPERTY()
	private TArray<FTableCfg_GameModeMap> GameModeMapCfgs;
	UPROPERTY()
	private TArray<FTableCfg_GameModeDifficulty> GameModeDifficultyCfgs;

	int32 MapCount = 0;

	/** 代理 */
	FRoomListEvent RoomListEvent;
	FRoomInfoEvent RoomCreateEvent;
	FRoomErrorCodeEvent RoomJoinEvent;
	FRoomErrorCodeEvent RoomLeaveEvent;
	FRoomErrorCodeEvent RoomStartEvent;
	FRoomMemberListEvent RoomMemberListEvent;
	FNotifyRoomStartEvent NotifyRoomStartEvent;
	FRoomErrorCodeEvent RoomReadyEvent;
	FRoomInfoEvent ModifyRoomEvent;
	FNotifyModifyRoomEvent NotifyModifyRoomEvent;
	FNotifyQueryPlayModeCfgMsgEvent NotifyQueryPlayModeCfgMsgEvent;

    const int32 MaxRoomNameCount = GlobalCfgUtil::GlobalConfigSystemParam.MaxSelfBuiltHouseNameLength;

	FString DebugTestDsMapPath = FString();

	UFUNCTION(BlueprintOverride)
	void OnPostInit()
	{
		UDTAccessSystem DTMgr = UDTAccessSystem::Get();
		if(!IsValid(DTMgr))
		{
			Log("UNeonRoomMgrSubSystem::OnPostInit DTMgr Is InValid");
			return;
		}

		// 加载PlayMode配置
		PlayModeCfgs.Empty();
		TArray<FName> GameModeRowNames = DTMgr.GetAllRowNames(n"PlayMode");
		for (auto& RowName : GameModeRowNames)
		{
			FTableCfg_PlayMode PlayModeCfg;
			DTMgr.FindRow(n"PlayMode", RowName, PlayModeCfg);
			PlayModeCfgs.Add(PlayModeCfg);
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

		// 加载GameModeDifficulty配置
		GameModeDifficultyCfgs.Empty();
		TArray<FName> GameModeDifficultyRowNames = DTMgr.GetAllRowNames(n"GameModeDifficulty");
		for (auto& RowName : GameModeDifficultyRowNames)
		{
			FTableCfg_GameModeDifficulty GameModeDifficultyCfg;
			DTMgr.FindRow(n"GameModeDifficulty", RowName, GameModeDifficultyCfg);
			GameModeDifficultyCfgs.Add(GameModeDifficultyCfg);
		}

		ModeIDToDifficultyDic.Empty();
		ModeIDToNameDic.Empty();
	}

	UFUNCTION(BlueprintOverride)
	private void OnPreDestroy()
	{
		CurrentRoomInfo = nullptr;
		RoomMemberList.Empty();
	}



	/** 检查房间名是否合法 */
	bool IsValidRoomName(const FString& InRoomName)
	{
		auto CharNum = NeonMisc::GetStrUtf8CharLen(InRoomName);
		return CharNum <= MaxRoomNameCount;
	}

	/** 获取地图字典 */
	TMap<int32, FText> GetModeIDToNameDic()
	{
		return ModeIDToNameDic;
	}

	/** 获取地图配置 */
	FTableCfg_GameModeMap GetMapCfgByMapID(const int32& InMapID)
	{
		for (auto& GameModeMapCfg : GameModeMapCfgs)
		{
			if (GameModeMapCfg.MapID == InMapID)
			{
				return GameModeMapCfg;
			}
		}
		return FTableCfg_GameModeMap();
	}

	/** 获取地图名字 */
	FText GetMapNameByMapID(const int32& InMapID)
	{
		return GetMapCfgByMapID(InMapID).MapName;
	}

	/** 获取地图模式 */
	FTableCfg_PlayMode GetPlayModeCfgByModeID(const int32& InModeID)
	{
		for (auto& PlayModeCfg : PlayModeCfgs)
		{
			if (PlayModeCfg.ModeID == InModeID)
			{
				return PlayModeCfg;
			}
		}
		return FTableCfg_PlayMode();
	}

	/** 获取地图模式关联的地图ID */
	TArray<int32> GetPlayModeRelatedMapIds(const int32& InModeID)
	{
		FServerSendedPlayModeCfg ServerSendedPlayModeCfg = GetServerSendedPlayModeCfg(InModeID);
		return ServerSendedPlayModeCfg.RelatedMapId;
	}

	/** 获取地图关联的地图难度配置*/
	TArray<FTableCfg_GameModeDifficulty> GetMapRelatedDifficultyCfgs(const int32& InMapID)
	{
		TArray<FTableCfg_GameModeDifficulty> Cfgs;

		TArray<int32> RelatedDifficultIDs = GetMapCfgByMapID(InMapID).RelatedDifficultIDs;
		if (!RelatedDifficultIDs.IsEmpty())
		{
			for (int32& DifficultID : RelatedDifficultIDs)
			{
				for (auto& GameModeDifficultyCfg : GameModeDifficultyCfgs)
				{
					if (GameModeDifficultyCfg.ID == DifficultID)
					{
						Cfgs.Add(GameModeDifficultyCfg);
					}
				}
			}
		}

		return Cfgs;
	}

	int32 GetMapIndexByMapId(const int32& InMapID)
	{
		for (int32 Index = 0; Index < GameModeMapCfgs.Num(); Index++)
		{
			if (GameModeMapCfgs[Index].MapID == InMapID)
			{
				return Index;
			}
		}

		return -1;
	}

	int32 GetDefaultSelectedModeID()
	{
		if (PlayModeCfgs.IsEmpty())
			return 0;

		int32 MaxPriorityModeIndex = 0;
		int32 MaxPriority = -1;
		for (int32 i = 0; i < PlayModeCfgs.Num(); i++)
		{
			if (PlayModeCfgs[i].SelectionPriority >= MaxPriority)
			{
				MaxPriority = PlayModeCfgs[i].SelectionPriority;
				MaxPriorityModeIndex = i;
			}
		}

		return PlayModeCfgs[MaxPriorityModeIndex].ModeID;
	}

	FServerSendedPlayModeCfg GetServerSendedPlayModeCfg(const int32& InModeID)
	{
		if (!ServerSendedPlayModeCfgs.IsEmpty())
		{
			for (auto& PlayModeCfg : ServerSendedPlayModeCfgs)
			{
				if (PlayModeCfg.ModeID == InModeID)
				{
					return PlayModeCfg;
				}
			}
		}
		return FServerSendedPlayModeCfg();
	}

	TArray<FTableCfg_PlayMode> GetPlayModeCfgs()
	{
		return PlayModeCfgs;
	}

	/** 获取地图数组 */
	TArray<FText> GetMapArr()
	{
		TArray<FText> MapNames;
		ModeIDToNameDic.GetValues(MapNames);
		return MapNames;
	}
	
	
	/** 获取难度配置 */
	FTableCfg_GameModeDifficulty GetTableCfg_GameModeDifficulty(const int32& InDiffID)
	{
		for (auto& GameModeDifficultyCfg : GameModeDifficultyCfgs)
		{
			if (GameModeDifficultyCfg.ID == InDiffID)
			{
				return GameModeDifficultyCfg;
			}
		}
		
		return FTableCfg_GameModeDifficulty();
	}


	/** 获取难度文本 */
	FText GetDiffNameBy(const int32& InDiffID)
	{
		return CommonUtils::GetDifficulteDescTextByID(InDiffID);
	}

	//获取某地图某难度的门票价格
	int GetMapTicketValue(const int32& ModeID)
	{
		return GetTableCfg_GameModeDifficulty(ModeID).TicketValue;
	}

	//获取当前模式和难度下的复活次数
	int32 GetResurrectCount(const int32& InDiffID)
	{
		return GetTableCfg_GameModeDifficulty(InDiffID).FreeResurrectCount;
	}

	/** 本地玩家是不是房间的房主 */
	bool IsRoomOwner(URoomInfoObject InRoomInfo)
	{
		if(!IsValid(InRoomInfo))
			return false;
		
		int64 OwnerPlayerId = InRoomInfo.GetOwnerPlayerId();
		auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
		int64 LocalPlayerId = LoginSys.GetPlayerUUID();
		return OwnerPlayerId == LocalPlayerId;
	}

	//玩家是不是在自建房内
	bool IsPlayerInRoom() const
	{
		if(IsValid(CurrentRoomInfo.Get()))
		{
			int CurRoomMemberNum = CurrentRoomInfo.Get().GetCurMembers();
			return CurRoomMemberNum > 0;
		}
		return false;
	}

	int32 GetMapRelatedDifficultyID(const int32 InMapID)
	{
		TArray<FTableCfg_GameModeDifficulty> Cfgs = GetMapRelatedDifficultyCfgs(InMapID);
		if(Cfgs.IsEmpty()) return -1;
		return Cfgs[0].ID;
	}

	/** 玩家是不是房间的房主 */
	bool IsRoomOwnerMember(URoomInfoObject InRoomInfo, URoomMemberInfoObject InMemberInfo)
	{
		if(!IsValid(InMemberInfo) || !IsValid(InRoomInfo))
			return false;
		
		int64 OwnerPlayerId = InRoomInfo.GetOwnerPlayerId();
		int64 MemberPlayerId = InMemberInfo.MutableRoleInfo().GetPlayerUUID();
		return OwnerPlayerId == MemberPlayerId;
	}

	/** 房间是否能开局 */
	ERoomStatus IsRoomCanStart(URoomInfoObject InRoomInfo)
	{
		UNeonEquipmentSubsystem EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
        if (!IsValid(EquipMgr))
        {
            Error("RoomMgr::IsRoomCanStart() EquipMgr is null");
            return ERoomStatus::None;
        }

        UNeonCombatPrePackSubsystem PrePackMgr = UNeonClientSysMgr::Get().NeonCombatPrePackSys;
        if(!IsValid(PrePackMgr))
        {
            Error("RoomMgr::IsRoomCanStart() PrePackMgr is null");
            return ERoomStatus::None;
        }

		if(!IsValid(CurrentRoomInfo.Get()))
		{
			Error("RoomMgr::IsRoomCanStart(), CurrentRoomInfo is invalid!!!");
            return ERoomStatus::None;
		}

		//本地玩家是否满足当前难度的准入价值
		if(!IsEnoughMoneyByCurrentRoom(InRoomInfo))
			return ERoomStatus::NotMoneyEnough;

		//本地玩家装备够不够
		if(!EquipMgr.HasEquipmentEnough() || !PrePackMgr.HasEquipmentEnough())
			return ERoomStatus::NotEquipmentEnough;

		//是否所有玩家都准备（针对房主）
		for(URoomMemberInfoObject MemberInfo : RoomMemberList)
		{
			if(HasPlayer(MemberInfo) && IsRoomOwner(InRoomInfo) && MemberInfo.MutableRoleInfo().GetPlayerUUID() != 0 && MemberInfo.GetReadyStatus() != 2)
				return ERoomStatus::NotAllReady;
		}
		return ERoomStatus::CanStart;
	}

	/** 本地玩家是否满足某房间的准入价值 */
	bool IsEnoughMoneyByCurrentRoom(URoomInfoObject InRoomInfo)
	{
		if(!IsValid(InRoomInfo))
			return false;
		int32 MapID = InRoomInfo.GetMapId();
		TArray<FTableCfg_GameModeDifficulty> TargetGameModeDifficultyCfgs = GetMapRelatedDifficultyCfgs(MapID);
		int32 DifficultID = InRoomInfo.GetDifficulty();
		int32 ModeID = TargetGameModeDifficultyCfgs[DifficultID-1].ID;
		if(!IsEnoughMoneyBy(ModeID, DifficultID))
			return false;
		Log(f"[RoomMgr] IsEnoughMoneyByCurrentRoom------ MapID={MapID}, DifficultID={DifficultID}, ModeID={ModeID}");
		return true;
	}

	/** 本地玩家是否满足某地图某难度的准入价值 */
	bool IsEnoughMoneyBy(const int32 InModeID, const int32 InDiffID)
	{
		FTableCfg_GameModeDifficulty MapDiff = GetTableCfg_GameModeDifficulty(InModeID);
		Log(f"[RoomMgr] IsEnoughMoneyBy------ TicketValue={MapDiff.TicketValue}");
		if(ClientGameUitls::GetMoneyCount(EMoneyType::Common) < MapDiff.TicketValue)    
		{
			return false;
		}

		return true;
	}

	/** 房间成员是否本地玩家 */
	bool IsLocalPlayerMember(URoomMemberInfoObject InMemberInfo)
	{
		if(!HasPlayer(InMemberInfo))
			return false;

		UAccountRoleInfoObject AccountRoleInfo = InMemberInfo.MutableRoleInfo();
		int64 MemberPlayerId = AccountRoleInfo.GetPlayerUUID();
		auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
		int64 LocalPlayerId = LoginSys.GetPlayerUUID();
		return MemberPlayerId == LocalPlayerId;
	}

	/** 是否有玩家 */
	bool HasPlayer(URoomMemberInfoObject InMemberInfo)
    {
        return IsValid(InMemberInfo);
    }

	bool HasPlayerBy(int32 InIndex)
    {
        return HasPlayer(RoomMemberList[InIndex]);
    }

	/** 刷新房间成员列表 本地玩家在最后，空位用nullptr填充 */
	void RefreshRoomMemberList(UBaseProtobufMsgObject InMsgObj, int32 Flag)
	{
		TArray<URoomMemberInfoObject> TempList;
		if(Flag == 1)
		{
			US2CNotifyRoomMemberMsgObject MsgObj = Cast<US2CNotifyRoomMemberMsgObject>(InMsgObj);
			int32 Len = MsgObj.SizeRoomMemberInfoList();
			for(int32 i = 0; i < Len; i++)
			{
				URoomMemberInfoObject MemberInfoObj = URoomMemberInfoObject::CreateFrom(MsgObj.GetRoomMemberInfoList(i), this);
				TempList.Add(MemberInfoObj);
			}
		}
		else if(Flag == 2)
		{
			US2CQueryRoomMemberMsgObject MsgObj = Cast<US2CQueryRoomMemberMsgObject>(InMsgObj);
			int32 Len = MsgObj.SizeRoomMemberInfoList();
			for(int32 i = 0; i < Len; i++)
			{
				URoomMemberInfoObject MemberInfoObj = URoomMemberInfoObject::CreateFrom(MsgObj.GetRoomMemberInfoList(i), this);
				TempList.Add(MemberInfoObj);
			}
		}

		RoomMemberList.Empty();
		int32 Len = TempList.Num();
		URoomMemberInfoObject LocalMemberInfo = TempList[0];
		for(int32 i = 0; i < Len; i++)
		{
			URoomMemberInfoObject MemberInfo = TempList[i];
			if(IsLocalPlayerMember(MemberInfo))
			{
				LocalMemberInfo = MemberInfo;
				continue;
			}
			RoomMemberList.Add(MemberInfo);

			int64 PlayerUUID = MemberInfo.MutableRoleInfo().GetPlayerUUID();
			FString PlayerName = MemberInfo.MutableRoleInfo().GetPlayerName();
			int32 ReadyStatus = MemberInfo.GetReadyStatus();
		}

		while(RoomMemberList.Num() < 3)
		{
			RoomMemberList.Add(nullptr);
		}

		RoomMemberList.Add(LocalMemberInfo); // 自己永远放在最后。
	}

	// 查询当前房间内有几个玩家。
	int32 GetCurRoomValidMemberCount()
	{
		int Count = 0;
		for(auto& MemberInfo : RoomMemberList)
		{
			if(IsValid(MemberInfo.Get()) && MemberInfo.Get().MutableRoleInfo().GetPlayerUUID() != 0)
			{
				Count++;
			}
		}
		return Count;
	}

	/**获取当前门票花费 */
	int32 GetCurRoomTicketCost()
	{
		if(!IsValid(CurrentRoomInfo.Get()))
			return 0;
		int32 CurMapId = CurrentRoomInfo.Get().GetMapId();
		int32 CurDifficulty = CurrentRoomInfo.Get().GetDifficulty();
		int32 MapPlayCfgID = MapPlayUtils::GetMapPlayCfgID(CurMapId, CurDifficulty);
		int32 TicketCost = GetMapTicketValue(MapPlayCfgID);
		Log(f"UNeonRoomMgrSubSystem GetCurRoomTicketCost PlayCfgId:{MapPlayCfgID} TicketCost:{TicketCost}");
		return TicketCost;
	}

	/**通过获取当前免费复活次数 */
	int32 GetCurFreeResurrectCount()
	{
		if(!IsValid(CurrentRoomInfo.Get()))
			return 0;
		int32 CurMapId = CurrentRoomInfo.Get().GetMapId();
		int32 CurDifficulty = CurrentRoomInfo.Get().GetDifficulty();
		int32 MapPlayCfgID = MapPlayUtils::GetMapPlayCfgID(CurMapId, CurDifficulty);
		int32 FreeResurrectCount = GetResurrectCount(MapPlayCfgID);
		Log(f"UNeonRoomMgrSubSystem GetCurFreeResurrectCount PlayCfgId:{MapPlayCfgID} FreeResurrectCount:{FreeResurrectCount}");
		return FreeResurrectCount;
	}

	/** 根据槽ID获取成员槽物品信息 */
	FSlotItemInfo GetSlotInfoBySlotID(URoomMemberInfoObject InRoomMemberInfo, int32 InSlotID)
    {
		FSlotItemInfo Res = FSlotItemInfo();
        if(!HasPlayer(InRoomMemberInfo))
            return Res;

        int32 Len = InRoomMemberInfo.SizeSlotItemList();
		bool bHasItem = false;
        for(int32 i = 0; i < Len; i++)
        {
            USlotItemInfoObject SlotItemInfo = InRoomMemberInfo.GetSlotItemList(i);
            if(SlotItemInfo.GetSlotType() == InSlotID)
            {
				bHasItem = true;
				Res.SlotID = SlotItemInfo.GetSlotType();
				Res.ItemID = SlotItemInfo.GetCfgID();
				Res.Count += SlotItemInfo.GetCount();
			}
        }

		if(bHasItem)
		{
			return Res;
		}

		//子弹放背包列表
		Len = InRoomMemberInfo.SizeBagItemList();
        for(int32 i = 0; i < Len; i++)
        {
            UInventoryItemInfoObject BagItemInfo = InRoomMemberInfo.GetBagItemList(i);
			if(!IsValid(BagItemInfo))
				continue;

			int32 SlotID = UNeonClientSysMgr::Get().NeonEquipmentSys.GetSlotIDByItemID(BagItemInfo.GetItemCfgID());
			if(SlotID == InSlotID)
			{
				Res.SlotID = SlotID;
				Res.ItemID = BagItemInfo.GetItemCfgID();
				Res.Count += BagItemInfo.GetItemNum();
			}
        }
		
        return Res;
    }

//#region REGION Proto
	/*********************协议********************/
	UFUNCTION()
	void RequestC2SQueryRoomListMsg(UC2SQueryRoomListMsgObject InMsgObj = nullptr)
	{
		UC2SQueryRoomListMsgObject MsgObj = nullptr;
		if(IsValid(InMsgObj))
			MsgObj = InMsgObj;
		else
			MsgObj = Cast<UC2SQueryRoomListMsgObject>(NewObject(this, UC2SQueryRoomListMsgObject));

		if(IsValid(MsgObj))
		{
			FNeonGameVersionInfo GameVersionInfo = Neon::GetGameVersionInfo();
			if(GameVersionInfo.IsDataValid)
			{
				MsgObj.SetDSVersionFlag(GameVersionInfo.PipelineBuildNum);
				MsgObj.SetBuildType(GameVersionInfo.BuildType);
			}
			else
			{
				MsgObj.SetDSVersionFlag("");
				MsgObj.SetBuildType("");
				Log(f"[Room] UCreateRoomDialog::RequestC2SQueryRoomListMsg GameVersionInfo Is InValid");
			}

			ClientGameUitls::SendPbMesgToGameServer(MsgObj);
		}
		else
		{
			Error(f"[Room] UCreateRoomDialog::RequestC2SQueryRoomListMsg InMsgObj Is InValid");
		}
	}
	UFUNCTION()
	void RequestC2SCreateRoomMsg(int32 DiffIndex, int32 DiffID, FString WarMapName, FString WarName, FString Password, int32 SelectModeID)
	{
		//1.收集信息
        FString Difficulty = GetDiffNameBy(DiffID).ToString();
        FString LocalIP = Neon::GetLocalIP();
        FString _WarName = WarName.IsEmpty() ? Text::Conv_TextToString(NeonL10N::GetCodeText("Room_DefaultName")) : WarName;
        if(WarMapName.IsEmpty() || _WarName.IsEmpty() || LocalIP.IsEmpty() || DiffID <= 0)
        {
            Error(f"[Room] UCreateRoomDialog::OnCreateBtnClick CreateFail Difficulty={Difficulty} WarMapName={WarMapName} WarName={_WarName} LocalIP={LocalIP} DiffIndex={DiffIndex} DiffID={DiffID}");
            return;
        }
        int32 Port = 7770 + DiffID; //RoomMgr.GetDifficultyEnumValue(SelectModeID, DiffID);

        //2.写入包
        UC2SCreateRoomMsgObject Data = Cast<UC2SCreateRoomMsgObject>(NewObject(this, UC2SCreateRoomMsgObject));
		//	房间信息
        Data.SetDifficulty(DiffID);
        Data.SetMapId(SelectModeID);
        Data.SetRoomName(_WarName);
        Data.SetPassword(Password);
        //	本地拉起DS时，IP端口信息(临时测试方案)
        bool bIsLocalDS = UGMMgr::Get().GetGMState_Bool(EFuncEnum::GMMgr_LocalDS); // 客户端包体也想拉起本地ds。
        bool bIsEditor = !NeonMisc::IsPackagedEnv();
		bool bIsLocalTestEnv = bIsEditor || bIsLocalDS;
		// 注意：如果此处填了ip及port，那么game server将不会执行拉起ds的逻辑
		// 注意：如果此处填了ip及port，那么game server将不会执行拉起ds的逻辑
		// 注意：如果此处填了ip及port，那么game server将不会执行拉起ds的逻辑
        Data.SetSpecifyDSIP(bIsLocalTestEnv ? LocalIP : "");  
        Data.SetSpecifyDSPort(bIsLocalTestEnv ? Port : 0); 

		//	日志信息
		FString Info = Neon::GetLocalIP() + ":" + Neon::GetClientLogFullPath();
		Data.SetClientLogFullPath(Info);
		UE_LOG(n"LogNeonLogPath", ELogVerbosity::Log, "ClientLog: " + Info);
		//	版本信息
        FNeonGameVersionInfo GameVersionInfo = Neon::GetGameVersionInfo();
        if(GameVersionInfo.IsDataValid)
        {
            Data.SetBranch(GameVersionInfo.GameBranch);
            Data.SetDSVersionFlag(GameVersionInfo.PipelineBuildNum);
            Data.SetBuildType(GameVersionInfo.BuildType);
        }
        else
        {
            Data.SetDSVersionFlag("");
            Data.SetBuildType("");
            Data.SetBranch("");
            Error(f"[Room] UCreateRoomDialog::OnCreateBtnClick GameVersionInfo Is InValid");
        }

		//3.发送请求
		ClientGameUitls::SendPbMesgToGameServer(Data);
	}
	UFUNCTION()
	void RequestC2SJoinRoomMsg(UC2SJoinRoomMsgObject InMsgObj)
	{
		ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
	}
	UFUNCTION()
	void RequestC2SLeaveRoomMsg(UC2SLeaveRoomMsgObject InMsgObj)
	{
		ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
	}
	UFUNCTION()
	void RequestC2SRoomReadyMsg(UC2SRoomReadyMsgObject InMsgObj)
	{
		ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
	}

	void RequestC2SRoomStartMsg(UC2SRoomStartMsgObject InMsgObj)
	{
		if(_IsLocalTestEnv())
		{
			if(!DebugTestDsMapPath.IsEmpty())
			{
				InMsgObj.SetCustomMap(DebugTestDsMapPath); // 利用服务器纪录并同步gm指令设置的目标地图的路径。

				auto TargetMapID = CurrentRoomInfo.Get().GetMapId();
				auto MapName = DTConfigUtil::GetMapCfgDataByMapID(TargetMapID).MapName;
				Warning(f"UNeonRoomMgrSubSystem::RequestC2SRoomStartMsg. 测试条件下，房主使用gm命令指定了的局内的目标地图（Path:{DebugTestDsMapPath}），ui上选择的地图（MapID:{TargetMapID}, Name:{MapName})将不会生效!");
			}
		}
		ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
	}
	UFUNCTION()
	void RequestC2SModifueRoomMsg(UC2SModifueRoomMsgObject InMsgObj)
	{
		ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
	}
	UFUNCTION()
	void RequestC2SOpenGameMidwayMsg(UC2SOpenGameMidwayMsgObject InMsgObj)
	{
		ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
	}
	UFUNCTION()
	void RequestC2SQueryRoomMemberMsg(UC2SQueryRoomMemberMsgObject InMsgObj)
	{
		ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
	}
	UFUNCTION()
	void RequestC2SQueryPlayModeCfgMsg(UC2SQueryPlayModeCfgMsgObject InMsgObj)
	{
		ClientGameUitls::SendPbMesgToGameServer(InMsgObj);
	}
	UFUNCTION()
	void OnReceiveS2CQueryPlayModeCfgMsgResponse(US2CQueryPlayModeCfgMsgObject InMsgObj)
	{
		if (InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
			return;
		}
		// 模式数据收到后只需要设置一次
		if (ServerSendedPlayModeCfgs.IsEmpty())
		{
			int32 PlayModeCfgLen = InMsgObj.SizePlayModeCfgList();
			for (int32 i = 0; i < PlayModeCfgLen; i++)
			{
				FServerSendedPlayModeCfg PlayModeCfg;
				UPlayModeCfgObject PlayModeCfgObject = InMsgObj.GetPlayModeCfgList(i);
				PlayModeCfg.ModeID = PlayModeCfgObject.GetModeID();
				int32 RelatedMapLen = PlayModeCfgObject.SizeRelatedMapId();
				for (int32 j = 0; j < RelatedMapLen; j++)
				{
					int32 RelatedMapId = PlayModeCfgObject.GetRelatedMapId(j);
					PlayModeCfg.RelatedMapId.Add(RelatedMapId);
				}
				PlayModeCfg.SelectMode = PlayModeCfgObject.GetSelectMode();
				PlayModeCfg.IsShow = PlayModeCfgObject.GetIsShow();

				ServerSendedPlayModeCfgs.Add(PlayModeCfg);
			}
			NotifyQueryPlayModeCfgMsgEvent.Broadcast();
		}
		else
		{
			NotifyQueryPlayModeCfgMsgEvent.Broadcast();
		}
	}

	UFUNCTION()
	void OnReceiveS2CQueryRoomListMsgResponse(US2CQueryRoomListMsgObject InMsgObj)
	{
		if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
			return;
		}

		TArray<URoomInfoObject> RoomInfoListNew = TArray<URoomInfoObject>();
		int32 Len = InMsgObj.SizeRoomInfoList();
		for(int32 i = 0; i < Len; i++)
		{
			URoomInfoObject RoomInfoObject = InMsgObj.GetRoomInfoList(i);
			RoomInfoListNew.Add(RoomInfoObject);
		}
		int32 ErrorCode = InMsgObj.GetErrorCode();
		RoomListEvent.Broadcast(ErrorCode, RoomInfoListNew);

		CurrentRoomInfo = URoomInfoObject::CreateFrom(InMsgObj.MutableLocatedRoomInfo(), this); // 获得历史房间信息，可能为null。

		if(InMsgObj.GetMissLastRoom() == 1) //0: 不用起作用；1：上个对局是否 因掉线而错过结算或被踢出
		{
			FMsgBoxData MsgBoxData;
			MsgBoxData.MsgStr = NeonL10N::GetCodeText("Common_MatchEndNotBack");
			MsgBoxData.ListenerObject = this;
			MsgBoxData.Btn1Fuc = n"CancelBackMatch";
			MsgBoxData.Btn1Str = NeonL10N::GetCodeText("Common_BackToLobby");
			MsgBoxData.BtnNum = 1;
			MsgBoxData.bUseBlur = true;
			BagUtil::ShowMsgBox(MsgBoxData);
		}
		else if (IsValid(CurrentRoomInfo.Get()) && CurrentRoomInfo.Get().GetRoomId() != 0) //如果有未结束对局，则让玩家选择是否回到先前的对局。
		{
			FMsgBoxData MsgBoxData;
			MsgBoxData.MsgStr = NeonL10N::GetCodeText("Common_WhetherBackToMatch");
			MsgBoxData.ListenerObject = this;
			MsgBoxData.Btn1Fuc = n"ConfirmBackMatch";
			MsgBoxData.Btn2Fuc = n"CancelBackMatch";
			MsgBoxData.Btn1Str = NeonL10N::GetCodeText("Common_BackToMatch");
			MsgBoxData.Btn2Str = NeonL10N::GetCodeText("Common_BackToLobby");
			MsgBoxData.bUseBlur = true;
			BagUtil::ShowMsgBox(MsgBoxData);
		}
	}

	UFUNCTION()
	private void ConfirmBackMatch()
	{
		UC2SPreRoomSelectMsgObject MsgObj = Cast<UC2SPreRoomSelectMsgObject>(NewObject(this, UC2SPreRoomSelectMsgObject));
		MsgObj.SetSelect(1); // 请求重进游戏
		ClientGameUitls::SendPbMesgToGameServer(MsgObj);
	}

	UFUNCTION()
	private void CancelBackMatch()
	{
		UC2SPreRoomSelectMsgObject MsgObj = Cast<UC2SPreRoomSelectMsgObject>(NewObject(this, UC2SPreRoomSelectMsgObject));
		MsgObj.SetSelect(2); // 放弃重进游戏。
		ClientGameUitls::SendPbMesgToGameServer(MsgObj);
	}

	private bool _IsLocalTestEnv() const
	{
		bool bIsLocalDS = UGMMgr::Get().GetGMState_Bool(EFuncEnum::GMMgr_LocalDS);
        bool bIsEditor = !NeonMisc::IsPackagedEnv();
		bool bIsLocalTestEnv = bIsEditor || bIsLocalDS;
		return bIsLocalTestEnv;
	}

	UFUNCTION()
	void OnReceiveS2CPreRoomSelectMsgResponse(US2CPreRoomSelectMsgObject InMsgObj)
	{
		if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
			return;
		}

		if(!IsValid(CurrentRoomInfo.Get()))
		{
			Error("UNeonRoomMgrSubSystem::OnReceiveS2CPreRoomSelectMsgResponse， 异常：请求重进游戏时，CurrentRoomInfo Is Null");
			return;
		}

		int32 Select = InMsgObj.GetSelect();
		int64 ReOpenRoomID = CurrentRoomInfo.Get().GetRoomId();
		if(Select == 1 && ReOpenRoomID != 0)
		{
			Log(f"UNeonRoomMgrSubSystem::OnReceiveS2CPreRoomSelectMsgResponse ReConnectToDs, RoomID:{ReOpenRoomID}");
			_ReConnectToDs();
		}
		else
		{
			// 玩家放弃了重进对局，服务器回包，客户端暂时不需要做任何操作。
			Log(f"UNeonRoomMgrSubSystem::OnReceiveS2CPreRoomSelectMsgResponse InMsgObj.Select:{Select}, CurRoomID:{ReOpenRoomID}");
		}
	}

	private void _ReConnectToDs()
	{
		ViewUtil::ShowWnd(GameMainWndName::FakeLoadingScreen);

		auto TargetMapPath = CurrentRoomInfo.Get().GetMapName();
		auto GMSpecifiedMapPath = CurrentRoomInfo.Get().GetCustomMap();
		if(!GMSpecifiedMapPath.IsEmpty())
		{
			Warning(f"UNeonRoomMgrSubSystem::_ReConnectToDs. 当前将以gm命令指定的地图（Path:{GMSpecifiedMapPath}）加入ds，无视ui上选择的地图（MapPath:{TargetMapPath}})!");
			_ConnectToDs(GMSpecifiedMapPath);
			return;
		}

		auto MapCfgData = DTConfigUtil::GetMapCfgDataByMapID(CurrentRoomInfo.Get().GetMapId());
		if(MapCfgData.MapType == EMapType::PCG) // pcg地图
		{
			auto PCGMapDownloadUrl = CurrentRoomInfo.Get().GetDownloadLink();
			check(!PCGMapDownloadUrl.IsEmpty());
			UNeonClientSysMgr::Get().PcgMapDataMgr.RequestDownloadPCGMap(PCGMapDownloadUrl, FOnPcgMapPakFileDownloadAndMountEvent(this, n"_OnUpdatePcgMapDownloadStatusToReconnect"));
		}
		else // 普通地图
		{
			_ConnectToDs(TargetMapPath);
		}
	}

	UFUNCTION()
	private void _OnUpdatePcgMapDownloadStatusToReconnect(FString DownloadUrl, EPcgMapPakFileDownloadState eCurState)
	{
		if(bIsDestroyed) return;

		if(IsValid(CurrentRoomInfo.Get()))
		{
			if(CurrentRoomInfo.Get().GetDownloadLink() != DownloadUrl)
			{
				Error(f"异常：Pcg地图下载链接和当前缓存的下载链接不一致!");
				return;
			}
			Log(f"_OnUpdatePcgMapDownloadStatusToReconnect, DownloadUrl:{DownloadUrl}, State:{eCurState}");

			// 暂时不发包：不向服务器发包更新进度。房间已经开启了，再向房间同步进度（和首次开局流程一致）会引发更多的问题。
			// 暂时不发包：不向服务器发包更新进度。房间已经开启了，再向房间同步进度（和首次开局流程一致）会引发更多的问题。
			// 暂时不发包：不向服务器发包更新进度。房间已经开启了，再向房间同步进度（和首次开局流程一致）会引发更多的问题。
			// auto PcgMapProgressMsg = NewObject(this, UCSReportPcgStepReqObject);
			// PcgMapProgressMsg.SetStep(int(eCurState));
			// // PckMapDownloadProgressMsg.SetProgress(0); // 此字段暂时未使用。
			// ClientGameUitls::SendPbMesgToGameServer(PcgMapProgressMsg);

			if(eCurState == EPcgMapPakFileDownloadState::eMountSucc)
			{
				auto TargetMapPath = CurrentRoomInfo.Get().GetMapName();
				Log(f"_OnUpdatePcgMapDownloadStatusToReconnect, pcg地图:{TargetMapPath}下载且挂载完成，将直接启动链接ds的流程!!!");
				// 不需要考虑本地拉起ds，直接链接ds即可，重连时ds还在！！!
				_ConnectToDs(TargetMapPath);
			}
			else if(eCurState == EPcgMapPakFileDownloadState::eDownloadFailed)
			{
				Error(f"_OnUpdatePcgMapDownloadStatus，异常：Pcg地图(url:{DownloadUrl})下载失败，将无法进入此pcg地图中!");
				FMsgBoxData ConfirmDisconect;
				ConfirmDisconect.BtnNum = 1;
				ConfirmDisconect.ListenerObject = this;
				ConfirmDisconect.Btn1Fuc = n"_ReturnToLobby";
				ConfirmDisconect.OnlyOneType = "DisconnectToDedicatedServer";
				ConfirmDisconect.bUseBlur = true;
				ConfirmDisconect.MsgStr = NeonL10N::GetCodeText("Mesg_FailedToDownloadAndMountPcgMapPak");
				BagUtil::ShowMsgBox(ConfirmDisconect);
			}
			else if(eCurState == EPcgMapPakFileDownloadState::eMountFailed)
			{
				Error(f"_OnUpdatePcgMapDownloadStatus，异常：Pcg地图(url:{DownloadUrl})下载后的pak文件挂载失败，将无法进入此pcg地图中!");
				FMsgBoxData ConfirmDisconect;
				ConfirmDisconect.BtnNum = 1;
				ConfirmDisconect.ListenerObject = this;
				ConfirmDisconect.Btn1Fuc = n"_ReturnToLobby";
				ConfirmDisconect.OnlyOneType = "DisconnectToDedicatedServer";
				ConfirmDisconect.bUseBlur = true;
				ConfirmDisconect.MsgStr = NeonL10N::GetCodeText("Mesg_FailedToDownloadAndMountPcgMapPak");
				BagUtil::ShowMsgBox(ConfirmDisconect);
			}
		}

	}

	void OnReceiveS2CCreateRoomMsgResponse(US2CCreateRoomMsgObject InMsgObj)
	{
		int32 ErrCode = InMsgObj.GetErrorCode();
		if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
			return;
		}
		CurrentRoomInfo = URoomInfoObject::CreateFrom(InMsgObj.MutableRoomInfo(), this);
		int32 ErrorCode = InMsgObj.GetErrorCode();
		FString RoomLogFullPath = InMsgObj.GetRoomLogFullPath();
		UE_LOG(n"LogNeonLogPath", ELogVerbosity::Log, "ClientLog_Room: " + RoomLogFullPath);
		RoomCreateEvent.Broadcast(ErrorCode, CurrentRoomInfo);
	}

	void OnReceiveS2CJoinRoomMsgResponse(US2CJoinRoomMsgObject InMsgObj)
	{
		if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
			return;
		}

		int32 ErrorCode = InMsgObj.GetErrorCode();
		RoomJoinEvent.Broadcast(ErrorCode);
	}

	void OnReceiveS2CLeaveRoomMsgResponse(US2CLeaveRoomMsgObject InMsgObj)
	{
		if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
			return;
		}

		// 清理缓存信息
		CurrentRoomInfo = nullptr;
		RoomMemberList.Empty();
		
		int32 ErrorCode = InMsgObj.GetErrorCode();
		RoomLeaveEvent.Broadcast(ErrorCode);
	}

	void OnReceiveS2CNotifyRoomMemberMsgResponse(US2CNotifyRoomMemberMsgObject InMsgObj)
	{
		RefreshRoomMemberList(InMsgObj, 1);
		TArray<URoomMemberInfoObject> RoomMemberListNew = TArray<URoomMemberInfoObject>();
		for(int32 i = 0; i < RoomMemberList.Num(); i++)
		{
			URoomMemberInfoObject RoomMemberInfoObject = RoomMemberList[i];
			
			if(IsValid(RoomMemberInfoObject))
			{	
				UAccountRoleInfoObject RoleInfoObj = RoomMemberInfoObject.MutableRoleInfo();
				FString Name = RoleInfoObj.GetPlayerName();
				Log(f"RoomMemberInfoObject : {Name}");
			}
			else
			{
				Log(f"房间成员:[{i+1}/{RoomMemberList.Num()}]为空，此位置上没有玩家!!");
			}
			RoomMemberListNew.Add(RoomMemberInfoObject);
		}
		RoomMemberListEvent.Broadcast(InMsgObj.GetRoomId(), RoomMemberListNew);
	}

	void OnReceiveS2CRoomReadyMsgResponse(US2CRoomReadyMsgObject InMsgObj)
	{
		if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
			return;
		}
		
		int32 ErrorCode = InMsgObj.GetErrorCode();
		RoomReadyEvent.Broadcast(ErrorCode);
	}

	void OnReceiveS2CRoomStartMsgResponse(US2CRoomStartMsgObject InMsgObj) // roomStart其实是一个广播消息。房间内的人都会收到消息，打开假Loading界面。
	{	
		RoomStartEvent.Broadcast(InMsgObj.GetErrorCode());
		
		if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
			return;
		}

		// 再次更新RoomInfo: PCG地图的话，则会从中解析得到下载的url.
		CurrentRoomInfo = URoomInfoObject::CreateFrom(InMsgObj.MutableLocatedRoomInfo(), this);
		check(IsValid(CurrentRoomInfo.Get()) && CurrentRoomInfo.Get().GetRoomId() > 0);
        
		//提前显示FakeLoadingScreen界面
		ViewUtil::ShowWnd(GameMainWndName::FakeLoadingScreen);

		//隐藏队伍界面
		ViewUtil::HideWnd(GameMainWndName::RoomTeam, true);

		// 如果是pcg地图，那么需要立即开启下载。
		auto TargetMapID = CurrentRoomInfo.Get().GetMapId();
		auto MapCfgData = DTConfigUtil::GetMapCfgDataByMapID(TargetMapID);
		check(MapCfgData.MapID > 0);

		bool bIsLocalTestEnv = _IsLocalTestEnv();
		auto GMSpecifiedMapPath = CurrentRoomInfo.Get().GetCustomMap(); // gm指令指定了地图。ps: 多人房间gm指定房间路径无效。
		bool IsPcgMap = MapCfgData.MapType == EMapType::PCG && GMSpecifiedMapPath.IsEmpty(); // 优先：gm指令的地图路径

		if(IsPcgMap)
		{
			auto PCGMapDownloadUrl = CurrentRoomInfo.Get().GetDownloadLink();
			check(!PCGMapDownloadUrl.IsEmpty());
			UNeonClientSysMgr::Get().PcgMapDataMgr.RequestDownloadPCGMap(PCGMapDownloadUrl, FOnPcgMapPakFileDownloadAndMountEvent(this, n"_OnUpdatePcgMapDownloadStatus"));
		}
		else if(bIsLocalTestEnv)
		{
			// 内部调试用：编辑器环境下，房主可以【本地】拉起ds。
			//房主才能拉起本地DS
			if(!IsRoomOwner(CurrentRoomInfo))
			{
				return; // 收包玩家不是房主，不需要执行本地拉起ds的流程。
			}

			_LaunchDsInLocalEnv("");
		}
	}

	UFUNCTION()
	private void _OnUpdatePcgMapDownloadStatus(FString DownloadUrl, EPcgMapPakFileDownloadState eCurState)
	{
		if(bIsDestroyed) return;
		FString CurPcgMapUrl = "";
		if(IsValid(CurrentRoomInfo.Get()))
		{
			if(CurrentRoomInfo.Get().GetDownloadLink() != DownloadUrl)
			{
				Error(f"异常：Pcg地图下载链接和当前缓存的下载链接不一致!");
				return;
			}
			Log(f"_OnUpdatePcgMapDownloadStatus, DownloadUrl:{DownloadUrl}, State:{eCurState}");

			// 发包：向服务器发包更新进度。
			auto PcgMapProgressMsg = NewObject(this, UCSReportPcgStepReqObject);
			PcgMapProgressMsg.SetStep(int(eCurState));
			// PckMapDownloadProgressMsg.SetProgress(0); // 此字段暂时未使用。
			ClientGameUitls::SendPbMesgToGameServer(PcgMapProgressMsg);

			if(eCurState == EPcgMapPakFileDownloadState::eMountSucc)
			{
				// 测试用: 本地环境下，房主可以拉起ds
				bool bIsLocalTestEnv = _IsLocalTestEnv();
				bool bIsRoomOwner = IsRoomOwner(CurrentRoomInfo);
				if(bIsLocalTestEnv && bIsRoomOwner)
				{
					auto PakFolderPath = UNeonClientSysMgr::Get().PcgMapDataMgr.GetCachedDownloadFolderPathByUrl(DownloadUrl);
					check(!PakFolderPath.IsEmpty());
					_LaunchDsInLocalEnv(PakFolderPath);
				}
			}
			else if(eCurState == EPcgMapPakFileDownloadState::eDownloadFailed)
			{
				Error(f"_OnUpdatePcgMapDownloadStatus，异常：Pcg地图(url:{DownloadUrl})下载失败，将无法进入此pcg地图中!");
				// 等待服务器解散房间，将人踢回大厅。
			}
			else if(eCurState == EPcgMapPakFileDownloadState::eMountFailed)
			{
				Error(f"_OnUpdatePcgMapDownloadStatus，异常：Pcg地图(url:{DownloadUrl})下载后的pak文件挂载失败，将无法进入此pcg地图中!");
				// 服务器收到此进度包后，会解散房间，将人踢回大厅。
			}
		}
	}

	// 测试环境下，在本地拉起ds进程。
	private void _LaunchDsInLocalEnv(FString PakFileFolderPath)
	{
		check(_IsLocalTestEnv());
		check(IsValid(CurrentRoomInfo.Get()) && CurrentRoomInfo.Get().GetRoomId() > 0);

		// 决定拉起的地图路径
		FString TargetMapPath = CurrentRoomInfo.Get().GetMapName();
		auto GMSpecifiedMapPath = CurrentRoomInfo.Get().GetCustomMap();
		if(!GMSpecifiedMapPath.IsEmpty()) // 优先:判定gm指令指定的地图。
		{
			Warning(f"UNeonRoomMgrSubSystem::_LaunchDsInLocalEnv. 当前将以gm命令指定的地图（Path:{GMSpecifiedMapPath}）拉起ds，无视ui上选择的地图（MapID:{CurrentRoomInfo.Get().GetMapId()}, MapPath:{CurrentRoomInfo.Get().GetMapName()})!");
			TargetMapPath = GMSpecifiedMapPath;
		}
		check(!TargetMapPath.IsEmpty());

		ULoginServerMgrSubSystem LSMgr = UNeonClientSysMgr::Get().NeonLoginServerSys;

		//1.当前GameServer IP端口
		FServiceData ConnectingServerData = LSMgr.GetConnectingServerData();
		FString GSIP = ConnectingServerData.Address;
		int32 GSPort = ConnectingServerData.Port;
		
		//新框架后端的DSA端口和旧框架不一样，这里做一个临时的兼容。后面要修改协议，做正式处理。
		//temp,暂时方案
		if (GSPort == 20031)
		{
			GSPort = 20101;
		}
		else if (GSPort == 21031)
		{
			GSPort = 21101;
		}
		else if (GSPort == 22031)
		{
			GSPort = 22101;
		}
		else if (GSPort == 23031)
		{
			GSPort = 23101;
		}
		//temp,暂时方案

		//2.本地 IP端口
		FString LocalIP = Neon::GetLocalIP();
		int32 DiffID = CurrentRoomInfo.Get().GetDifficulty();
		int32 Port = 7770 + DiffID;
		
		//3.DS启动命令行
		FString ExePath = "";
		FString Params = "";
		FString GameExeDir = FPaths::GetPath(FPlatformProcess::ExecutablePath());
		
		auto PakFileFolderPathParam = PakFileFolderPath.TrimStartAndEnd();
		PakFileFolderPathParam = PakFileFolderPathParam.IsEmpty() ? "null" : PakFileFolderPathParam;  // ds上解析不了空字符串参数，因此添加一个“null"作为空参数。
		bool bIsEditor = !NeonMisc::IsPackagedEnv();
		if(bIsEditor)
		{
			ExePath = FPaths::EngineDir() + "Binaries/Win64/UnrealEditor.exe";
			Params = "\"" + FPaths::ProjectDir() + "Neon.uproject\" " + TargetMapPath + " ";
			Params += "-skipcompile -server -PIEVIACONSOLE -LogCmds=\"\" -UNATTENDED -PakFolderPath=" + PakFileFolderPathParam + " ";
		}
		else
		{
			ExePath = FPaths::ConvertRelativePathToFull
			(
				FPaths::CombinePaths(
					GameExeDir, 
					bIsEditor ? "../../../../NeonGame/WindowsServer/NeonServer.exe " : "../../../../WindowsServer/NeonServer.exe ")
			);
			Params = TargetMapPath + " -PakFolderPath=" + PakFileFolderPathParam + " ";
		}

		Params += " -DSIP=" + LocalIP + " -port=" + Port + " -DSConnectMode=2 -DSAIp=" + GSIP + " -DSAPort=" + GSPort + " -log -Difficulty=" + DiffID + " ";

		// ExePath = FPaths::EngineDir() + "Binaries/Win64/UnrealEditor.exe";
		// Params = "\"" + FPaths::ProjectDir() + "Neon.uproject\" /NeonBaseGame/Maps/TestMaps/Alexi_TestMap/NewMap_test13"; 
		// Params += " -server " + "-port=" + Port + " -LogCmds=\"\" -UNATTENDED -log -Difficulty=" + (Port % 10);
		// Params += "-WarName=" + WarName + " -WarMapName=" + WarMapName + " -DifficultyText=" + Difficulty + " -MaxPlayerCount=4 -CreaterPlayerUID=" + PGUID;
		// Params += " -UserExperience=LyraUserFacingExperienceDefinition:" + ((ExperienceDefinitionCfg.Num() > SelectEDIndex) ? ExperienceDefinitionCfg[SelectEDIndex] : "DA_Test13");
		// Neon::LaunchDSBy(ExePath, Params);

		//4.拉起DS
		Neon::LaunchDSBy(ExePath, Params);
		Log(f"[Room] Client Run DS In Editor NeonServer.exe Path: {ExePath} Params: {Params}");

	}

	// ds进程被拉起且就绪后的回调
	void OnReceiveS2CNotifyRoomStartMsgResponse(US2CNotifyRoomStartMsgObject InMsgObj)
	{
		check(IsValid(CurrentRoomInfo.Get()) && CurrentRoomInfo.Get().GetRoomId() > 0);

		NotifyRoomStartEvent.Broadcast(CurrentRoomInfo.Get().GetDSIP(), CurrentRoomInfo.Get().GetDSPort());

		FString DSLogFullPath = InMsgObj.GetDsLogFullPath();
		UE_LOG(n"LogNeonLogPath", ELogVerbosity::Log, "DSLog: " + DSLogFullPath);
		NeonMonsterInfoReport::SetDSLogFullPath(DSLogFullPath);
		
		FString TargetMapPath = CurrentRoomInfo.Get().GetMapName();
		auto GMSpecifiedMapPath = CurrentRoomInfo.Get().GetCustomMap();
		if(!GMSpecifiedMapPath.IsEmpty())
		{
			Warning(f"UNeonRoomMgrSubSystem::OnReceiveS2CNotifyRoomStartMsgResponse. 测试条件下，当前将以gm命令指定的地图（Path:{GMSpecifiedMapPath}）加入ds，无视房间ui上选择的地图(Path:{TargetMapPath})!");
			TargetMapPath = GMSpecifiedMapPath;
		}

		_ConnectToDs(TargetMapPath);

	}

	//链接DS
	private void _ConnectToDs(const FString& TargetMapPath)
	{
		if(!IsValid(CurrentRoomInfo.Get()))
		{
			Error(f"_ConnectToDs(), 异常:向ds进行连接时，无法获取当前的房间信息，则无法加入ds!");
			return;
		}

		// begin: ZLF200001
		auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
		LoginSys.NotifySetUniqueNetId(LoginSys.GetPlayerUUID());
		// end ZLF200001
		FString PlayerUUID = String::Conv_Int64ToString(LoginSys.GetPlayerUUID());
		if(PlayerUUID.IsEmpty())
		{
			Error("[Room] [DSLogin] UNeonLoginMgrSubSystem::OnNotifyStartResponse PlayerUUID is empty");
			return;
		}

		auto InDSIP = CurrentRoomInfo.Get().GetDSIP();
		auto InDSPort = CurrentRoomInfo.Get().GetDSPort();

		auto PlayerName = LoginSys.PlayerName;
		FString Cmd = "open " + InDSIP + ":" + InDSPort + TargetMapPath + "?PlayerID=" + PlayerUUID + "?InitPlayerName=" + PlayerName + "?InitialConnectTimeout=600?ConnectionTimeout=610";
		Log(f"connect ds with cmd:{Cmd}");
		System::ExecuteConsoleCommand(Cmd);

		auto RoomId = CurrentRoomInfo.Get().GetRoomId();
		Log(f"[Room] [DSLogin] OnReceiveS2CNotifyRoomStartMsgResponse ExecuteConsoleCommand Cmd={Cmd} RoomId={RoomId}");

		ViewUtil::HideWnd(GameMainWndName::FakeLoadingScreen);

	}

	UFUNCTION()
	void OnReceiveS2COpenGameMidwayMsgResponse(US2COpenGameMidwayMsgObject InMsgObj)
	{
		
	}

	UFUNCTION()
	void OnReceiveS2CQueryRoomMemberMsgResponse(US2CQueryRoomMemberMsgObject InMsgObj)
	{
		if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
		}
		
		RefreshRoomMemberList(InMsgObj, 2);
		
		TArray<URoomMemberInfoObject> RoomMemberListNew = TArray<URoomMemberInfoObject>();
		for(int32 i = 0; i < RoomMemberList.Num(); i++)
		{
			URoomMemberInfoObject RoomMemberInfoObject = RoomMemberList[i];
			
			if(IsValid(RoomMemberInfoObject))
			{	
				UAccountRoleInfoObject RoleInfoObj = RoomMemberInfoObject.MutableRoleInfo();
				FString Name = RoleInfoObj.GetPlayerName();
				Log(f"RoomMemberInfoObject : {Name}");
			}
			else
			{
				Log(f"房间成员:[{i+1}/{RoomMemberList.Num()}]为空，此位置上没有玩家!!");
			}
			RoomMemberListNew.Add(RoomMemberInfoObject);
		}
		int64 RoomId = InMsgObj.GetRoomId();
		RoomMemberListEvent.Broadcast(RoomId, RoomMemberListNew);
	}

	UFUNCTION()
	void OnReceiveS2CModifueRoomMsgResponse(US2CModifueRoomMsgObject InMsgObj)
	{
		if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
		{
			ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
			return;
		}

		int32 Type = InMsgObj.GetDataType();
		//1:房间名字; 2:难度等级; 3:房间密码; 4:地图标识

		if(Type == 1)
			CurrentRoomInfo.Get().SetRoomName(InMsgObj.GetStrValue());
		else if(Type == 2)
			CurrentRoomInfo.Get().SetDifficulty(InMsgObj.GetIntValue());
		else if(Type == 3)
			CurrentRoomInfo.Get().SetPassword(InMsgObj.GetStrValue());
		else if(Type == 4)
			CurrentRoomInfo.Get().SetMapId(InMsgObj.GetIntValue());
		int32 ErrorCode = InMsgObj.GetErrorCode();
		ModifyRoomEvent.Broadcast(ErrorCode, CurrentRoomInfo);
	}

	UFUNCTION()
	void OnReceiveS2CNotifyModifueRoomMsgResponse(US2CNotifyModifueRoomMsgObject InMsgObj)
	{
		CurrentRoomInfo = URoomInfoObject::CreateFrom(InMsgObj.MutableRoomInfo(), this);
		NotifyModifyRoomEvent.Broadcast(CurrentRoomInfo);
	}

	void OnReceiveS2CNotifyRoomDsAbnormalExist(US2CNotifyRoomDsAbnormalExitMsgObject InMsgObj)
	{
		int32 ReasonCode = InMsgObj.GetAbnormalReason();
		Warning(f"OnReceiveS2CNotifyRoomDsAbnormalExist, ReasonCode:{ReasonCode}");

		// 房间解散，则清空本地缓存的信息。
		CurrentRoomInfo = nullptr;
		RoomMemberList.Empty();

		// notify
		FMsgBoxData ConfirmDisconect;
		ConfirmDisconect.BtnNum = 1;
		ConfirmDisconect.ListenerObject = this;
		ConfirmDisconect.Btn1Fuc = n"_ReturnToLobby";
		ConfirmDisconect.OnlyOneType = "DisconnectToDedicatedServer";
		ConfirmDisconect.bUseBlur = true;
		if(ReasonCode == 3)
		{
			ConfirmDisconect.MsgStr = NeonL10N::GetCodeText("Mesg_FailedToDownloadAndMountPcgMapPak");
		}
		else
		{
			ConfirmDisconect.MsgStr = NeonL10N::GetCodeText("Mesg_DisconnectToDedicatedServer");
		}
		BagUtil::ShowMsgBox(ConfirmDisconect);

	}

	UFUNCTION()
	private void _ReturnToLobby()
	{
		ViewUtil::HideWnd(GameMainWndName::FakeLoadingScreen, true);

		// 回到大厅界面
		if(UNeonClientSysMgr::Get().IsInLobbySceneNow())
		{
			ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
		}
		else
		{
			TSoftObjectPtr<UWorld> Level = DTConfigUtil::GetLevelByName(n"L_SplashScreen");
        	Gameplay::OpenLevelBySoftObjectPtr(Level);
		}

	}

//#endregion REGION Proto
}