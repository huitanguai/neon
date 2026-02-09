struct FGuidSetStruct
{
    TSet<FGuid> GuidSet;
}

struct FInt32SetStruct
{
    TSet<int32> Int32Set;
}

struct FInt32ArrayStruct
{
    TArray<int32> Int32Array;
}

class UTaskGameStateComponent_ST:UNeonTaskGameStateComponent
{
    // 任务FGUID 和 下标的映射
    TMap<FGuid, int32> TaskItemMap;
    // 仅服务端：任务目标RepKey 和 下标的映射
    TMap<int32, int32> TargetItemMapServer;
    // 服务端客户端通用：映射的任务目标RepID 和UTaskData_ST.TargetDatas
    TMap<int32, int32> TargetRepIDToIndex;

    TArray<FGameplayMessageListenerHandle> HandleList;

    UPROPERTY(Replicated)
    TaskStateTreeType::FSTTaskCountData TaskCountData;

    // taskid 对应的 taskActor，因为允许同一种LevelInstance实例存在多个。
    TMap<int32, FGuidSetStruct> TaskIdToTaskActorMap;

    // 某个任务ID的前置依赖任务，实则是后置依赖的相反意思。
    TMap<int32, FInt32SetStruct> DependencyMap;

    // 某个任务ID的实际后续依赖任务，实则是前置依赖的相反意思。
    TMap<int32, FInt32SetStruct> SubsequentDependencyMap;

    // 配置里所有主线任务的ID
    TSet<int32> AllCfgMainTasksId;

    // 配置里所有撤离任务的ID
    TSet<int32> AllCfgLeaveTasksId;

    // 场景里所有主线任务的ID
    TSet<int32> AllMainTasksId;

    // 场景里所有撤离任务的ID
    TSet<int32> AllLeaveTasksId;

    // 已完成任务ID，不考虑同一个ID多个任务实例，只要一个完成，就会触发后置任务。
    TSet<int32> FinishTasksId;

    // 已完成主线任务ID，不考虑同一个ID多个任务实例，只要一个完成，就会触发后置任务。
    TSet<int32> FinishMainTasksId;

    //撤离任务堆栈，主要用于存储TaskID
    UPROPERTY(Replicated)
    TArray<int32> SuspendedTaskStack;
    
    const int32 NeonASCII = 78697978;

    bool bIsInClient;
    bool bIsClient;
    bool bLock;
    UPROPERTY(Replicated)
    bool bPendingTimeOverWaitingEvac = false;
    UPROPERTY(Replicated)
    int64 PendingTimeOverDeadlineServerTime = 0;
    int32 TaskTickIndex = 0;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
		if (!TaskUtil_ST::IsTaskMap())
		{
            Warning(n"LogStateTree", "UTaskGameStateComponent_ST::BeginPlay : if (!TaskUtil_ST::IsTaskMap())");
			return;
		}

        this.SetIsReplicated(true);
        AActor Oer = GetOwner();
        bIsInClient = Neon::ActorIsNetModeClient(Oer);
        bIsClient = Neon::IsClientOrStandalone(Oer);
        bLock = false;

        if (UTaskDataProvider::Get().TaskGameStateComponent == nullptr)
        {
            UTaskDataProvider::Get().SetTaskGameStateComponent(this);
        }

        if (!bIsInClient)
        {
            RegisterAllListener();
            SetGameOverTime();
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        auto GPMSubsystem = UGameplayMessageSubsystem::Get();
        for (int32 Index = HandleList.Num()-1; Index >= 0; --Index)
		{
			GPMSubsystem.UnregisterListener(HandleList[Index]);
		}
    }


    UFUNCTION()
	void RegisterAllListener()
	{
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::RegisterAllListener");

        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_AllplayerOnDeath,this,n"AllPlayerOnDeath",FLyraVerbMessage()));
        HandleList.Add( UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnDeathStarted",FLyraVerbMessage()));
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_KillMonster,this,n"TaskKillMonster",FLyraLocationActorBaseParam()));
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_KillSceneDestroyable,this,n"KillSceneDestroyable",FLyraLocationActorBaseParam()));
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_TaskSubmit,this,n"SubmitRes_ST",FTaskMessageStruct()));
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_EvacMiniGameSuccess, this, n"OnEvacMiniGameSuccess", FTaskMessageStruct()));

        UNeonAIManager AIManager = UNeonAIManager::Get();
        if (!IsValid(AIManager))
        {
            Log("UTaskGameStateComponent_ST::RegisterAllListener: 未找到AIManager");
            return;
        }
        AIManager.CharacterDeadDelegate.AddUFunction(this, n"OnAICharacterDead");
	}


    bool IsEvacTaskId(int32 TaskId)
    {
        return AllCfgLeaveTasksId.Contains(TaskId) || AllLeaveTasksId.Contains(TaskId);
    }

    bool HasAnyActiveEvacTask()
    {
        for (auto It : UTaskDataProvider::Get().TaskList)
        {
            TaskStateTreeType::UTaskData_ST& TaskData = It.GetValue();
            if (IsEvacTaskId(TaskData.TaskId) && TaskData.TaskState == TaskStateTreeType::ETaskState::Active)
            {
                return true;
            }
        }
        return false;
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(!bIsInClient)
        {
            bool bInitStartTaskTime = TaskUtil::GetFlag(ESTTaskFlagEnum::InitStartTaskTime);
            if(bInitStartTaskTime)
            {
                if (bPendingTimeOverWaitingEvac)
                {
                    bool bHasActiveEvac = HasAnyActiveEvacTask();
                    if (!bHasActiveEvac)
                    {
                        Log(n"LogStateTree", "UTaskGameStateComponent_ST::Tick : Pending TimeOver, Evac not Active now -> settle.");
                        EndTaskServer(EGameOverReson::TIMEOVER);
                    }
                    else
                    {
                        int64 NowServerTime = TaskUtil::GetServerTime();
                        const int64 KeepAliveExtendSeconds = 3600;
                        int64 TargetGameOverTime = NowServerTime + KeepAliveExtendSeconds;
                        const int64 MinRemainSecondsBeforeExtend = 300;
                        if (TaskCountData.GameOverTime <= NowServerTime + MinRemainSecondsBeforeExtend)
                        {
                            TaskCountData.GameOverTime = TargetGameOverTime;
                        }
                    }
                }
                else
                {
                    int64 NowServerTime = TaskUtil::GetServerTime();
                    bool bIsTimeOver = (TaskCountData.GameOverTime > 0 && TaskCountData.GameOverTime < NowServerTime);
                    if (bIsTimeOver)
                    {
                        bool bHasActiveEvac = HasAnyActiveEvacTask();
                        if (bHasActiveEvac)
                        {
                            bPendingTimeOverWaitingEvac = true;
                            PendingTimeOverDeadlineServerTime = TaskCountData.GameOverTime;

                            const int64 KeepAliveExtendSeconds = 3600;
                            TaskCountData.GameOverTime = NowServerTime + KeepAliveExtendSeconds;
                            Log(n"LogStateTree", "UTaskGameStateComponent_ST::Tick : TimeOver but Evac is Active, delay settlement and extend deadline.");
                        }
                        else
                        {
                            EndTaskServer(EGameOverReson::TIMEOVER);
                        }
                    }
                }

                CheckShowMsgTip();
            }
            TaskTickIndex = TaskTickIndex + 1;
        }
    }

    void MarkTaskDataDirty(int Index)
    {
        MarkTaskDataDirtyInternal(Index);
    }

    // 一般不应该直接Mark整个Array
    // void MarkTaskArrayDirty()
    // {
    //     MarkTaskArrayDirtyInternal();
    // }

    void TryBuildTaskDependence()
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::TryBuildTaskDependence");
        if (UTaskDataProvider::Get().IsAllServerTaskActorReady())
        {
            BuildTaskDependenceInternal();
        }
    }

    void BuildTaskDependenceInternal()
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::BuildTaskDependenceInternal");
        TArray<AScriptStateTreeStartActor> MainLineActorList;
        TArray<AScriptStateTreeStartActor> BranchActorList;
        TSet<int32> FirstAcceptTaskId;

        // 第一步：划分主线支线任务，支线任务默认接取，主线会请求依赖。
        for (auto It : UTaskDataProvider::Get().TaskActorList)
        {
            if (!UTaskDataProvider::Get().HasTaskData_ST(It.GetKey()))
            {
                Warning(n"LogStateTree", "UTaskGameStateComponent_ST::BuildTaskDependenceInternal : if (!UTaskDataProvider::Get().HasTaskData_ST(It.GetKey()))");
                continue;
            }

            TaskStateTreeType::UTaskData_ST OutTaskData = UTaskDataProvider::Get().GetTaskDataRef(It.GetKey());
            if (OutTaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
            {
                AllMainTasksId.Add(OutTaskData.TaskId);
                MainLineActorList.Add(It.GetValue());
                if (AllCfgLeaveTasksId.Contains(OutTaskData.TaskId))
                {
                    AllLeaveTasksId.Add(OutTaskData.TaskId);
                }
            }
            else if (OutTaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::Branch)
            {
                BranchActorList.Add(It.GetValue());
            }

            FString DebugTaskInfo;
            DebugTaskInfo += f"找到任务 ： {OutTaskData.TaskConfig.Name}";
            DebugTaskInfo += f"任务ID ：{String::Conv_IntToString(OutTaskData.TaskId)}";
            DebugTaskInfo += " ; ";
            DebugTaskInfo += f"任务类型 ：{String::Conv_IntToString(uint8(OutTaskData.RuntimeTaskType))}";
            DebugTaskInfo += " ; ";

            Log(n"LogStateTree", f"UTaskGameStateComponent_ST::BuildTaskDependenceInternal ：{DebugTaskInfo}");
        }

        // 第二步：先构建Id 与 任务Actor 映射表，以及将主线任务创建一个key到前后置依赖表。
        for (auto It : MainLineActorList)
        {
            FGuid TaskActorGuid = It.GetTaskContextActorUniqueId();
            TaskStateTreeType::UTaskData_ST OutTaskData = UTaskDataProvider::Get().GetTaskDataRef(TaskActorGuid);
            int32 TaskId = OutTaskData.TaskId;

            // 构建任务Id 与 任务Actor映射表。
            FGuidSetStruct& GuidSetStruct = TaskIdToTaskActorMap.FindOrAdd(TaskId);
            GuidSetStruct.GuidSet.Add(TaskActorGuid);

            // 把主线任务前置依赖提前加上key。
            DependencyMap.FindOrAdd(TaskId);

            // 把主线任务后置依赖提前加上key。
            SubsequentDependencyMap.FindOrAdd(TaskId);
        }

        // 第三步：清理配置中的任务依赖链，缺失的任务Actor则直接补齐。
        TArray<FInt32ArrayStruct> TaskDepIDLines;
        FTaskLineDesc_ST TaskLineDesc;
        UTaskDataProvider::Get().GetTaskLineDesc(TaskLineDesc);

        // 把结束任务的前置依赖加上Key
        //DependencyMap.FindOrAdd(TaskLineDesc.EndTask);

        for (int32 i=0; i<TaskLineDesc.DependenceLine.Num(); ++i)
        {
            if (TaskLineDesc.DependenceLine[i].IsEmpty())
            {
                continue;
            }

            Log(n"LogStateTree", f"UTaskGameStateComponent_ST::BuildTaskDependenceInternal : 任务链分析开始 任务链ID :{String::Conv_IntToString(TaskLineDesc.ID)} 任务链配置 ： {TaskLineDesc.DependenceLine[i]}");

            TArray<FString> AllTaskIdString;
            TArray<int32> AllTaskId;
            bool bIsError = false;

            // 以英文逗号拆分字符串，拿到每个ID。
            TaskLineDesc.DependenceLine[i].ParseIntoArray(AllTaskIdString, ",", false);
            for (auto TaskId : AllTaskIdString)
            {
                int32 CurTaskId = Neon::AToI(TaskId);
                // 剔除实际场景没有的任务。
                if (!AllMainTasksId.Contains(CurTaskId))
                {
                    bIsError = true;
                    continue;
                }
                // 补齐任务依赖，防止卡死任务流程。
                AllTaskId.Add(CurTaskId);
            }

            // 报错发送详细信息LOG
            if (bIsError)
            {
                FString ActualTaskLineString;
                for (auto It : AllTaskId)
                {
                    ActualTaskLineString.Append(String::Conv_IntToString(It));
                }
                Error(n"LogStateTree", f"UTaskGameStateComponent_ST::BuildTaskDependenceInternal : 任务链ID :{String::Conv_IntToString(TaskLineDesc.ID)} 第 {String::Conv_IntToString(i)} 行 有任务缺失， 从 {TaskLineDesc.DependenceLine[i]} ------> {ActualTaskLineString}");
            }

            FInt32ArrayStruct Int32ArrayStruct;
            Int32ArrayStruct.Int32Array = AllTaskId;
            TaskDepIDLines.Add(Int32ArrayStruct);
        }

        // 第四步：分析实际任务ID依赖链，添加前后置任务。
        for (auto It : TaskDepIDLines)
        {
            // 输出最后生成的依赖链。
            FString ActualTaskLineString;
            for (auto CurId : It.Int32Array)
            {
                ActualTaskLineString.Append(String::Conv_IntToString(CurId));
                ActualTaskLineString.Append(",");
            }
            Log(n"LogStateTree", f"UTaskGameStateComponent_ST::BuildTaskDependenceInternal : 任务链分析结束 任务链ID :{String::Conv_IntToString(TaskLineDesc.ID)} 任务链结果 ： {ActualTaskLineString}");

            // 添加前后置任务。
            for (int32 i=0; i<It.Int32Array.Num()-1; ++i)
            {
                SubsequentDependencyMap[It.Int32Array[i]].Int32Set.Add(It.Int32Array[i+1]);
                DependencyMap[It.Int32Array[i+1]].Int32Set.Add(It.Int32Array[i]);
            }
        }

        // 第五步：遍历非撤离主线，添加到接取表里（尝试接取自会判断是否有依赖）。
        for (auto It : AllMainTasksId)
        {
            if (!TaskLineDesc.EndTask.Contains(It))
            {
                FirstAcceptTaskId.Add(It);
            }
        }

        // 第六步：遍历支线，添加到接取表里。
        for (auto It : BranchActorList)
        {
            FirstAcceptTaskId.Add(It.GetTaskId());
        }

        TryAcceptTaskStateTree(FirstAcceptTaskId);
        TryAcceptEndTask();

        UTaskDataProvider::Get().bServerTaskBuildDependenceComplete = true;
        UTaskDataProvider::Get().TryTaskLogin();
        UTaskDataProvider::Get().SendMsg(GameplayTags::Event_StateTree_Task_PostBuildDependence, FTaskMessageStruct(),ETaskMessageScope::World);
    }

    void TryAcceptEndTask()
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::TryAcceptEndTask");
        FTaskLevelDesc_ST InLevelData;
        UTaskDataProvider::Get().GetLevelDataRef(InLevelData);

        if (AllMainTasksId.Num() - FinishMainTasksId.Num() == AllLeaveTasksId.Num())
        {
            TSet<int32> InEndTasksId;
            for (auto It : AllLeaveTasksId)
            {
                InEndTasksId.Add(It);
                SuspendedTaskStack.Add(It);
            }

            TryAcceptTaskStateTree(InEndTasksId);
        }
    }

    void TryAcceptTaskStateTree(TSet<int32> InTasksId)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::TryAcceptTaskStateTree");
        for (auto It : UTaskDataProvider::Get().TaskList)
        {
            if (!InTasksId.Contains(It.GetValue().TaskId))
            {
                continue;
            }

            if (It.GetValue().TaskState == TaskStateTreeType::ETaskState::Init)
            {
                if (!UTaskDataProvider::Get().TaskActorList.Contains(It.GetValue().OwnerTaskContextActor))
                {
                    Warning(n"LogStateTree", "UTaskGameStateComponent_ST::TryAcceptTaskStateTree : if (!UTaskDataProvider::Get().TaskActorList.Contains(It.OwnerTaskContextActor))");
                    return;
                }

                if (!UTaskDataProvider::Get().HasTaskData_ST(It.GetValue().OwnerTaskContextActor))
                {
                    Warning(n"LogStateTree", "UTaskGameStateComponent_ST::TryAcceptTaskStateTree : if (!UTaskDataProvider::Get().HasTaskData_ST(It.OwnerTaskContextActor))");
                    return;
                }

                bool bCanAccept = true;
                TaskStateTreeType::UTaskData_ST OutTaskData = UTaskDataProvider::Get().GetTaskDataRef(It.GetValue().OwnerTaskContextActor);
                if (OutTaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
                {
                    if (!DependencyMap.Contains(OutTaskData.TaskId))
                    {
                        Error(n"LogStateTree", "UTaskGameStateComponent_ST::TryAcceptTaskStateTree : if (!DependencyMap.Contains(OutTaskData.TaskId))");
                        continue;
                    }

                    for (auto DepId : DependencyMap[OutTaskData.TaskId].Int32Set)
                    {
                        if (!FinishMainTasksId.Contains(DepId))
                        {
                            bCanAccept = false;
                            break;
                        }
                    }
                }

                if (bCanAccept)
                {
                    Log(n"LogStateTree", f"UTaskGameStateComponent_ST::TryAcceptTaskStateTree : AcceptTaskId : {String::Conv_IntToString(It.GetValue().TaskId)}"); // NT
                    UTaskDataProvider::Get().TaskActorList[It.GetValue().OwnerTaskContextActor].ActiveAllStateTreeComponent();
                }
            }
        }
    }

        UFUNCTION()
    void OnEnterEvacArea(int32 TaskId)
    {
        if (bLock) 
        {
            NotifyAllEvacTasksUpdate();
            return;
        }
        //如果已经在栈顶，只需要通知UI刷新名字
        if(SuspendedTaskStack.Num() > 0 && SuspendedTaskStack.Last() == TaskId)
        {
            //发送消息通知UI仅仅刷新名字
            NotifyAllEvacTasksUpdate();
            return;
        }

        if (SuspendedTaskStack.Contains(TaskId))
        {
            SuspendedTaskStack.Remove(TaskId);
        }
        SuspendedTaskStack.Add(TaskId);
        Log(n"LogStateTree", f"Stack: Task {TaskId} moved to TOP.");
        // 2. 发送通知给所有撤离任务
        NotifyAllEvacTasksUpdate();
    }

    UFUNCTION()
    void OnExitEvacArea(int32 TaskId)
    {
        if (bLock) 
        {
            NotifyAllEvacTasksUpdate();
            return;
        }

        NotifyAllEvacTasksUpdate();
    }

    void NotifyAllEvacTasksUpdate()
    {
        // 遍历所有配置的撤离任务 ID
        for (auto EvacTaskId : AllLeaveTasksId)
        {
            // 从映射表中找到该 TaskID 对应的所有实例 GUID
            if (TaskIdToTaskActorMap.Contains(EvacTaskId))
            {
                FGuidSetStruct Guids = TaskIdToTaskActorMap[EvacTaskId];
                
                // 遍历该任务下的所有 Actor 实例 (通常可能只有一个，但以防万一)
                for (auto Guid : Guids.GuidSet)
                {
                    FTaskMessageStruct Msg;
                    Msg.TaskActorId = Guid; //这里正确了：FGuid 赋值给 FGuid
                    UTaskDataProvider::Get().SendMsg(GameplayTags::Event_StateTree_Task_TaskInfoChange, Msg, ETaskMessageScope::All);
                }
            }
        }
    }

    void GetAllCfgMainTaskId()
    {
        FTaskLineDesc_ST TaskLineDesc;
        if (!UTaskDataProvider::Get().GetTaskLineDesc(TaskLineDesc))
        {
            Error(n"LogStateTree", "UTaskGameStateComponent_ST::GetAllCfgMainTaskId : if (!UTaskDataProvider::Get().GetTaskLineDesc(TaskLineDesc))");
            return;
        }

        for (auto It : TaskLineDesc.DependenceLine)
        {
            TArray<FString> AllTaskId;
            It.ParseIntoArray(AllTaskId, ",", false);
            for (auto TaskId : AllTaskId)
            {
                AllCfgMainTasksId.Add(Neon::AToI(TaskId));
            }
        }

        for (auto It : TaskLineDesc.EndTask)
        {
            AllCfgMainTasksId.Add(It);
        }

        FString AllCfgMainTaskIdStr;
        AllCfgMainTaskIdStr += "该任务链配置的主线任务 ：";
        for (auto It : AllCfgMainTasksId)
        {
            AllCfgMainTaskIdStr += f"{String::Conv_IntToString(It)}、";
        }
        Log(n"LogStateTree", f"UTaskGameStateComponent_ST::GetAllCfgMainTaskId : {AllCfgMainTaskIdStr}");
    }

    void GetAllCfgLeaveTaskId()
    {
        FTaskLineDesc_ST TaskLineDesc;
        if (!UTaskDataProvider::Get().GetTaskLineDesc(TaskLineDesc))
        {
            Error(n"LogStateTree", "UTaskGameStateComponent_ST::GetAllCfgLeaveTaskId : if (!UTaskDataProvider::Get().GetTaskLineDesc(TaskLineDesc))");
            return;
        }

        FString AllCfgLeaveTaskIdStr;
        AllCfgLeaveTaskIdStr += "该任务链配置的撤离任务 ：";

        for (auto It : TaskLineDesc.EndTask)
        {
            AllCfgLeaveTaskIdStr += f"{String::Conv_IntToString(It)}、";
            AllCfgLeaveTasksId.Add(It);
        }
        Log(n"LogStateTree", f"UTaskGameStateComponent_ST::GetAllCfgLeaveTaskId : {AllCfgLeaveTaskIdStr}");
    }

    UFUNCTION()
	void MakeEventToSend(FGameplayTag InGameplayTag, FTaskMessageStruct InMsg)
	{
		FStateTreeEvent StateTreeEvent;
		StateTreeEvent.Tag = InGameplayTag;
		StateTreeEvent.Payload = FInstancedStruct::Make(InMsg);

        if (UTaskDataProvider::Get().TaskActorList.Contains(InMsg.TaskActorId) && IsValid(UTaskDataProvider::Get().TaskActorList[InMsg.TaskActorId]))
        {
            UTaskDataProvider::Get().TaskActorList[InMsg.TaskActorId].SendEventToAllStateTrees(StateTreeEvent);
        }
	}

    int32 CreateServerData_ST(FGuid InGuid, int32 InTaskId)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::CreateServerData_ST");
        TaskStateTreeType::ETaskType CurType = TaskStateTreeType::ETaskType::Branch;
        if (AllCfgMainTasksId.Contains(InTaskId))
        {
            CurType = TaskStateTreeType::ETaskType::MainLine;
        }

        auto TaskActor = UTaskDataProvider::Get().TaskActorList[InGuid];
        auto TaskActorLoc = TaskActor.GetActorLocation();

        int32 Index = ServerData.Entries.Num();
        FTaskServerDataItem FastServerData = FTaskServerDataItem();
        FastServerData.DoubleParam0 = TaskActorLoc.X;
        FastServerData.DoubleParam1 = TaskActorLoc.Y;
        FastServerData.DoubleParam2 = TaskActorLoc.Z;
        FastServerData.Guid = InGuid; // 任务Actor GUID
        FastServerData.IntParam0 = InTaskId; // 任务ID
        FastServerData.BitParam0 = 1; // 是否是任务
        FastServerData.BitParam1 = uint8(TaskStateTreeType::ETaskState::Init);
        FastServerData.BitParam2 = uint8(CurType);
        ServerData.Entries.Add(FastServerData);
        TaskItemMap.Add(InGuid, Index);
        MarkTaskDataDirty(Index);

        return Index;
    }

    int32 CreateTargetServerData_ST(FGuid InGuid, FTaskTargetCfgParams InTaskTargetParam)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::CreateTargetServerData_ST");
        int32 Index = ServerData.Entries.Num();
        FTaskServerDataItem FastServerData = FTaskServerDataItem();

        {
            int32 Int32ArrayNum = 2+1+InTaskTargetParam.FormatParams.Num();
            FastServerData.Int32Array.SetNumZeroed(Int32ArrayNum); // 任务目标进度
            FastServerData.Int32Array[1] = InTaskTargetParam.TotalTimes;
            if (InTaskTargetParam.UIType == TaskStateTreeType::ETaskProgressBarType::Formatting)
            {
                FastServerData.Int32Array.Add(NeonASCII);
                FastServerData.Int32Array.Append(InTaskTargetParam.FormatParams);
            }
        }

        FastServerData.IntParam0 = InTaskTargetParam.DescKey; // 任务目标描述的Key
        FastServerData.Guid = InGuid; // Owner 任务Actor GUID
        FastServerData.BitParam0 = 0; // 是否是任务
        FastServerData.BitParam1 = uint8(TaskStateTreeType::ETaskTargetState::Init);
        FastServerData.bBoolParam0 = InTaskTargetParam.bDefaultShowUI;  // 是否显示任务目标UI
        FastServerData.BitParam2 = uint8(InTaskTargetParam.UIType); // 任务目标UI类型
        FastServerData.bBoolParam1 = InTaskTargetParam.bRevertTime; // 如果任务目标UI类型是进度条，是否显示倒计时
        FastServerData.bBoolParam2 = InTaskTargetParam.bFormatFromDT; // 如果任务目标UI类型是格式化，是否不查询本地化文本而是直接用Key
        ServerData.Entries.Add(FastServerData);
        MarkTaskDataDirty(Index);

        if (!TaskItemMap.Contains(InGuid))
        {
            Warning(n"LogStateTree", "UTaskGameStateComponent_ST::CreateTargetServerData_ST: if (!TaskItemMap.Contains(InGuid))");
            return -1;
        }
        TargetItemMapServer.Add(GetItemReplicationID(Index), Index);
        ServerData.Entries[TaskItemMap[InGuid]].Int32Array.Add(GetItemReplicationID(Index));
        MarkTaskDataDirty(TaskItemMap[InGuid]);

        return Index;
    }

    void ChangeServerTaskState(FGuid InGuid, TaskStateTreeType::ETaskState InNewState)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeServerTaskState");
        if (!TaskItemMap.Contains(InGuid))
        {
            Warning(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeServerTaskState : if (!TaskItemMap.Contains(InGuid))");
            return;
        }

        ServerData.Entries[TaskItemMap[InGuid]].BitParam1 = uint8(InNewState);
        MarkTaskDataDirty(TaskItemMap[InGuid]);
        UTaskDataProvider::Get().ChangeTaskDataFromItem(TaskItemMap[InGuid]);

        if (!UTaskDataProvider::Get().TaskActorList.Contains(InGuid))
        {
            Log(n"LogStateTree", f"UTaskGameStateComponent_ST::ChangeServerTaskState : if (!TaskActorList.Contains(TaskActorList))");
            return;
        }
        int32 TaskId = UTaskDataProvider::Get().TaskActorList[InGuid].GetTaskId();

        switch (InNewState)
        {
            case TaskStateTreeType::ETaskState::Init :
                Warning(n"LogStateTree", f"UTaskGameStateComponent_ST::ChangeServerTaskState : GUID : {InGuid.ToString()} TaskId: {TaskId} ChangeState : TaskStateTreeType::ETaskState::Init");
                break;
            case TaskStateTreeType::ETaskState::Accept :
                Log(n"LogStateTree", f"UTaskGameStateComponent_ST::ChangeServerTaskState : GUID : {InGuid.ToString()} TaskId: {TaskId} ChangeState : TaskStateTreeType::ETaskState::Accept");
                break;
            case TaskStateTreeType::ETaskState::Active :
                Log(n"LogStateTree", f"UTaskGameStateComponent_ST::ChangeServerTaskState : GUID : {InGuid.ToString()} TaskId: {TaskId} ChangeState : TaskStateTreeType::ETaskState::Active");
                break;
            case TaskStateTreeType::ETaskState::Done :
                Log(n"LogStateTree", f"UTaskGameStateComponent_ST::ChangeServerTaskState : GUID : {InGuid.ToString()} TaskId: {TaskId} ChangeState : TaskStateTreeType::ETaskState::Done");
                FinishTasksId.Add(TaskId);

                if (UTaskDataProvider::Get().TaskList[InGuid].RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
                {
                    FinishMainTasksId.Add(TaskId);
                    if (SubsequentDependencyMap.Contains(TaskId))
                    {
                        TryAcceptTaskStateTree(SubsequentDependencyMap[TaskId].Int32Set);
                    }
                    TryAcceptEndTask();
                }

                break;
        }

        FString AcceptMainTaskStr;
        for (auto It : UTaskDataProvider::Get().TaskList)
        {
            if (It.GetValue().RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine && It.GetValue().TaskState == TaskStateTreeType::ETaskState::Accept)
            {
                AcceptMainTaskStr += String::Conv_IntToString(It.GetValue().TaskId);
                AcceptMainTaskStr += "、";
            }
        }

        FString ActiveMainTaskStr;
        for (auto It : UTaskDataProvider::Get().TaskList)
        {
            if (It.GetValue().RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine && It.GetValue().TaskState == TaskStateTreeType::ETaskState::Active)
            {
                ActiveMainTaskStr += String::Conv_IntToString(It.GetValue().TaskId);
                ActiveMainTaskStr += "、";
            }
        }

        FString FinishMainTaskStr;
        for (auto It : FinishMainTasksId)
        {
            FinishMainTaskStr += String::Conv_IntToString(It);
        }

        Log(n"LogStateTree", f"UTaskGameStateComponent_ST::ChangeServerTaskState ： 已接取主线任务 ：{AcceptMainTaskStr}");
        Log(n"LogStateTree", f"UTaskGameStateComponent_ST::ChangeServerTaskState ： 已激活主线任务 ：{ActiveMainTaskStr}");
        Log(n"LogStateTree", f"UTaskGameStateComponent_ST::ChangeServerTaskState ： 已完成主线任务 ：{FinishMainTaskStr}");
    }

    void ChangeServerTaskType(FGuid InGuid, TaskStateTreeType::ETaskType InNewType)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeServerTaskType");
        if (!TaskItemMap.Contains(InGuid))
        {
            Warning(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeServerTaskType : if (!TaskItemMap.Contains(InGuid))");
            return;
        }

        ServerData.Entries[TaskItemMap[InGuid]].BitParam2 = uint8(InNewType);
        MarkTaskDataDirty(TaskItemMap[InGuid]);
        UTaskDataProvider::Get().ChangeTaskDataFromItem(TaskItemMap[InGuid]);
    }

    void ChangeServerTaskTargetState(int32 RepKey, TaskStateTreeType::ETaskTargetState InState)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeServerTaskTargetState");
        ServerData.Entries[TargetItemMapServer[RepKey]].BitParam1 = uint8(InState);
        MarkTaskDataDirty(TargetItemMapServer[RepKey]);
        UTaskDataProvider::Get().ChangeTaskTargetDataFromItem(TargetItemMapServer[RepKey]);
    }

    void ChangeTargetStateDatas(int32 RepKey, int32 Index, int32 NewNum)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeTargetStateDatas");

        if (ServerData.Entries[TargetItemMapServer[RepKey]].Int32Array.Num() <= Index)
        {
            ServerData.Entries[TargetItemMapServer[RepKey]].Int32Array.SetNum(Index + 1);
        }

        ServerData.Entries[TargetItemMapServer[RepKey]].Int32Array[Index] = NewNum;
        MarkTaskDataDirty(TargetItemMapServer[RepKey]);
        UTaskDataProvider::Get().ChangeTaskTargetDataFromItem(TargetItemMapServer[RepKey]);
    }

    void ChangeTargetWidgetVisiable(int32 RepKey, bool bIsShow)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeTargetWidgetVisiable");

        ServerData.Entries[TargetItemMapServer[RepKey]].bBoolParam0 = bIsShow;
        MarkTaskDataDirty(TargetItemMapServer[RepKey]);
        UTaskDataProvider::Get().ChangeTaskTargetDataFromItem(TargetItemMapServer[RepKey]);
    }

    void ChangeTaskTargetStr(int32 RepKey, int32 InStrKey)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeTaskTargetStr");

        ServerData.Entries[TargetItemMapServer[RepKey]].IntParam0 = InStrKey;
        MarkTaskDataDirty(TargetItemMapServer[RepKey]);
        UTaskDataProvider::Get().ChangeTaskTargetDataFromItem(TargetItemMapServer[RepKey]);
    }

    void ChangeTaskTargetWidgetType(int32 RepKey, TaskStateTreeType::ETaskProgressBarType InType)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeTaskTargetWidgetType");

        ServerData.Entries[TargetItemMapServer[RepKey]].BitParam2 = uint8(InType);
        MarkTaskDataDirty(TargetItemMapServer[RepKey]);
        UTaskDataProvider::Get().ChangeTaskTargetDataFromItem(TargetItemMapServer[RepKey]);
    }

    void ChangeTaskTargetWidgetTimeStyle(int32 RepKey, bool bIsRevert)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeTaskTargetWidgetType");

        ServerData.Entries[TargetItemMapServer[RepKey]].bBoolParam1 = bIsRevert;
        MarkTaskDataDirty(TargetItemMapServer[RepKey]);
        UTaskDataProvider::Get().ChangeTaskTargetDataFromItem(TargetItemMapServer[RepKey]);
    }

    void ChangeTaskTargetDescFormat(int32 RepKey, TArray<int32> Format)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeTaskTargetWidgetType");

        int32 Index = ServerData.Entries[TargetItemMapServer[RepKey]].Int32Array.FindIndex(NeonASCII);

        if (Index == -1)
        {
            ServerData.Entries[TargetItemMapServer[RepKey]].Int32Array.Add(NeonASCII);
            ServerData.Entries[TargetItemMapServer[RepKey]].Int32Array.Append(Format);
        }
        else
        {
            ServerData.Entries[TargetItemMapServer[RepKey]].Int32Array.SetNum(Index + 1);
            ServerData.Entries[TargetItemMapServer[RepKey]].Int32Array.Append(Format);
        }

        MarkTaskDataDirty(TargetItemMapServer[RepKey]);
        UTaskDataProvider::Get().ChangeTaskTargetDataFromItem(TargetItemMapServer[RepKey]);
    }

    void ResetCurrentTaskData(FGuid InGuid)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeServerTaskType");
        if (!TaskItemMap.Contains(InGuid))
        {
            Warning(n"LogStateTree", "UTaskGameStateComponent_ST::ChangeServerTaskType : if (!TaskItemMap.Contains(InGuid))");
            return;
        }

        ChangeServerTaskState(InGuid, TaskStateTreeType::ETaskState::Init);
        for (auto TargetRepID : ServerData.Entries[TaskItemMap[InGuid]].Int32Array)
        {
            ChangeServerTaskTargetState(TargetRepID, TaskStateTreeType::ETaskTargetState::Done);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnServerDataPostAdd(TArray<int> ChangedIndices, int FinalSize)
    {
        if (UTaskDataProvider::Get().TaskGameStateComponent == nullptr)
        {
            UTaskDataProvider::Get().SetTaskGameStateComponent(this);
        }

        for (auto NewIndex : ChangedIndices)
        {
            switch (ServerData.Entries[NewIndex].BitParam0)
            {
                case 0:
                    UTaskDataProvider::Get().CreateTaskTargetDataFromItem(NewIndex);
                    break;
                case 1:
                    UTaskDataProvider::Get().CreateTaskDataFromItem(NewIndex);
                    break;
            }
        }

        if (!UTaskDataProvider::Get().bFirstServerData)
        {
            UTaskDataProvider::Get().bFirstServerData = true;
            UTaskDataProvider::Get().TryClientGetAllPOIIndex();
            UTaskDataProvider::Get().TryTaskLogin();
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnServerDataPostChange(TArray<int> ChangedIndices, int FinalSize)
    {
        for (auto NewIndex : ChangedIndices)
        {
            switch (ServerData.Entries[NewIndex].BitParam0)
            {
                case 0:
                    UTaskDataProvider::Get().ChangeTaskTargetDataFromItem(NewIndex);
                    break;
                case 1:
                    UTaskDataProvider::Get().ChangeTaskDataFromItem(NewIndex);
                    break;
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnServerDataPostReplicated()
    {

    }

    //   结算 start ============================================

    UFUNCTION()
    void StartTaskTime()
    {
        Log("ST-StartTaskTime_Server");
        bool bHasInit = TaskUtil::GetFlag(ESTTaskFlagEnum::InitStartTaskTime);
        if(!bHasInit)
        {
            ResetCountData();
            bool bSet = SetGameOverTime();
            if(bSet)
            {
                TaskCountData.bDoingTask = true;
                TaskUtil::SetFlag(ESTTaskFlagEnum::InitStartTaskTime,true);
            }
        }
    }

    UFUNCTION()
    bool SetGameOverTime()
    {
        bool bBackData = false;
        FTaskLevelDesc_ST LevelData ;
        bool bHas = UTaskDataProvider::Get().GetLevelDataRef(LevelData);
        if(bHas)
        {
            bPendingTimeOverWaitingEvac = false;
            PendingTimeOverDeadlineServerTime = 0;
            TaskCountData.GameOverTime =  TaskUtil::GetServerTime() + LevelData.TotalTime;
            TaskCountData.GameStartTime = TaskUtil::GetServerTime();
            TaskCountData.GamePullUpTimeStamp = MarkUtil::GetLocalServerTime();
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_TaskStart,TaskCountData);
            InitLeftTimeMsg();
            bBackData = true;
        }
        return bBackData;
    }

    UFUNCTION()
    int64 GetGameOverTime()
    {
        //Print(f"{this.TaskCountData.GameOverTime}");
        if (bPendingTimeOverWaitingEvac && PendingTimeOverDeadlineServerTime > 0)
        {
            return PendingTimeOverDeadlineServerTime;
        }
        return TaskCountData.GameOverTime;
    }

    UFUNCTION()
    float GetMainLineTaskDoneRate()
    {
        float BackData = 0;
        float TotalNum = 0;
        float DoneNum = 0;
        for(auto KeyValue : UTaskDataProvider::Get().TaskList)
        {
            
            TaskStateTreeType::UTaskData_ST& TaskData = KeyValue.GetValue();
            if(TaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
            {
                TotalNum = TotalNum + 1;
                if(FinishTasksId.Contains(TaskData.TaskId))
                {
                    DoneNum = DoneNum + 1;
                }
            }
            
        }
        if(TotalNum > 0)
        {
            BackData = DoneNum / TotalNum;
        }else
        {
            BackData = 1;
        }
        return BackData;
    }


    UFUNCTION()
    float GetBranchTaskDoneRate()
    {
        float BackData = 0;
        float TotalNum = 0;
        float DoneNum = 0;
        for(auto KeyValue : UTaskDataProvider::Get().TaskList)
        {
            TotalNum = TotalNum + 1;
            TaskStateTreeType::UTaskData_ST& TaskData = KeyValue.GetValue();
            if(TaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::Branch)
            {
                TotalNum = TotalNum + 1;
                if(FinishTasksId.Contains(TaskData.TaskId))
                {
                    DoneNum = DoneNum + 1;
                }
            }   
        }
        if(TotalNum > 0)
        {
            if(DoneNum == 1 )
            {
                BackData = 0.25;
            }else if(DoneNum == 2 )
            {
                BackData = 0.5;
            }else if(DoneNum == 3 )
            {
                BackData = 0.75;
            }else if(DoneNum >= 4)
            {
                BackData = 1;
            }
            //BackData = DoneNum / TotalNum;
        }else
        {
            BackData = 1;
        }
        return BackData;
    }

    UFUNCTION()
    int32 GetTaskScore()
    {
        UTaskTableMgr  TableMgr = UTaskTableMgr::Get();
        int32 BackData = 0;
        float N1 = GetMainLineTaskDoneRate() * TableMgr.GetTaskScoreDescByKey(ETaskScoreType::MainLine);
        float N2 = GetBranchTaskDoneRate() * TableMgr.GetTaskScoreDescByKey(ETaskScoreType::Branch);

        EGameDifficultyLevel GameDifficultyLevel = Neon::GetGameDifficultyLevel();
        FTaskScoreKill TaskScoreKill;
        bool bHas = TableMgr.GetTaskScoreKillByKey(GameDifficultyLevel,TaskScoreKill);
        int32 KillNum = TaskCountData.TotalKillMonster;
        float N3 = 0;
        if(bHas)
        {
            if(KillNum >= TaskScoreKill.MonsterNum)
            {
                N3 = TableMgr.GetTaskScoreDescByKey(ETaskScoreType::Kill);
            }
        }
        
        int32 TotalDeathNum = TaskCountData.TotalDeathNum;
        float N4 = TableMgr.GetTaskScoreExtraByKey(TotalDeathNum);
        Log(f"GetTaskScore{N1},{N2},{N3},{N4}");
        BackData = Math::FloorToInt( N1 + N2 + N3 + N4);
        return BackData;
    }

    UFUNCTION()
    void SetTotalKillMonster(int32 TotalKillMonster)
    {
        TaskCountData.TotalKillMonster = TotalKillMonster;
    }
    
    UFUNCTION()
    int32 GetTotalDeathNum()
    {
        return TaskCountData.TotalDeathNum;
    }

    UFUNCTION()
    void SetTotalDeathNum(int32 TotalDeathNum)
    {
        TaskCountData.TotalDeathNum = TotalDeathNum;
    }

    UFUNCTION()
    void AllPlayerOnDeath(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        UTaskServerMgr TaskServerMgr = UTaskServerMgr::Get();
        if(TaskServerMgr == nullptr) return;
        bool bHasInit = TaskUtil::GetFlag(ESTTaskFlagEnum::InitStartTaskTime);
        if(bHasInit)
        {
            EndTaskServer(EGameOverReson::PLAYERDEATH);
        }
    }

    UFUNCTION()
    void OnDeathStarted(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        AActor Oer = GetOwner();
        bool bIsNetModeClient = Neon::ActorIsNetModeClient(Oer);
        if(!bIsNetModeClient)
        {
            TaskCountData.TotalDeathNum = TaskCountData.TotalDeathNum + 1;

            ALyraCharacter Character = Cast<ALyraCharacter>(Message.Instigator);
            if(Character != nullptr)
            {
                ALyraPlayerState PlayerState = Character.GetLyraPlayerState();
                if(PlayerState != nullptr)
                {
                    int64 PlayerUID = PlayerState.GetPlayerUID();
                    if(TaskCountData.PlayerDeathList.Contains(PlayerUID))
                    {
                        TaskCountData.PlayerDeathList[PlayerUID]  = TaskCountData.PlayerDeathList[PlayerUID] + 1;
                    }else
                    {
                        TaskCountData.PlayerDeathList.Add(PlayerUID,1);
                    }
                }
            }
        }
    }

    UFUNCTION()
    void TaskKillMonster(FGameplayTag GameTag,FLyraLocationActorBaseParam& Param)
    {
        Log(f"TaskKillMonster{Param.ActorTarget}");
        if(Param.ActorTarget != nullptr)
        {
            int64 PlayerUID = 0;     
            if(Param.DamageContext.Instigator != nullptr)
            {
                ALyraCharacter Character = Cast<ALyraCharacter>(Param.DamageContext.Instigator.Get());
                if(Character != nullptr)
                {
                    ALyraPlayerState PlayerState = Character.GetLyraPlayerState();
                    if(PlayerState != nullptr)
                    {
                        PlayerUID = PlayerState.GetPlayerUID();
                        if(TaskCountData.PlayerKillList.Contains(PlayerUID))
                        {
                            TaskCountData.PlayerKillList[PlayerUID]  = TaskCountData.PlayerKillList[PlayerUID] + 1;
                        }else
                        {
                            TaskCountData.PlayerKillList.Add(PlayerUID,1);
                        }
                    }
                }
            }

            int32 KillNum = TaskCountData.TotalKillMonster;
            SetTotalKillMonster(KillNum + 1);
            
            // ANeonAICharacter Monster = Cast<ANeonAICharacter>(Param.ActorTarget);
            // if(Monster != nullptr)
            // {
            //     if(Monster.ActorId > 0)
            //     {
            //         SetTaskScoreKill(Monster.ActorId);
            //     }
            // }
        }
    }

    UFUNCTION()
    void KillSceneDestroyable(FGameplayTag GameTag, FLyraLocationActorBaseParam& Param)
    {
        Log("KillSceneDestroyable");
        if(Param.Target != nullptr || Param.ActorTarget != nullptr)
        {

            int64 PlayerUID = 0;
            if(Param.DamageContext.Instigator != nullptr)
            {
                ALyraCharacter Character = Cast<ALyraCharacter>(Param.DamageContext.Instigator.Get());
                if(Character != nullptr)
                {
                    ALyraPlayerState PlayerState = Character.GetLyraPlayerState();
                    if(PlayerState != nullptr)
                    {
                        PlayerUID = PlayerState.GetPlayerUID();
                        if(TaskCountData.PlayerKillList.Contains(PlayerUID))
                        {
                            TaskCountData.PlayerKillList[PlayerUID]  = TaskCountData.PlayerKillList[PlayerUID] + 1;
                        }else
                        {
                            TaskCountData.PlayerKillList.Add(PlayerUID,1);
                        }
                    }
                }
            }

            int32 KillNum = TaskCountData.TotalKillMonster;
            SetTotalKillMonster(KillNum + 1);

            // if(Param.Target .ActorId > 0)
            // {
            //     SetTaskScoreKill(Param.Target.ActorId);
            // }
        }
    }

    UFUNCTION()
    void OnAICharacterDead(ANeonCharacterBase Character, FGameplayTag Type, int32 TypeId)
    {
        Log(n"LogStateTree", "UTaskGameStateComponent_ST::OnAICharacterDead");
        if(!IsValid(Character))
        {
            Error(n"LogStateTree", f"ANeonCharacterBase is InValid! And TypeId : {String::Conv_IntToString(TypeId)}");
            return;
        }

        FTaskMessageStruct TaskMsgParamData;
        TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(Character);
        TaskMsgParamData.ItemActorId = TypeId;
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(Character, GameplayTags::Event_StateTree_Item_KillAICharacter, TaskMsgParamData);
    }

    void SetTaskScoreKill(int32 ActorId)
    {
        UTaskTableMgr  TableMgr = UTaskTableMgr::Get();
        EGameDifficultyLevel GameDifficultyLevel = Neon::GetGameDifficultyLevel();
        FTaskScoreKill TaskScoreKill;
        bool bHas = TableMgr.GetTaskScoreKillByKey(GameDifficultyLevel,TaskScoreKill);
        if(bHas)
        {
            if(TaskScoreKill.MonsterId == ActorId)
            {
                int32 KillNum = TaskCountData.TotalKillMonster;
                SetTotalKillMonster(KillNum + 1);
            }
        }

    }

    UFUNCTION()
    void EndTaskServer(EGameOverReson Reason)
    {
        bPendingTimeOverWaitingEvac = false;

        TaskCountData.TaskScore = BagUtil::GetSharedBagTotalValue(Reason);//GetTaskScore();BagUtil::GetCurRoundTotalValue(M_PlayerUID,Reason);
        TaskCountData.Reason = Reason;
        
        FTaskOverMsg TaskOverMsg;
        TaskOverMsg.Reson = Reason;
        TaskOverMsg.Score = TaskCountData.TaskScore;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_ServerEndTask,TaskOverMsg);
        UTaskMgr::Get().Server_EndHallTask(TaskOverMsg);

        if(TaskCountData.bDoingTask)
        {
            EndTask_NetMulticast(Reason);
        }
        TaskCountData.bDoingTask = false;
        TaskUtil::SetFlag(ESTTaskFlagEnum::InitStartTaskTime,false);
        UBILogMgr::Get().Server_PlayerSendTaskEndLog();

        //DS结算物品带出GameSvr
        auto TaskSettlementMgr = UTaskSettlementMgr::Get();
        TaskSettlementMgr.HandlerDSTaskEnd(Reason, TaskCountData);
    }


    UFUNCTION()
    void ResetCountData()
    {
        TaskCountData.ResetData();
    }


    UFUNCTION(NetMulticast)
    void EndTask_NetMulticast(EGameOverReson Reason)
    {
        if(bIsInClient)
        {
            UTaskDataProvider::Get().NTFTaskEnd(int32(Reason));
        }
        Log("EndTask_NetMulticast");
    }

    UFUNCTION()
    void SubmitRes_ST(FGameplayTag GameTag, FTaskMessageStruct InMsg)
    {
        FTaskLineDesc_ST TaskLineDesc;
        if (!UTaskDataProvider::Get().GetTaskLineDesc(TaskLineDesc))
        {
            Error(n"LogStateTree", "UTaskGameStateComponent_ST::SubmitRes_ST : if (!UTaskDataProvider::Get().GetTaskLineDesc(TaskLineDesc))");
            return;
        }

        if(TaskLineDesc.EndTask.Contains(UTaskDataProvider::Get().TaskList[InMsg.TaskActorId].TaskId))
        {
            EndTaskServer(EGameOverReson::WIN);
        }
    }

    void InitLeftTimeMsg()
    {
        TaskCountData.TaskLeftTimeMsgData.Empty();
        FTaskLevelDesc_ST InLevelData;
        bool bHas = UTaskDataProvider::Get().GetLevelDataRef(InLevelData);
        if(bHas)
        {
            if(!InLevelData.MsgTimeList.IsEmpty())
            {
                for(int32 i = 0 ;i < InLevelData.MsgTimeList.Num() ; i++)
                {
                    FTaskMsgTimeData& Lt = InLevelData.MsgTimeList[i];
                    TaskStateTreeType::FTaskLeftTimeMsgData MsgData;
                    MsgData.LeftTime = Lt.LeftTime;
                    MsgData.ShowTime = Lt.ShowTime;
                    MsgData.MsgText = ViewUtil::GetCodeText("TaskTimeMsg");
                    MsgData.bHasDone = false;
                    if( i == InLevelData.MsgTimeList.Num() -1 )
                    {
                        MsgData.MsgType = TaskStateTreeType::ELeftTimeMsgType::TIP2;
                    }else
                    {
                        MsgData.MsgType = TaskStateTreeType::ELeftTimeMsgType::TIP1;
                    }
                    TaskCountData.TaskLeftTimeMsgData.Add(MsgData);
                }
            }
        }
    }

    void CheckShowMsgTip()
    {
        if(!TaskCountData.TaskLeftTimeMsgData.IsEmpty())
        {
            for(int32 i = 0 ;i < TaskCountData.TaskLeftTimeMsgData.Num() ; i++)
            {
                TaskStateTreeType::FTaskLeftTimeMsgData& MsgData = TaskCountData.TaskLeftTimeMsgData[i];
                int64 LeftTime =  TaskCountData.GameOverTime - TaskUtil::GetServerTime();
                if(LeftTime < 0 )
                {
                    LeftTime = 0;
                }
                if(MsgData.LeftTime >= LeftTime && !MsgData.bHasDone)
                {
                    MsgData.bHasDone = true;
                    ShowTaskLeftTimeMsgTips_NetMulticast(MsgData);
                }
            }
        }
    }

    UFUNCTION(NetMulticast)
    void ShowTaskLeftTimeMsgTips_NetMulticast(TaskStateTreeType::FTaskLeftTimeMsgData MsgData)
    {
        Log(f"ShowTaskLeftTimeMsgTips_NetMulticast:{MsgData.LeftTime},{MsgData.MsgType}");
        if(bIsClient)
        {
            auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
            if(MsgData.MsgType == TaskStateTreeType::ELeftTimeMsgType::TIP1)
            {
                auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::TaskTimeMsgTip1);
                auto WndData = Cast<UTaskTimeMsgTipData>(CreatedWndData);
                WndData.MsgData = MsgData;
                WndData.WndName = GameMainWndName::TaskTimeMsgTip1;

                FHudUIConfig UIConfig;
                UIConfig.ListenerObject = this;
                //UIConfig.ShowFuncName = n"ShowTaskTimeMsgTip1";
                //UIConfig.HideFuncName = n"HideTaskTimeMsgTip1";
                ViewUtil::ShowHudTipWnd(GameMainWndName::TaskTimeMsgTip1, UIConfig);

            }else if(MsgData.MsgType == TaskStateTreeType::ELeftTimeMsgType::TIP2)
            {
                
                auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::TaskTimeMsgTip2);
                auto WndData = Cast<UTaskTimeMsgTipData>(CreatedWndData);
                WndData.MsgData = MsgData;
                WndData.WndName = GameMainWndName::TaskTimeMsgTip2;

                FHudUIConfig UIConfig;
                UIConfig.ListenerObject = this;
                //UIConfig.ShowFuncName = n"ShowTaskTimeMsgTip2";
                //UIConfig.HideFuncName = n"HideTaskTimeMsgTip2";
                ViewUtil::ShowHudTipWnd(GameMainWndName::TaskTimeMsgTip2, UIConfig);
            }
        }
    }

    UFUNCTION()
    void ShowTaskTimeMsgTip1()
    {
        ViewUtil::ShowWnd(GameMainWndName::TaskTimeMsgTip1);
    }

    UFUNCTION()
    void HideTaskTimeMsgTip1()
    {
        ViewUtil::HideHudTipWnd(GameMainWndName::TaskTimeMsgTip1);
    }


    UFUNCTION()
    void ShowTaskTimeMsgTip2()
    {
        ViewUtil::ShowWnd(GameMainWndName::TaskTimeMsgTip2);
    }

    UFUNCTION()
    void HideTaskTimeMsgTip2()
    {
        ViewUtil::HideHudTipWnd(GameMainWndName::TaskTimeMsgTip2);
    }

    UFUNCTION(NetMulticast)
    void ShowCommonTips_NetMulticast(FText TaskItemMsg)
    {
        Log(f"ShowCommonTips_NetMulticast:{TaskItemMsg}");
        ClientGameUitls::ShowCommonTips(TaskItemMsg);
    }

    UFUNCTION(NetMulticast)
    void PlaySoundEvent_NetMulticast(FString Path)
    {
        Log(f"PlaySoundEvent_NetMulticast:{Path}");
        if(!Path.IsEmpty())
        {
            UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, Path));
            AkGameplay::PostEvent(Event, nullptr, 0);
        }
    }

    UFUNCTION()
    void OnEvacMiniGameSuccess(FGameplayTag GameTag, FTaskMessageStruct InMsg)
    {
        // 仅在服务端执行逻辑清理
        if (bIsInClient) return;    

        if (bLock)
        {
           NotifyAllEvacTasksUpdate();
           return; 
        }

        // 如果栈内只有一个或没有任务，则无需清理
        if (SuspendedTaskStack.Num() <= 1) return;

        // 1. 获取当前通关的任务ID（即栈顶任务 
        int32 TopTaskId = SuspendedTaskStack.Last();

        // 2. 遍历栈，将除了当前通关任务（栈顶）以外的所有任务移出
        for (int32 i = SuspendedTaskStack.Num() - 2; i >= 0; --i)
        {
            int32 TaskIdToRemove = SuspendedTaskStack[i];

            // 从场景主线任务集合中移除 
            if (AllMainTasksId.Contains(TaskIdToRemove))
            {
                AllMainTasksId.Remove(TaskIdToRemove);
                Log(n"LogStateTree", f"Task {TaskIdToRemove} removed from AllMainTasksId.");
            }
        }

        // 3. 更新撤离任务栈，仅保留当前的栈顶任务 
        SuspendedTaskStack.Empty();
        SuspendedTaskStack.Add(TopTaskId);

        // 4. 通知所有撤离任务更新（刷新UI 
        NotifyAllEvacTasksUpdate();
        bLock = true;
    }

    //   结算 end ============================================
}
