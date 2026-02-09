namespace TaskSystemUtil
{
	ETaskStateType Int32ToTaskState(int32 Value)
	{
		if (Value >= 0 && Value <= int32(ETaskStateType::Completed))
		{
			return ETaskStateType(Value);
		}
		else
		{
			Error("TaskSystemUtil::Int32ToTaskState  Value not valid");
		}
		return ETaskStateType::Hidden;
	}

	ETaskStateViewSignType GetTaskViewStateType(ETaskStateType StateType)
	{
		ETaskStateViewSignType Result = ETaskStateViewSignType::Locked;
		if (StateType == ETaskStateType::InProgress)
		{
			Result = ETaskStateViewSignType::InProgress;
		}
		else if (StateType == ETaskStateType::Completed)
		{
			Result = ETaskStateViewSignType::Completed;
		}
		else if (StateType == ETaskStateType::RewardNotClaimed)
		{
			Result = ETaskStateViewSignType::RewardNotClaimed;
		}
		else if (StateType >= ETaskStateType::RewardClaimed)
		{
			Result = ETaskStateViewSignType::RewardClaimed;
		}
		return Result;
	}

	ALyraPlayerController GetLyraPlayerControllerByPlayerUID(int64 PlayerUID)
	{
		TArray<ALyraPlayerController> LyraPCList = Neon::FindAllPCList(GetCurrentWorld());
		for (auto& Item : LyraPCList)
		{
			if(GetPlayerUIDByLyraPC(Item) == PlayerUID)
			{
				return Item;
			}
		}
		return nullptr;
	}

	int64 GetPlayerUIDByLyraPC(ALyraPlayerController LyraPC)
	{
		int64 Result = 0;
		if (IsValid(LyraPC))
		{
			ALyraPlayerState LyraPS = LyraPC.GetLyraPlayerState();
			if(IsValid(LyraPS))
			{
				Result = LyraPS.GetPlayerUID();
			}
		}
		return Result;
	}

	UTaskDataBase CreateTaskDataBySubId(int32 InSubTaskID)
	{
		const auto& TaskMap = UTaskSystemMgr::Get().GetSubTaskDataMap();
		// if (TaskMap.Contains(InSubTaskID))
		// {
		// 	FTableCfg_TaskTemplate TaskTemplate;
		// 	if (UTaskSystemMgr::Get().GetTempTaskCgfById(TaskMap[InSubTaskID].TemplateId, TaskTemplate))
		// 	{
		// 		ETaskType TaskType = TaskTemplate.TaskType;
		// 		switch (TaskType)
		// 		{
		// 			case ETaskType::Kill:
		// 			{
		// 				return UTaskKillData(TaskMap[InSubTaskID].ID, TaskMap[InSubTaskID].TemplateId, TaskType);
		// 			}
		// 			default:
		// 			{
		// 				Error(f"TaskSystemUtil::CreateTaskDataBySubId  Not Support TaskType : {TaskType}");
		// 			}
		// 		}
		// 	}
		// }
		return nullptr;
	}

	UTaskProgressBase CreateTaskProgressByType(ETaskType InTaskType)
	{
		// switch (InTaskType)
		// {
		// 	case ETaskType::Kill:
		// 	{
		// 		return UTaskKillProgress();
		// 	}
		// 	default:
		// 	{
		// 		Error(f"TaskSystemUtil::CreateTaskProgressByType  Not Support TaskType : {InTaskType}");
		// 	}
		// }
		return nullptr;
	}

	FText GetItemNameById(const int32 ItemID)
	{
		auto ItemName = DTConfigUtil::GetItemCfgByID(ItemID).Name;
		return ItemName;
	}

	FText GetItemQualityNameById(const FText ItemQualityStr)
	{
		auto ItemQuality = UTaskSystemMgr::Get().GetItemQualityByTaskSystemStr(ItemQualityStr);
		if (ItemQuality == EItemQuality::None)
			return FText();
		return ItemQaulityUtils::GetNameByItemQuality(ItemQuality);
	}

	FText GetMapNameByMapId(const int32 MapId)
	{
		if (UNeonClientSysMgr::Get().NeonRoomMgrSys != nullptr)
		{
			FTableCfg_GameModeMap MapCfg = UNeonClientSysMgr::Get().NeonRoomMgrSys.GetMapCfgByMapID(MapId);
			return MapCfg.MapName;
		}
		else
		{
			FTableCfg_GameModeMap GameModeMapCfg;
			auto DTMgr = UDTAccessSystem::Get();
			if (DTMgr != nullptr)
			{
				TArray<FName> GameModeMapRowNames = DTMgr.GetAllRowNames(n"GameModeMap");
				for (auto& RowName : GameModeMapRowNames)
				{
					DTMgr.FindRow(n"GameModeMap", RowName, GameModeMapCfg);
					if (GameModeMapCfg.MapID == MapId)
					{
						break;
					}
				}
			}
			return GameModeMapCfg.MapName;
		}
	}

	FText GetMonsterNameById(const int32 MonsterId)
	{
		FNeonAICharacterConfigTableRow MonsterCfg;
		if (UTaskSystemMgr::Get().GetMonsterCfgByID(MonsterId, MonsterCfg))
		{
			return FText::FromName(MonsterCfg.Name);
		}
		return FText();
	}

	void GetTaskDesc_Kill(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		if (SubTask.TaskType == ETaskType::Kill)
		{
			const int32 MonsterId = SubTask.IntParamMap[TaskSystemDef::IntParam1];
			if (MonsterId > 0)
				OutFormatArgumentMap.Add(TaskSystemDef::FormatKey_MonsterName, GetMonsterNameById(MonsterId));
			else
				OutFormatArgumentMap.Add(TaskSystemDef::FormatKey_MonsterName, NeonL10N::GetCodeText(TaskSystemDef::Common_Def_MonsterName));
		}
	}

	void GetTaskDesc_Collect(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		const int32 ItemId = SubTask.IntParamMap[TaskSystemDef::IntParam1];
		const FText ItemQuality = SubTask.StrParamMap[TaskSystemDef::StrParam1];
		if (ItemId > 0)
		{
			OutFormatArgumentMap.Add(TaskSystemDef::FormatKey_ItemName, GetItemNameById(ItemId));
		}
		else if (!ItemQuality.IsEmpty())
		{
			OutFormatArgumentMap.Add(TaskSystemDef::FormatKey_ItemQuality, GetItemQualityNameById(ItemQuality));
		}
		else
		{
			OutFormatArgumentMap.Add(TaskSystemDef::FormatKey_ItemQuality, NeonL10N::GetCodeText(TaskSystemDef::Common_Def_ItemName));
		}
	}

	void GetTaskDesc_Evacuate(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		GetItemTaskDesc(SubTask.IntParamMap[TaskSystemDef::IntParam1], OutFormatArgumentMap);
	}

	void GetTaskDesc_HandInItem(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		GetItemTaskDesc(SubTask.IntParamMap[TaskSystemDef::IntParam1], OutFormatArgumentMap);
	}

	void GetTaskDesc_ReachMoney(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		if (SubTask.TaskType == ETaskType::ReachMoney)
		{
		}
	}

	void GetTaskDesc_ShopBuyItem(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		GetItemTaskDesc(SubTask.IntParamMap[TaskSystemDef::IntParam1], OutFormatArgumentMap);
	}

	void GetTaskDesc_CraftItem(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		GetItemTaskDesc(SubTask.IntParamMap[TaskSystemDef::IntParam1], OutFormatArgumentMap);
	}

	void GetTaskDesc_TotalDamageReach(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		const int32 Damage = SubTask.IntParamMap[TaskSystemDef::IntParam1];
		OutFormatArgumentMap.Add(TaskSystemDef::FormatKey_DamageTaken, FText::FromString(String::Conv_IntToString(Damage)));
	}

	void GetTaskDesc_AccumulatePOITasks(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		TaskStateTreeType::FTaskDesc_ST POICfg;
		const int32 POI_ID = SubTask.IntParamMap[TaskSystemDef::IntParam1];
		if (UTaskSystemMgr::Get().GetPOICfgByID(POI_ID, POICfg))
		{
			OutFormatArgumentMap.Add(TaskSystemDef::FormatKey_POI, POICfg.Name);
		}
	}

	void GetTaskDesc_TotalEarningsValue(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		GetItemTaskDesc(SubTask.IntParamMap[TaskSystemDef::IntParam1], OutFormatArgumentMap);
	}

	void GetItemTaskDesc(const int32 ItemId, TMap<FString, FText>& OutFormatArgumentMap)
	{
		if (ItemId > 0)
			OutFormatArgumentMap.Add(TaskSystemDef::FormatKey_ItemName, GetItemNameById(ItemId));
		else
			OutFormatArgumentMap.Add(TaskSystemDef::FormatKey_ItemQuality, NeonL10N::GetCodeText(TaskSystemDef::Common_Def_ItemName));
	}

	void GetTaskLimitMapsName(const FSubTaskItemInfo& SubTask, TMap<FString, FText>& OutFormatArgumentMap)
	{
		FString Maps;
		for(const auto& Item : SubTask.MapLimitList)
		{
			FTableCfg_GameModeMap MapCfg;
			if(UTaskSystemMgr::Get().GetMapCfgByID(Item, MapCfg))
			{
				Maps += MapCfg.MapName;
			}
		}
		OutFormatArgumentMap.Add(TaskSystemDef::MapTable, Text::Conv_StringToText(Maps));
	}
}