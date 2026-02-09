// 数据埋点
class UBILogMgr : UGameBIStatReportSubSystem
{
	FDSNtyPullUpData NtyPullUpData;

	FTableCfg_PlayMode PlayMode;

	// DS 进房间 全量任务状态列表  服务端
	void DSNtyPullUp(US2CDSNtyPullUpMsgObject InMsgObj)
	{
		Log(f"UBILogMgr.DSNtyPullUp");
		NtyPullUpData.DSID = InMsgObj.GetDSID();
		NtyPullUpData.IP = InMsgObj.GetIP();
		NtyPullUpData.Port = InMsgObj.GetPort();
		NtyPullUpData.UniqueId = InMsgObj.GetUniqueId();

		auto RoomInfo = InMsgObj.MutableRoomInfo();
		NtyPullUpData.RoomInfo.RoomId = RoomInfo.GetRoomId();
		NtyPullUpData.RoomInfo.RoomName = RoomInfo.GetRoomName();
		NtyPullUpData.RoomInfo.Difficulty = RoomInfo.GetDifficulty();
		NtyPullUpData.RoomInfo.Status = RoomInfo.GetStatus();
		NtyPullUpData.RoomInfo.CurMembers = RoomInfo.GetCurMembers();
		NtyPullUpData.RoomInfo.MaxMembers = RoomInfo.GetMaxMembers();
		NtyPullUpData.RoomInfo.MapId = RoomInfo.GetMapId();
		NtyPullUpData.RoomInfo.Password = RoomInfo.GetPassword();
		NtyPullUpData.RoomInfo.OwnerPlayerId = RoomInfo.GetOwnerPlayerId();
		NtyPullUpData.RoomInfo.DSIP = RoomInfo.GetDSIP();
		NtyPullUpData.RoomInfo.DSPort = RoomInfo.GetDSPort();
		FindPlayMode();
	}

	// 客户端调用
	void ClientSetDSNtyPullUpData(FDSNtyPullUpData M_NtyPullUpData)
	{
		NtyPullUpData = M_NtyPullUpData;
		FindPlayMode();
	}

	void FindPlayMode()
	{
		UDataTable TDataTable = UHallTaskTableMgr::Get().GetCfgData(n"PlayMode");
		if (TDataTable != nullptr)
		{
			TArray<FTableCfg_PlayMode> TempList;
			TDataTable.GetAllRows(TempList);
			for (auto KeyValue : TempList)
			{
				auto RelatedMap = KeyValue.RelatedMap;
				for (auto MapId : RelatedMap)
				{
					if (MapId == NtyPullUpData.RoomInfo.MapId)
					{
						PlayMode = KeyValue;
						break;
					}
				}
			}
		}
	}

	int32 GetDifficultyID()
	{
		int32 BackData = NtyPullUpData.RoomInfo.MapId * 10 + NtyPullUpData.RoomInfo.Difficulty;
		return BackData;
	}

	// 服务端调用
	void Server_PlayerSendTaskEndLog()
	{
		TArray<ALyraPlayerController> PcList = Neon::FindAllPCList(this);
		for (auto M_KeyValue : PcList)
		{
			Server_MakeTaskEndLog(M_KeyValue);
			Server_MakeBattleEndLog(M_KeyValue);
		}
	}

	// 结算数据
	void Server_MakeTaskEndLog(ALyraPlayerController PlayerController)
	{
		int64 PlayerUID = TaskUtil::GetPlayerUID(PlayerController);
		Log(f"MakeTaskEndLog.Server_MakeTaskEndLog:{PlayerUID}");

		auto MsgObject = Cast<UC2SDSLogBIReportMsgObject>(NewObject(this, UC2SDSLogBIReportMsgObject));
		MsgObject.SetDSID(NtyPullUpData.DSID);
		MsgObject.SetPlayerID(PlayerUID);
		UBILogFlowObject Logs = MsgObject.AddLogs();
		Logs.SetLogFlowName("battle_end");
		AddBattleType(Logs);
		AddBattleId(Logs);
		AddMapId(Logs);
		AddResult(Logs);
		AddDifficulty(Logs);
		AddTaskNum(Logs);
		AddTaskFinished(Logs);
		AddTeamId(Logs, PlayerUID);
		AddScore(Logs);
		AddDuration(Logs);
		AddKill(Logs, PlayerUID);
		AddDeath(Logs, PlayerUID);
		AddDamage(Logs, PlayerUID);
		AddRevive(Logs, PlayerUID);
		AddInValue(Logs, PlayerUID);
		AddInList(Logs, PlayerUID);
		AddOutValue(Logs, PlayerUID);
		AddOutList(Logs, PlayerUID);
		AddOutPublicValue(Logs);
		AddOutPublicList(Logs, PlayerUID);
		AddOutTotalValue(Logs, PlayerUID);

		Server_SendDSLogBIReportMsg(MsgObject);
	}

    
	// 结算数据
	void Server_MakeBattleEndLog(ALyraPlayerController PlayerController)
	{
		int64 PlayerUID = TaskUtil::GetPlayerUID(PlayerController);
		Log(f"MakeBattleEndLog.Server_MakeBattleEndLog:{PlayerUID}");

		auto MsgObject = Cast<UC2SDSLogBIReportMsgObject>(NewObject(this, UC2SDSLogBIReportMsgObject));
		MsgObject.SetDSID(NtyPullUpData.DSID);
		MsgObject.SetPlayerID(PlayerUID);
		UBILogFlowObject Logs = MsgObject.AddLogs();
		Logs.SetLogFlowName("battle_detail");

		AddBattleType(Logs);
		AddBattleId(Logs);
		AddMapId(Logs);
        //heroID
		AddResult(Logs);
		AddDifficulty(Logs);
        //result
		AddTeamId(Logs, PlayerUID);
		AddScore(Logs);
		AddDuration(Logs);
		AddKill(Logs, PlayerUID);
		AddDeath(Logs, PlayerUID);
		AddDamage(Logs, PlayerUID);
		AddRevive(Logs, PlayerUID);
		
		if(OnCollectGameEndBIData.IsBound()){
			Log(f"OnCollectGameEndBIData.isbound");
			OnCollectGameEndBIData.Broadcast(EBIDataType::BattleDetail,PlayerUID,Logs);
		}else{
			Log(f"OnCollectGameEndBIData.notbound");
		}

		Server_SendDSLogBIReportMsg(MsgObject);
	}

	void Server_SendDSLogBIReportMsg(UC2SDSLogBIReportMsgObject MsgObject)
	{
		Log(f"TaskMgr:Server_SendDSLogBIReportMsg");
		TaskUtil::SendPbMsgToGameServer(UProtoMsgId::MSG_ID_C2SDSLogBIReportMsg(), MsgObject);
	}

	// 模式id
	void AddBattleType(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("battle_type");
		FString SelectMode = String::Conv_IntToString(PlayMode.SelectMode);
		LogParamObject.SetValue(SelectMode);
		Log(f"MakeTaskEndLog.battle_type:{SelectMode}");
	}

	// 对局id
	void AddBattleId(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("battle_id");
		FString ModeID = String::Conv_IntToString(PlayMode.ModeID);
		LogParamObject.SetValue(ModeID);
		Log(f"MakeTaskEndLog.battle_id:{ModeID}");
	}

	// 地图id
	void AddMapId(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("map_id");
		FString MapId = String::Conv_IntToString(NtyPullUpData.RoomInfo.MapId);
		LogParamObject.SetValue(MapId);
		Log(f"MakeTaskEndLog.MapId:{MapId}");
	}

	// 对局结果
	void AddResult(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("result");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			if (TaskComp.TaskCountData.Reason == EGameOverReson::WIN)
			{
				LogParamObject.SetValue("1");
				Log(f"MakeTaskEndLog.result:1");
			}
			else
			{
				LogParamObject.SetValue("0");
				Log(f"MakeTaskEndLog.result:0");
			}
		}
	}

	// 难度
	void AddDifficulty(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("difficulty");
		FString Difficulty = String::Conv_IntToString(NtyPullUpData.RoomInfo.Difficulty);
		LogParamObject.SetValue(Difficulty);
		Log(f"MakeTaskEndLog.difficulty:{Difficulty}");
	}

	// 完成任务数量
	void AddTaskNum(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("task_num");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			FString TaskNum = String::Conv_IntToString(TaskComp.FinishTasksId.Num());
			LogParamObject.SetValue(TaskNum);
			Log(f"MakeTaskEndLog.task_num:{TaskNum}");
		}
	}

	// 完成任务的清单
	void AddTaskFinished(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("task_finished");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			FString TaskFinished;
			for (auto Value : TaskComp.FinishTasksId)
			{
				TaskFinished = TaskFinished + f"{Value},";
			}
			LogParamObject.SetValue(TaskFinished);
			Log(f"MakeTaskEndLog.task_finished:{TaskFinished}");
		}
	}

	// 玩家所在小队的玩家角色id组
	void AddTeamId(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("team_id");

		FString TeamId = f"{M_PlayerUID},";

		TArray<ALyraPlayerController> PcList = Neon::FindAllPCList(this);
		for (auto M_KeyValue : PcList)
		{
			int64 PlayerUID = TaskUtil::GetPlayerUID(M_KeyValue);
			if (M_PlayerUID != PlayerUID)
			{
				TeamId = TeamId + f"{PlayerUID},";
			}
		}

		LogParamObject.SetValue(TeamId);
		Log(f"MakeTaskEndLog.team_id:{TeamId}");
	}

	// 对局评价
	void AddScore(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("score");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			FTaskScoreTitle TaskScoreTitle = UTaskTableMgr::Get().GetTaskScoreTitleByKey(TaskComp.TaskCountData.TaskScore);
			FString Score = TaskScoreTitle.EnGrade.ToString();
			LogParamObject.SetValue(Score);
			Log(f"MakeTaskEndLog.Score:{Score}");
		}
	}

	// 对局时长
	void AddDuration(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("duration");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{

			int64 TaskTime = TaskUtil::GetServerTime() - TaskComp.TaskCountData.GameStartTime;
			TaskComp.TaskCountData.GameSettlementTimeStamp = MarkUtil::GetLocalServerTime();
			if (TaskTime < 0)
			{
				TaskTime = 0;
			}
			// FString Duration = TaskUtil::SecondsToHMS(TaskTime);
			FString Duration = String::Conv_DoubleToString(TaskTime);
			LogParamObject.SetValue(Duration);
			Log(f"MakeTaskEndLog.duration:{Duration}");
		}
	}

	// 击杀怪物数
	void AddKill(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("kill");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			int32 KillNum = 0;
			if (TaskComp.TaskCountData.PlayerKillList.Contains(M_PlayerUID))
			{
				KillNum = TaskComp.TaskCountData.PlayerKillList[M_PlayerUID];
			}

			FString KNum = String::Conv_IntToString(KillNum);
			LogParamObject.SetValue(KNum);
			Log(f"MakeTaskEndLog.kill:{KNum}");
		}
	}

	// 死亡数
	void AddDeath(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("death");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			int32 DeathNum = 0;
			if (TaskComp.TaskCountData.PlayerDeathList.Contains(M_PlayerUID))
			{
				DeathNum = TaskComp.TaskCountData.PlayerDeathList[M_PlayerUID];
			}

			FString KNum = String::Conv_IntToString(DeathNum);
			LogParamObject.SetValue(KNum);
			Log(f"MakeTaskEndLog.death:{KNum}");
		}
	}

	// 总伤害量
	void AddDamage(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("damage");
		ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
		if (IsValid(GS))
		{
			FWholeGameCountData PlayerCountData = GS.GetPlayerCountData(M_PlayerUID);

			FString Damage = String::Conv_IntToString(int(PlayerCountData.WholeGameDamage));
			LogParamObject.SetValue(Damage);
			Log(f"MakeTaskEndLog.damage:{0}");
		}
	}

	// 复活次数
	void AddRevive(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("revive");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			int32 DeathNum = 0;
			if (TaskComp.TaskCountData.PlayerDeathList.Contains(M_PlayerUID))
			{
				DeathNum = TaskComp.TaskCountData.PlayerDeathList[M_PlayerUID];
			}

			FString KNum = String::Conv_IntToString(DeathNum);
			// 待加
			LogParamObject.SetValue(KNum);
			Log(f"MakeTaskEndLog.revive:{KNum}");
		}
	}

	// 带入个人物资总价值
	void AddInValue(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("in_value");
		int32 InValue = BagUtil::GetPrimaryBackpackListValue(M_PlayerUID);
		FString KNum = String::Conv_IntToString(InValue);
		LogParamObject.SetValue(KNum);
		Log(f"MakeTaskEndLog.in_value:{KNum}");
	}

	// json形式存带入物资清单
	void AddInList(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("in_list");
		TMap<int32, int32> InList = BagUtil::GetPrimaryBackpackList(M_PlayerUID);
		TArray<FBILogItem> TempList;
		for (auto KeyValue : InList)
		{
			FBILogItem BILogItem;
			BILogItem.Item_id = KeyValue.GetKey();
			BILogItem.Item_num = KeyValue.GetValue();
			TempList.Add(BILogItem);
		}

		FString KValue;
		FBILogItemData BILogItemData;
		BILogItemData.ItemList = TempList;
		FJsonObjectConverter::UStructToJsonObjectString(BILogItemData, KValue, 0, 0, 0, false);

		LogParamObject.SetValue(KValue);
		Log(f"MakeTaskEndLog.in_list:{KValue}");
	}

	// 带出物资总价值
	void AddOutValue(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("out_value");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			int32 OutValue = BagUtil::GetPersonalBagBringOutValue(M_PlayerUID, TaskComp.TaskCountData.Reason);

			FString KNum = String::Conv_IntToString(OutValue);
			LogParamObject.SetValue(KNum);
			Log(f"MakeTaskEndLog.out_value:{KNum}");
		}
	}

	// json形式存带出物资清单
	void AddOutList(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("out_list");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			TMap<int32, int32> InList = BagUtil::GetPersonalBagBringOutList(M_PlayerUID, TaskComp.TaskCountData.Reason);
			TArray<FBILogItem> TempList;
			for (auto KeyValue : InList)
			{
				FBILogItem BILogItem;
				BILogItem.Item_id = KeyValue.GetKey();
				BILogItem.Item_num = KeyValue.GetValue();
				TempList.Add(BILogItem);
			}

			FString KValue;
			FBILogItemData BILogItemData;
			BILogItemData.ItemList = TempList;
			FJsonObjectConverter::UStructToJsonObjectString(BILogItemData, KValue, 0, 0, 0, false);
			LogParamObject.SetValue(KValue);
			Log(f"MakeTaskEndLog.out_list:{KValue}");
		}
	}

	// 带出公共背包物资总价值
	void AddOutPublicValue(UBILogFlowObject& Logs)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("out_public_value");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			int32 OutPublicValue = BagUtil::GetSharedBagTotalValue(TaskComp.TaskCountData.Reason);

			FString KNum = String::Conv_IntToString(OutPublicValue);
			LogParamObject.SetValue(KNum);
			Log(f"MakeTaskEndLog.out_public_value:{KNum}");
		}
	}

	// json形式存带出物资清单
	void AddOutPublicList(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("out_public_list");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			TMap<int32, int32> InList = BagUtil::GetSharedBagBringOutList(M_PlayerUID, TaskComp.TaskCountData.Reason);
			TArray<FBILogItem> TempList;
			for (auto KeyValue : InList)
			{
				FBILogItem BILogItem;
				BILogItem.Item_id = KeyValue.GetKey();
				BILogItem.Item_num = KeyValue.GetValue();
				TempList.Add(BILogItem);
			}

			FString KValue;
			FBILogItemData BILogItemData;
			BILogItemData.ItemList = TempList;
			FJsonObjectConverter::UStructToJsonObjectString(BILogItemData, KValue, 0, 0, 0, false);

			LogParamObject.SetValue(KValue);
			Log(f"MakeTaskEndLog.out_public_list:{KValue}");
		}
	}

	//  带出物资总价值（个人背包+公共背包）
	void AddOutTotalValue(UBILogFlowObject& Logs, int64 M_PlayerUID)
	{
		UBILogParamObject LogParamObject = Logs.AddParams();
		LogParamObject.SetKey("out_total_value");
		UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
		if (TaskComp != nullptr)
		{
			int32 OutTotalValue = BagUtil::GetCurRoundTotalValue(M_PlayerUID, TaskComp.TaskCountData.Reason);

			FString KNum = String::Conv_IntToString(OutTotalValue);
			LogParamObject.SetValue(KNum);
			Log(f"MakeTaskEndLog.out_total_value:{KNum}");
		}
	}

}

struct FBILogItem
{
	int32 Item_id;
	int32 Item_num;
}