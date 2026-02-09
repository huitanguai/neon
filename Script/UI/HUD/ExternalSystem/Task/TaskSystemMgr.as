event void FAllTaskItemInfoUpdateEvent();
event void FTaskItemInfoUpdateEvent(int32 TaskID);
// event void FSubTaskItemInfoUpdateEvent(int32 SubTaskID);


class UTaskSystemMgr : UScriptGameInstanceSubsystem
{
	FAllTaskItemInfoUpdateEvent OnAllTaskUpdateEvt;
	FTaskItemInfoUpdateEvent OnTaskInfoUpdateEvt;

	private TMap<ETaskTableType, UDataTable> TaskTableMap;
	private UDataTable MonsterTable;
	private UDataTable POITable;
	private UDataTable MapTable;
		
	private TMap<FString, EItemQuality> TaskSystemItemQualityConvertMap;
	private TMap<FString, FText> FormatArgumentMap;

	// client
	private TMap<int32, FTaskItemInfo> ClientTaskDataMap;
	private TMap<int32, FSubTaskItemInfo> ClientSubTaskDataMap;
	// server
	private TArray<FServerTaskSystemData> DSRoomTaskDataList;
	private TMap<int64, ATaskSystemPlayerProxy> DSPlayerProxyMap;
	private TArray<ETaskType> DSTaskTypeList;


	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
		if (IsDedicatedServer())
		{
			DSRoomTaskDataList.Reserve(4);
		}
		else
		{
			InitializeDefData();
		}
	}

	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
		TaskTableMap.Empty();
		ClientTaskDataMap.Empty();
		ClientSubTaskDataMap.Empty();
		DSRoomTaskDataList.Empty();
		DSTaskTypeList.Empty();
		DSPlayerProxyMap.Empty();
		TaskSystemItemQualityConvertMap.Empty();
		FormatArgumentMap.Empty();
	}

	UFUNCTION()
	bool IsDedicatedServer()
	{
		auto World = GetWorld();
		return IsValid(World) && World.GetNetMode() == ENetMode::NM_DedicatedServer;
	}

	private void InitializeDefData()
	{
		TaskSystemItemQualityConvertMap.Add("White", EItemQuality::White);
		TaskSystemItemQualityConvertMap.Add("Green", EItemQuality::Green);
		TaskSystemItemQualityConvertMap.Add("Blue", EItemQuality::Blue);
		TaskSystemItemQualityConvertMap.Add("Purple", EItemQuality::Purple);
		TaskSystemItemQualityConvertMap.Add("Gold", EItemQuality::Gold);
		TaskSystemItemQualityConvertMap.Add("Red", EItemQuality::Red);
	}

	TMap<int32, FTaskItemInfo>& GetTaskDataMap()
	{
		return ClientTaskDataMap;
	}

	TMap<int32, FSubTaskItemInfo>& GetSubTaskDataMap()
	{
		return ClientSubTaskDataMap;
	}

	void AddSubTaskInfo(FSubTaskItemInfo& SubTaskInfo)
	{
		ClientSubTaskDataMap.FindOrAdd(SubTaskInfo.ID, SubTaskInfo);
	}

	private void CreateTaskDependencyChain()
	{
		auto& TaskDataMap = GetTaskDataMap();
		for (auto& Item : TaskDataMap)
		{
			int32 TaskId = Item.GetKey();
			FTaskItemInfo& TaskInfo = Item.GetValue();
			FTableCfg_MainTask MainTaskCfg;
			if (UTaskSystemMgr::Get().GetMainTaskCfgById(TaskId, MainTaskCfg))
			{
				for (auto& PreTaskId : MainTaskCfg.PreUnlockID)
				{
					TaskInfo.DependencyTaskList.Add(PreTaskId);
					if (TaskDataMap.Contains(PreTaskId))
					{
						TaskDataMap[PreTaskId].AddDependTaskItem(TaskId);
					}
				}
				// 更新子任务的依赖关系
				CreateSubTaskDependencyChain(TaskInfo);
				// 更新任务本地状态
				TaskInfo.UpdateState();
				//UpdateSubTaskState(TaskInfo);
			}
		}
	}

	private void UpdateSubTaskState(const FTaskItemInfo& TaskInfo)
	{
		auto& SubTaskData = GetSubTaskDataMap();
		for (auto& Item : TaskInfo.SubTaskOne)
		{
			if (SubTaskData.Contains(Item))
			{
				SubTaskData[Item].UpdateSubState();
			}
		}
		for (auto& Item : TaskInfo.SubTaskTwo)
		{
			if (SubTaskData.Contains(Item))
			{
				SubTaskData[Item].UpdateSubState();
			}
		}
	}

	private void CreateSubTaskDependencyChain(FTaskItemInfo& TaskInfo)
	{
		CreateSubTaskChain(TaskInfo.SubTaskOne);
		CreateSubTaskChain(TaskInfo.SubTaskTwo);
	}

	private void CreateSubTaskChain(TArray<int32>& TaskMap)
	{
		auto& SubTaskData = GetSubTaskDataMap();
		for (auto& SubTaskId : TaskMap)
		{
			if (SubTaskData.Contains(SubTaskId))
			{
				FTableCfg_SubTask SubTaskCfg;
				GetSubTaskCfgById(SubTaskData[SubTaskId].ID, SubTaskCfg);
				const int32 PreSubTaskId = SubTaskCfg.PreUnlockID;
				if (SubTaskData.Contains(PreSubTaskId))
				{
					SubTaskData[SubTaskId].SubDependencyTaskList.Add(PreSubTaskId);
					SubTaskData[PreSubTaskId].AddDependTaskItem(SubTaskData[SubTaskId].ID);
				}
			}
		}
	}

	ATaskSystemPlayerProxy GetOrCreatePlayerProxy(const int64 PlayerUID)
	{
		ATaskSystemPlayerProxy PlayerProxy = nullptr;
		if(IsDedicatedServer())
		{
			ALyraPlayerController LyraPC = TaskSystemUtil::GetLyraPlayerControllerByPlayerUID(PlayerUID);
			if(IsValid(LyraPC))
			{
				if(DSPlayerProxyMap.Contains(PlayerUID))
				{
					PlayerProxy = DSPlayerProxyMap[PlayerUID];
				}
				else
				{
					PlayerProxy = CreatePlayerProxy(PlayerUID, LyraPC);
					DSPlayerProxyMap.Add(PlayerUID, PlayerProxy);
				}
			}
			else
			{
				if(DSPlayerProxyMap.Contains(PlayerUID))
				{
					DSPlayerProxyMap[PlayerUID].DestroyActor();
					DSPlayerProxyMap.Remove(PlayerUID);
				}
			}
		}
		return PlayerProxy;
	}

	private ATaskSystemPlayerProxy CreatePlayerProxy(const int64 PlayerUID, ALyraPlayerController LyraPC)
	{
		FName ProxyName = FName(FString::Format("TSPlayerProxy_{0}", PlayerUID));
		ATaskSystemPlayerProxy Proxy = SpawnActor(ATaskSystemPlayerProxy, FVector(), FRotator(), ProxyName);
		if(IsValid(Proxy))
		{
			Proxy.SetOwner(LyraPC);
		}
		return Proxy;
	}

	// #region table    //////////////////////////////////////////////////////////////////////////////////////////////////////////////
	UFUNCTION()
	bool GetMainTaskCfgById(const int32 TaskId, FTableCfg_MainTask& MainTaskCfg)
	{
		UDataTable MainTaskTable = GetTaskTable(ETaskTableType::MainTask);
		if (MainTaskTable != nullptr)
		{
			FString TempString = String::Conv_IntToString(TaskId);
			return MainTaskTable.FindRow(FName(TempString), MainTaskCfg);
		}
		return false;
	}

	UFUNCTION()
	bool GetSubTaskCfgById(const int32 SubTaskId, FTableCfg_SubTask& SubTaskCfg)
	{
		UDataTable SubTaskTable = GetTaskTable(ETaskTableType::SubTask);
		if (SubTaskTable != nullptr)
		{
			FString TempString = String::Conv_IntToString(SubTaskId);
			return SubTaskTable.FindRow(FName(TempString), SubTaskCfg);
		}
		return false;
	}

	UFUNCTION()
	bool GetTempTaskCgfById(const int32 TemplateId, FTableCfg_TaskTemplate& TempTaskCfg)
	{
		UDataTable TempTaskTable = GetTaskTable(ETaskTableType::TempTask);
		if (TempTaskTable != nullptr)
		{
			FString TempString = String::Conv_IntToString(TemplateId);
			return TempTaskTable.FindRow(FName(TempString), TempTaskCfg);
		}
		return false;
	}

	private UDataTable GetTaskTable(ETaskTableType TaskType)
	{
		if (!TaskTableMap.Contains(TaskType))
		{
			UDataTable DataTable = Cast<UDataTable>(LoadObject(nullptr, GetTablePath(TaskType)));
			if (DataTable != nullptr)
			{
				TaskTableMap.Add(TaskType, DataTable);
			}
			else
			{
				Error(f"UTaskSystemMgr GetTaskTable Load Fail, TaskType : {TaskType}");
				return nullptr;
			}
		}
		return TaskTableMap[TaskType];
	}

	private FString GetTablePath(ETaskTableType TaskType)
	{
		FString Path;
		switch (TaskType)
		{
			case ETaskTableType::MainTask:
				Path = TaskSystemDef::TaskSystemMainTable;
				break;
			case ETaskTableType::SubTask:
				Path = TaskSystemDef::TaskSystemSubTable;
				break;
			case ETaskTableType::TempTask:
				Path = TaskSystemDef::TaskSystemTempTable;
				break;
			default:
				break;
		}
		if (Path.IsEmpty())
		{
			Error(f"UTaskSystemMgr GetTablePath Fail, TaskType : {TaskType}");
		}
		return Path;
	}

	// #endregion table //////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// #region proto    //////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// 请求任务数据
	void RequestTaskListReadMsg()
	{
		Log("UTaskSystemMgr:RequestTaskListReadMsg");
		auto MsgObject = Cast<UCSTaskListReadReqObject>(NewObject(this, UCSTaskListReadReqObject));
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	void ResponseTaskListReadMsg(UCSTaskListReadRspObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
		if (ErrCode != 0)
		{
			ClientGameUitls::ShowErrorCodeTip(ErrCode);
			return;
		}

		ClientTaskDataMap.Reset();

		const int Num = InMsgObj.Sizetask_list();
		for (int32 i = 0; i < Num; ++i)
		{
			auto TaskInfo = InMsgObj.Gettask_list(i);
			FTaskItemInfo TaskItemInfo = FTaskItemInfo(TaskInfo);
			if (TaskItemInfo.ID > 0)
			{
				ClientTaskDataMap.Add(TaskItemInfo.ID, TaskItemInfo);
			}
		}

		CreateTaskDependencyChain();

		OnAllTaskUpdateEvt.Broadcast();
	}

	// 请求接取任务
	void RequestTaskAcceptMsg(const int32 TaskId)
	{
		Log(f"UTaskSystemMgr:RequestTaskAcceptMsg  TaskId:{TaskId}");
		auto MsgObject = Cast<UCSTaskAcceptReqObject>(NewObject(this, UCSTaskAcceptReqObject));
		MsgObject.Setconfig_id(TaskId);
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	void ResponseTaskAcceptMsg(UCSTaskAcceptRspObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
		if (ErrCode != 0)
		{
			ClientGameUitls::ShowErrorCodeTip(ErrCode);
			return;
		}

		auto TaskInfo = InMsgObj.Mutabletask();
		UpdateTaskItemInfoBySerData(TaskInfo);
	}

	// 请求任务领奖
	void RequestTaskRewardMsg(const int32 TaskId)
	{
		Log(f"UTaskSystemMgr:RequestTaskRewardMsg  TaskId:{TaskId}");
		auto MsgObject = Cast<UCSTaskRewardReqObject>(NewObject(this, UCSTaskRewardReqObject));
		MsgObject.Setconfig_id(TaskId);
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	void ResponseTaskRewardMsg(UCSTaskRewardRspObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
		if (ErrCode != 0)
		{
			ClientGameUitls::ShowErrorCodeTip(ErrCode);
			return;
		}

		auto TaskInfo = InMsgObj.Mutabletask();
		UpdateTaskItemInfoBySerData(TaskInfo);

		auto AwardNum = InMsgObj.Sizereward_list();
		TArray<FHallTaskRewardItem> RewardList;
		RewardList.Reserve(AwardNum);
		for (int32 i = 0; i < AwardNum; ++i)
		{
			auto Item = InMsgObj.Getreward_list(i);
			FHallTaskRewardItem TaskRewardItem;
			TaskRewardItem.CfgID = Item.GetCfgID();
			TaskRewardItem.Count = Item.GetCount();
			TaskRewardItem.Durability = Item.GetDurability();
			RewardList.Add(TaskRewardItem);
		}
		ShowAwardListTip(RewardList);
	}

	// 局外请求完成对应任务，目前只有提交物品类型任务使用
	void RequestTaskFinishMsg(const int32 TaskId, const int32 SubTaskId)
	{
		Log(f"UTaskSystemMgr:RequestTaskFinishMsg  TaskId:{TaskId}  SubTaskId:{SubTaskId}");
		auto MsgObj = Cast<UCSTaskUnitFinishReqObject>(NewObject(this, UCSTaskUnitFinishReqObject));
		MsgObj.Setconfig_id(TaskId);
		MsgObj.Settask_unit_id(SubTaskId);
		ClientGameUitls::SendPbMesgToGameServer(MsgObj);
	}

	void ResponseTaskFinishMsg(UCSTaskUnitFinishRspObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
		if (ErrCode != 0)
		{
			ClientGameUitls::ShowErrorCodeTip(ErrCode);
			return;
		}
		auto TaskInfo = InMsgObj.Mutabletask();
		UpdateTaskItemInfoBySerData(TaskInfo);
	}

	// 请求更新任务进度
	void RequestTaskProgressUpdateMsg(const int32 TaskId, const int32 Progress, const int64 PlayerUID)
	{
		Log(f"UTaskSystemMgr:RequestTaskProgressUpdateMsg  TaskId:{TaskId}  Progress:{Progress}  PlayerUID:{PlayerUID}");
		auto MsgObject = Cast<UC2STaskProgressUpdateMsgObject>(NewObject(this, UC2STaskProgressUpdateMsgObject));
		MsgObject.SetCfgID(TaskId);
		MsgObject.SetProgress(Progress);
		MsgObject.SetPlayerID(PlayerUID);
		MsgObject.SetDSID(LocalPlayerInfoUtil::GetDSID());
		SendPbMsgDsToGameServer(UProtoMsgId::MSG_ID_C2STaskProgressUpdateMsg(), MsgObject);
	}

	void ResponseTaskProgressUpdateMsg(US2CTaskProgressUpdateMsgObject InMsgObj)
	{

		if (InMsgObj.GetPlayerID() != LocalPlayerInfoUtil::GetLocalPlayerUID())
		{
			return;
		}

		auto ErrCode = InMsgObj.GetErrorCode();
		if (ErrCode != 0)
		{
			ClientGameUitls::ShowErrorCodeTip(ErrCode);
			return;
		}
		// todo
	}

	// 任务变更通知
	void NotifyTaskChangeMsg(UCSTaskUpdateNtfObject InMsgObj)
	{
		auto TaskInfo = InMsgObj.Mutabletask();
		UpdateTaskItemInfoBySerData(TaskInfo);
	}

	private bool SendPbMsgDsToGameServer(int32 PbMesgID, UBaseProtobufMsgObject Msg)
	{
		return UNeonDsSysMgr::Get().DsLogicSubSys.SendPbMsgToGameServer(PbMesgID, Msg);
	}

	private void UpdateTaskItemInfoBySerData(UTaskGroupInfoObject& SerTaskInfo)
	{
		int32 TaskId = SerTaskInfo.Getconfig_id();
		if (ClientTaskDataMap.Contains(TaskId))
		{
			ClientTaskDataMap[TaskId].UpdateInfoBySer(SerTaskInfo);
			OnTaskInfoUpdateEvt.Broadcast(TaskId);
		}
	}

	/** --------------------------------------------------DS---------------------------------------------------------------------------*/
	void DSNtyPullUp(US2CDSNtyPullUpMsgObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
		if (ErrCode != 0)
		{
			Log(f"UTaskSystemMgr:DSNtyPullUp ErrorCode:{ErrCode}");
			return;
		}
		// todo 任务 DS 推送
		DSRoomTaskDataList.Reset();
	}

	void DS_UpdateSubTaskProcess(const int32 SubTaskId, const int32 NewProgress)
	{
		if(ClientSubTaskDataMap.Contains(SubTaskId))
		{
			ClientSubTaskDataMap[SubTaskId].UpdateInfoByDs(NewProgress);
		}
	}

	// #endregion proto     //////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// 获取对应npc的任务
	TArray<int32> GetSortedMainTasks(int32 InNpcId)
	{
		TArray<int32> MainTasksId;
		TArray<FTaskItemInfo> MainTasks;
		for (auto& Item : ClientTaskDataMap)
		{
			if (Item.GetValue().GetNpcID() == InNpcId /*&& Item.GetValue().State >= ETaskStateType::Available*/)
			{
				MainTasks.Add(Item.GetValue());
			}
		}
		if (MainTasks.IsEmpty())
			return MainTasksId;

		MainTasks.Sort();
		MainTasksId.Reserve(MainTasks.Num());
		for (auto& Item : MainTasks)
		{
			MainTasksId.Add(Item.ID);
		}
		return MainTasksId;
	}

	// 获取任务状态
	ETaskStateType GetMainTaskState(FTaskItemInfo& TaskInfo)
	{
		if (TaskInfo.SerState == UProtoETaskStatus::Default())
		{
			const auto& TaskDataMap = GetTaskDataMap();
			for (auto& Item : TaskInfo.DependencyTaskList)
			{
				if (TaskDataMap.Contains(Item))
				{
					if (TaskDataMap[Item].SerState < UProtoETaskStatus::Completed())
					{
						return ETaskStateType::Locked;
					}
				}
			}
			return ETaskStateType::Available;
		}

		return GetNotDefaultTaskStateType(TaskInfo.SerState);
	}

	// 获取子任务状态
	ESubTaskStetType GetSubTaskState(FSubTaskItemInfo& SubTaskInfo)
	{
		ESubTaskStetType State = ESubTaskStetType::Locked;
		if (SubTaskInfo.SerState == UProtoETaskStatus::Default())
		{
			const auto& TaskDataMap = GetTaskDataMap();
			if (TaskDataMap.Contains(SubTaskInfo.ParentID) && TaskDataMap[SubTaskInfo.ParentID].State >= ETaskStateType::InProgress)
			{
				if (SubTaskInfo.SubDependencyTaskList.Num() > 0)
				{
					const auto& SubTaskDataMap = GetSubTaskDataMap();
					for (const auto& PreSubTaskId : SubTaskInfo.SubDependencyTaskList)
					{
						if(SubTaskDataMap.Contains(PreSubTaskId) && SubTaskDataMap[PreSubTaskId].State < ESubTaskStetType::Completed)
						{
							return ESubTaskStetType::Locked;
						}	
					}
					return ESubTaskStetType::InProgress;
				}
			}
		}
		if (SubTaskInfo.SerState == UProtoETaskStatus::InProgress())
			State = ESubTaskStetType::InProgress;
		else if (SubTaskInfo.SerState == UProtoETaskStatus::Completed())
			State = ESubTaskStetType::Completed;
		else if (SubTaskInfo.SerState == UProtoETaskStatus::Rewarded())
			State = ESubTaskStetType::RewardClaimed;
		return State;
	}

	private ETaskStateType GetNotDefaultTaskStateType(int32 InState)
	{
		ETaskStateType State = ETaskStateType::Locked;
		if (InState == UProtoETaskStatus::InProgress())
			State = ETaskStateType::InProgress;
		else if (InState == UProtoETaskStatus::Completed())
			State = ETaskStateType::RewardNotClaimed;
		else if (InState == UProtoETaskStatus::Rewarded())
			State = ETaskStateType::RewardClaimed;

		return State;
	}

	private void ShowAwardListTip(TArray<FHallTaskRewardItem>& TaskRewardList)
	{
		if (!TaskRewardList.IsEmpty())
		{
			auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
			auto CreatedWndData = WndMgr.GetOrCreateWndData(n"HallTaskRewardTip");
			auto WndData = Cast<UHallTaskRewardTipWndData>(CreatedWndData);
			FHallTaskRewardTipData HoverTipData;
			HoverTipData.TaskRewardList = TaskRewardList;
			WndData.HoverTipData = HoverTipData;
			ViewUtil::ShowWnd(n"HallTaskRewardTip");
		}
	}

	// 获取物品品质
	EItemQuality GetItemQualityByTaskSystemStr(const FText& QualityStr)
	{
		const FString Str = Text::Conv_TextToString(QualityStr);
		if (TaskSystemItemQualityConvertMap.Contains(Str))
		{
			return TaskSystemItemQualityConvertMap[Str];
		}
		return EItemQuality::None;
	}

	// 获取怪物表配置
	bool GetMonsterCfgByID(const int32 MonsterId, FNeonAICharacterConfigTableRow& OutMonsterCfg)
	{
		if (MonsterTable == nullptr)
		{
			MonsterTable = Cast<UDataTable>(LoadObject(nullptr, TaskSystemDef::MonsterTable));
		}
		if (MonsterTable != nullptr)
		{
			FString TempString = String::Conv_IntToString(MonsterId);
			return MonsterTable.FindRow(FName(TempString), OutMonsterCfg);
		}
		return false;
	}

	bool GetPOICfgByID(const int32 POI_ID, TaskStateTreeType::FTaskDesc_ST& OutPOICfg)
	{
		if (POITable == nullptr)
		{
			POITable = Cast<UDataTable>(LoadObject(nullptr, TaskSystemDef::POITable));
		}
		if (POITable != nullptr)
		{
			FString TempString = String::Conv_IntToString(POI_ID);
			return POITable.FindRow(FName(TempString), OutPOICfg);
		}
		return false;
	}

	bool GetMapCfgByID(const int32 MapID, FTableCfg_GameModeMap& OutMapCfg)
	{
		if (MapTable == nullptr)
		{
			MapTable = Cast<UDataTable>(LoadObject(nullptr, TaskSystemDef::MapTable));
		}
		if (MapTable != nullptr)
		{
			FString TempString = String::Conv_IntToString(MapID);
			return MapTable.FindRow(FName(TempString), OutMapCfg);
		}
		return false;
	}

	FText GetSubTaskDesc(const int32 SubTaskId)
	{
		FText Result;
		if (ClientSubTaskDataMap.Contains(SubTaskId))
		{
			FormatArgumentMap.Add(TaskSystemDef::FormatKey_TargetProcess, FText::FromString(String::Conv_IntToString(ClientSubTaskDataMap[SubTaskId].TargetProgress)));

			switch (ClientSubTaskDataMap[SubTaskId].TaskType)
			{
				case ETaskType::Kill:
					TaskSystemUtil::GetTaskDesc_Kill(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				case ETaskType::Collect:
					TaskSystemUtil::GetTaskDesc_Collect(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				case ETaskType::Evacuate:
					TaskSystemUtil::GetTaskDesc_Evacuate(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				case ETaskType::HandInItem:
					TaskSystemUtil::GetTaskDesc_HandInItem(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				case ETaskType::ReachMoney:
					TaskSystemUtil::GetTaskDesc_ReachMoney(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				case ETaskType::ShopBuyItem:
					TaskSystemUtil::GetTaskDesc_ShopBuyItem(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				case ETaskType::CraftItem:
					TaskSystemUtil::GetTaskDesc_CraftItem(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				case ETaskType::TotalDamageReach:
					TaskSystemUtil::GetTaskDesc_TotalDamageReach(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				case ETaskType::AccumulatePOITasks:
					TaskSystemUtil::GetTaskDesc_AccumulatePOITasks(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				case ETaskType::TotalEarningsValue:
					TaskSystemUtil::GetTaskDesc_TotalEarningsValue(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
					break;
				default:
					break;
			}
		}
		if(ClientSubTaskDataMap[SubTaskId].MapLimitList.Num() > 0)
		{
			TaskSystemUtil::GetTaskLimitMapsName(ClientSubTaskDataMap[SubTaskId], FormatArgumentMap);
		}
		Result = NeonMisc::FormatWithCustomKeys(ClientSubTaskDataMap[SubTaskId].GetSourceTaskDesc(), FormatArgumentMap);
		FormatArgumentMap.Reset();

		return Result;
	}
}