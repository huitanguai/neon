namespace TaskSystemDef
{
	const FName IntParam1 = FName("IntParam1");
	const FName IntParam2 = FName("IntParam2");
	const FName IntParam3 = FName("IntParam3");
	const FName StrParam1 = FName("StrParam1");
	const FName StrParam2 = FName("StrParam2");
	const FName StrParam3 = FName("StrParam3");

	const FString TaskSystemMainTable = "/Game/Gameplay/CfgTableExportData/DT_MainTask.DT_MainTask";
	const FString TaskSystemSubTable = "/Game/Gameplay/CfgTableExportData/DT_SubTask.DT_SubTask";
	const FString TaskSystemTempTable = "/Game/Gameplay/CfgTableExportData/DT_TaskTemplate.DT_TaskTemplate";
	const FString MonsterTable = "/Game/Gameplay/Monster/Data/DataTable/DT_Monster.DT_Monster";
	const FString POITable = "/Game/Gameplay/DataTable/DT_TaskDesc_ST.DT_TaskDesc_ST";
	const FString MapTable = "/Game/Gameplay/DataTable/DT_GameModeMap.DT_GameModeMap";

	const FString TaskSystem_Once = "TaskSystem_Once";
	const FString TaskSystem_Main_ResetTip = "TaskSystem_Main_ResetTip";
	const FString TaskSystem_Sub_ResetTip = "TaskSystem_Sub_ResetTip";
	const FString TaskSystem_ItemDeficiency = "TaskSystem_ItemDeficiency";
	const FString Common_Def_MonsterName = "Common_Def_MonsterName";
	const FString Common_Def_ItemName = "Common_Def_ItemName";

	const FString FormatKey_TargetProcess = "Target";
	const FString FormatKey_ItemName = "ItemName";
	const FString FormatKey_ItemQuality = "ItemQuality";
	const FString FormatKey_ItemType = "ItemType";
	const FString FormatKey_MapName = "MapsName";
	const FString FormatKey_MonsterName = "MonsterName";
	const FString FormatKey_MonsterType = "MonsterType";
	const FString FormatKey_DamageTaken = "DamageTaken";
	const FString FormatKey_POI = "POI";
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

enum ETaskStateViewSignType
{
	Locked,
	InProgress,
	Completed,
	RewardNotClaimed,
	RewardClaimed,
}

enum ETaskStateType
{
	Hidden UMETA(DisplayName = "隐藏"),
	Locked UMETA(DisplayName = "未解锁"),
	Available UMETA(DisplayName = "可接取"),
	InProgress UMETA(DisplayName = "进行中"),
	Completed UMETA(DisplayName = "已完成"),
	RewardNotClaimed UMETA(DisplayName = "可领取"),
	RewardClaimed UMETA(DisplayName = "已领取"),
}

enum ESubTaskStetType
{
	Locked = 0,
	InProgress,
	Completed,
	RewardClaimed,
}

enum ETaskTableType
{
	MainTask,
	SubTask,
	TempTask,
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FServerTaskSystemData
{
	int64 PlayerUID;
	TMap<int32, FSubTaskItemInfo> SubTaskDataMap;
	TMap<int32, FTaskItemInfo> TaskDataMap;
}

class UTaskProgressBase : UObject
{
	int32 SubTaskID;

	void InitializeProgress(const UTaskDataBase& InTaskData)
	{
	}

	bool ProgressEvent(const FName& InEventName, const FString& InEventParam)
	{
		return false;
	}

	int32 GetProgress() const
	{
		return 0;
	}

	void SetProgress(const int32 InProgress)
	{
	}

	bool GetIsFinished() const
	{
		return false;
	}

	bool IsValidProgress()
	{
		return false;
	}
}

class UTaskDataBase
{
	int32 SubTaskID;
	int32 TemplateId;
	ETaskType TaskType;
	int32 TargetProgress;

	// protected bool GetSubTaskItemInfo(FSubTaskItemInfo& OutSubTaskInfo) const
	// {
	// 	return UTaskSystemMgr::Get().GetSubTaskInfoById(SubTaskID, OutSubTaskInfo);
	// }

	// protected bool GetSubTaskCfg(FTableCfg_SubTask& OutSubTaskCfg) const
	// {
	// 	return UTaskSystemMgr::Get().GetSubTaskCfgById(SubTaskID, OutSubTaskCfg);
	// }

	// FText GetTaskDesc() const
	// {
	// 	return FText();
	// }

	// int32 GetParamIntValue(FName Key) const
	// {
	// 	FSubTaskItemInfo SubTaskInfo;
	// 	if (GetSubTaskItemInfo(SubTaskInfo))
	// 	{
	// 		return SubTaskInfo.GetParamIntValue(Key);
	// 	}
	// 	return 0;
	// }

	// FText GetParamStrValue(FName Key) const
	// {
	// 	FSubTaskItemInfo SubTaskInfo;
	// 	if (GetSubTaskItemInfo(SubTaskInfo))
	// 	{
	// 		return SubTaskInfo.GetParamStrValue(Key);
	// 	}
	// 	return FText();
	// }

	// void CheckFinish()
	// {
	// }

	// bool GetIsFinished() const
	// {
	// 	FSubTaskItemInfo SubTaskInfo;
	// 	if (GetSubTaskItemInfo(SubTaskInfo))
	// 	{
	// 		return SubTaskInfo.CurrentProgress >= TargetProgress;
	// 	}
	// 	return false;
	// }
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
struct FSubTaskItemInfo
{
	FSubTaskItemInfo(UTaskUnitInfoObject& TaskInfo, int32 InParentID)
	{
		ID = TaskInfo.Getconfig_id();
		ParentID = InParentID;
		CurrentProgress = TaskInfo.Getprogress();
		SerState = TaskInfo.Getstatus();
		BuildCfgData();
	}

	FSubTaskItemInfo(int32 InParentID, int32 InSubTaskId)
	{
		ID = InSubTaskId;
		ParentID = InParentID;
		CurrentProgress = 0;
		BuildCfgData();
	}

	int32 ID;
	int32 ParentID;
	int32 CurrentProgress;
	int32 SerState;
	ESubTaskStetType State;

	int32 TemplateId;
	ETaskType TaskType;
	int32 TargetProgress;
	int32 DifficultyLimit;
	bool bIsTracking;
	TMap<FName, int32> IntParamMap;
	TMap<FName, FText> StrParamMap;
	TArray<int32> MapLimitList;
	UTaskDataBase TaskData;

	TSet<int32> SubDependencyTaskList; // 前置依赖
	TSet<int32> SubDependentTaskList;  // 后置依赖

	void UpdateInfoBySer(UTaskUnitInfoObject& TaskInfo)
	{
		if (ID == TaskInfo.Getconfig_id())
		{
			CurrentProgress = TaskInfo.Getprogress();
			SerState = TaskInfo.Getstatus();
		}
	}

	void UpdateInfoByDs(const int32 NewProgress)
	{
		CurrentProgress = Math::Min(NewProgress, TargetProgress);
		if (CurrentProgress >= TargetProgress)
		{
			SerState = UProtoETaskStatus::Completed();
			UpdateSubState();
		}
	}

	private void BuildCfgData()
	{
		FTableCfg_SubTask SubTaskCfg;
		if (UTaskSystemMgr::Get().GetSubTaskCfgById(ID, SubTaskCfg))
		{
			IntParamMap.FindOrAdd(TaskSystemDef::IntParam1, SubTaskCfg.IntParam1);
			IntParamMap.FindOrAdd(TaskSystemDef::IntParam2, SubTaskCfg.IntParam2);
			IntParamMap.FindOrAdd(TaskSystemDef::IntParam3, SubTaskCfg.IntParam3);
			StrParamMap.FindOrAdd(TaskSystemDef::StrParam1, SubTaskCfg.StrParam1);
			StrParamMap.FindOrAdd(TaskSystemDef::StrParam2, SubTaskCfg.StrParam2);
			StrParamMap.FindOrAdd(TaskSystemDef::StrParam3, SubTaskCfg.StrParam3);

			DifficultyLimit = SubTaskCfg.DifficultyLimit;
			bIsTracking = SubTaskCfg.IsTracking;
			MapLimitList = SubTaskCfg.MapLimit;
			TargetProgress = GetParamIntValue(TaskSystemDef::IntParam2);

			TaskData = TaskSystemUtil::CreateTaskDataBySubId(ID);

			TemplateId = SubTaskCfg.TemplateID;
			FTableCfg_TaskTemplate TaskTemplate;
			if (UTaskSystemMgr::Get().GetTempTaskCgfById(TemplateId, TaskTemplate))
			{
				TaskType = TaskTemplate.TaskType;
			}
			else
			{
				ID = 0;
				Error(f"FTaskItemInfo 构造失败，无对应任务模板配置，自动剔除。 ID:{TemplateId}");
			}
		}
		else
		{
			ID = 0;
			Error(f"FTaskItemInfo 构造失败，无对应子任务配置，自动剔除。 ID:{ID}");
		}
	}

	private FTableCfg_SubTask GetSubTaskCfg() const
	{
		FTableCfg_SubTask SubTaskCfg;
		UTaskSystemMgr::Get().GetSubTaskCfgById(ID, SubTaskCfg);
		return SubTaskCfg;
	}

	void UpdateSubState()
	{
		State = UTaskSystemMgr::Get().GetSubTaskState(this);
	}

	void AddDependTaskItem(const int32 TaskId)
	{
		if (!SubDependentTaskList.Contains(TaskId))
		{
			SubDependentTaskList.Add(TaskId);
		}
	}

	FText GetSourceTaskDesc() const
	{
		return GetSubTaskCfg().SubTaskDesc;
	}

	int32 GetParamIntValue(FName Key) const
	{
		int32 Value = 0;
		IntParamMap.Find(Key, Value);
		return Value;
	}

	FText GetParamStrValue(FName Key) const
	{
		FText Value;
		StrParamMap.Find(Key, Value);
		return Value;
	}

	int32 GetResetGameCount() const
	{
		return GetSubTaskCfg().ResetGameCount;
	}

	int32 GetCurrentProgress() const
	{
		return Math::Min(CurrentProgress, TargetProgress);
	}

	bool GetIsInitiativeSubmit() const
	{
		return TaskType == ETaskType::HandInItem;
	}
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FTaskItemInfo
{
	const int32 ArrayReserveSize = 6;

	FTaskItemInfo(UTaskGroupInfoObject& TaskInfo)
	{
		ID = TaskInfo.Getconfig_id();
		FTableCfg_MainTask MainTaskCfg;
		if (UTaskSystemMgr::Get().GetMainTaskCfgById(ID, MainTaskCfg))
		{
			Initialize(TaskInfo, MainTaskCfg);
		}
		else
		{
			ID = 0;
			Error(f"FTaskItemInfo 构造失败，无对应父任务配置，自动剔除。 ID:{ID}");
		}
	}

	int32 ID;
	int32 SerState;
	int32 ResetGameCount;
	ETaskStateType State;

	TArray<int32> NeedItems;		  // 任务所需物品
	TArray<int32> SubTaskOne;		  // 子任务列表1
	TArray<int32> SubTaskTwo;		  // 子任务列表2

	TArray<int32> DependencyTaskList; // 前置依赖 主动查询
	TArray<int32> DependentTaskList;  // 后置依赖 被动更新

	private void Initialize(UTaskGroupInfoObject& TaskInfo, FTableCfg_MainTask& MainTaskCfg)
	{
		NeedItems.Reserve(ArrayReserveSize);
		DependencyTaskList.Reserve(ArrayReserveSize);
		DependentTaskList.Reserve(ArrayReserveSize);

		SerState = TaskInfo.Getstatus();
		ResetGameCount = MainTaskCfg.ResetGameCount;

		for (auto& Item : MainTaskCfg.SubTaskGroup1)
		{
			CreateSubTaskById(Item, true);
		}
		for (auto& Item : MainTaskCfg.SubTaskGroup2)
		{
			CreateSubTaskById(Item, false);
		}

		const int32 SubNum = TaskInfo.Sizetask_list();
		for (int32 i = 0; i < SubNum; ++i)
		{
			UTaskUnitInfoObject SubTaskObj = TaskInfo.Gettask_list(i);
			FSubTaskItemInfo SubTaskInfo = FSubTaskItemInfo(SubTaskObj, ID);
			if (SubTaskInfo.ID > 0)
			{
				UTaskSystemMgr::Get().AddSubTaskInfo(SubTaskInfo);
			}
		}
	}

	private void CreateSubTaskById(int32 InSubTaskId, bool bIsOne)
	{
		FSubTaskItemInfo SubTaskInfo = FSubTaskItemInfo(ID, InSubTaskId);
		if (SubTaskInfo.ID > 0)
		{
			if (bIsOne)
			{
				SubTaskOne.Add(SubTaskInfo.ID);
			}
			else
			{
				SubTaskTwo.Add(SubTaskInfo.ID);
			}
			UTaskSystemMgr::Get().AddSubTaskInfo(SubTaskInfo);
		}
	}

	private FTableCfg_MainTask GetMainTaskCfg() const
	{
		FTableCfg_MainTask MainTaskCfg;
		UTaskSystemMgr::Get().GetMainTaskCfgById(ID, MainTaskCfg);
		return MainTaskCfg;
	}

	void AddDependTaskItem(const int32 TaskId)
	{
		if (!DependentTaskList.Contains(TaskId))
		{
			DependentTaskList.Add(TaskId);
		}
	}

	int32 GetNpcID() const
	{
		return GetMainTaskCfg().NPCID;
	}

	int32 GetTaskCategory() const
	{
		return GetMainTaskCfg().TaskCategory;
	}

	int32 GetTaskViewPriority() const
	{
		return GetMainTaskCfg().TaskbarPriority;
	}

	FText GetTaskName() const
	{
		return GetMainTaskCfg().TaskName;
	}

	FText GetTaskDesc() const
	{
		return GetMainTaskCfg().TaskDesc;
	}

	int32 GetRewardID() const
	{
		return GetMainTaskCfg().RewardID;
	}

	void UpdateState()
	{
		State = UTaskSystemMgr::Get().GetMainTaskState(this);
		auto& SubTaskMap = UTaskSystemMgr::Get().GetSubTaskDataMap();
		for (auto& Item : SubTaskOne)
		{
			if (SubTaskMap.Contains(Item))
			{
				SubTaskMap[Item].UpdateSubState();
			}
		}
		for (auto& Item : SubTaskTwo)
		{
			if (SubTaskMap.Contains(Item))
			{
				SubTaskMap[Item].UpdateSubState();
			}
		}
	}

	void UpdateInfoBySer(UTaskGroupInfoObject& TaskInfo)
	{
		const int32 NewState = TaskInfo.Getstatus();
		const bool bIsChangeAndComp = NewState != SerState && NewState >= UProtoETaskStatus::Completed();
		SerState = NewState;
		auto& SubTaskMap = UTaskSystemMgr::Get().GetSubTaskDataMap();
		const int32 SubNum = TaskInfo.Sizetask_list();
		for (int32 i = 0; i < SubNum; ++i)
		{
			UTaskUnitInfoObject SubTaskObj = TaskInfo.Gettask_list(i);
			int32 SubTaskId = SubTaskObj.Getconfig_id();
			if (SubTaskMap.Contains(SubTaskId))
			{
				SubTaskMap[SubTaskId].UpdateInfoBySer(SubTaskObj);
			}
		}
		UpdateState();
		if (bIsChangeAndComp)
		{
			UpdateDependentTasksState();
		}
	}

	private void UpdateDependentTasksState()
	{
		for (const auto& MainTaskId : DependentTaskList)
		{
			auto& MainTaskData = UTaskSystemMgr::Get().GetTaskDataMap();
			if (MainTaskData.Contains(MainTaskId))
			{
				MainTaskData[MainTaskId].UpdateState();
			}
		}
	}

	int opCmp(const FTaskItemInfo& Other) const
	{
		// 1. 状态优先级：RewardNotClaimed > InProgress > 其他
		if (State != Other.State)
		{
			// RewardNotClaimed 最高优先级
			if (State == ETaskStateType::RewardNotClaimed)
				return -1;
			if (Other.State == ETaskStateType::RewardNotClaimed)
				return 1;

			// InProgress 次高优先级
			if (State == ETaskStateType::InProgress)
				return -1;
			if (Other.State == ETaskStateType::InProgress)
				return 1;
		}

		// 2. 状态相同，比较配置优先级
		int32 PriorityA = GetTaskViewPriority();
		int32 PriorityB = Other.GetTaskViewPriority();
		if (PriorityA != PriorityB)
		{
			return PriorityA > PriorityB ? -1 : 1;
		}

		// 3. 优先级相同，比较ID
		if (ID != Other.ID)
		{
			return ID < Other.ID ? -1 : 1;
		}

		return 0;
	}
}
