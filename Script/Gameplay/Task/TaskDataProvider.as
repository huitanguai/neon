// 除了静态数据（如FTaskDesc_ST、FTaskTargetDesc_ST），其他数据会在重连时动态还原，或者在线被填充。
// 相关网络同步数据存放于UTaskGameStateComponent_ST，但原则上任何模块不应该读取该对象的值。
// 所有数据应该从该类获取，如类名，数据提供者，这是一个在玩家端(判定方式参考GetPlayerIsStandaloneOrAutonomousProxy)有效的数据类。
class UTaskDataProvider : UScriptWorldSubsystem
{
    UPROPERTY()
    TMap<FGuid, TaskStateTreeType::UTaskData_ST> TaskList;

    UPROPERTY()
    TMap<FGuid, int32> TaskGUID2POIID;

    UPROPERTY()
    UTaskGameStateComponent_ST TaskGameStateComponent;

    UPROPERTY()
    TMap<FGuid, AScriptStateTreeStartActor> TaskActorList;

    UPROPERTY()
    TMap<uint8, FGuid> TargetIndexToTaskGuid;

    // 所有任务Actor（不一定已经初始化完毕，网络通道建立并且beginplay执行后会加入TaskActorList）
    TArray<AScriptStateTreeStartActor> AllTaskActor;

    // 不要直接拿，LevelData会懒加载，只会在第一次拿的时候加载，请调用GetLevelDataRef。
    FTaskLevelDesc_ST LevelData;

    // 服务端专用
    TMap<FGuid,bool> PauseAISpawnPatrolActorList; 
    
    TMap<ESTTaskFlagEnum,bool> TaskFlagList;
    FTimerHandle TimeHandle;
    ETaskStage TaskStage = ETaskStage::Other;

    // 待播放的队列
    TArray<TaskStateTreeType::FTaskFinishBannerData> FinishBannerDatas;
    // 当前是否正在显示 tip
    bool bIsBannerPlaying = false;
    // 8s 强制清理保底定时器
    FTimerHandle BannerSafetyTimerHandle;

    bool bShouldRestoreData = false;
    bool bFirstServerData = false;

    // 客户端首次还原任务数据完成
    bool bRestoreComplete = false;
    // 服务端构建依赖图完成，并且初始接取了任务
    bool bServerTaskBuildDependenceComplete = false;

    bool bIsInClient = true;

    void GetAllTaskActor()
    {
        if (!AllTaskActor.IsEmpty())
        {
            return;
        }

        TArray<AActor> TempActors;
        Gameplay::GetAllActorsOfClass(AScriptStateTreeStartActor.Get(), TempActors);
        UTaskTableMgr TaskTableMgr = UTaskTableMgr::Get();
        if (!IsValid(TaskTableMgr))
        {
            return;
        }

        for (auto It : TempActors)
        {
            auto TaskActor = Cast<AScriptStateTreeStartActor>(It);
            TaskStateTreeType::FTaskDesc_ST OutTaskDesc;
            if (!TaskTableMgr.GetTaskDescCfgDataByKey_ST(TaskActor.GetTaskId(), OutTaskDesc))
            {
                Warning(n"LogStateTree", "UTaskDataProvider::GetAllTaskActor : if (!TaskTableMgr.GetTaskDescCfgDataByKey_ST(TaskActor.GetTaskId(), OutTaskDesc))");
                continue;
            }
            AllTaskActor.Add(TaskActor);
        }
    }

    bool GetLevelDataRef(FTaskLevelDesc_ST& InLevelData)
    {
        if (LevelData.ID >  0)
        {
            InLevelData = LevelData;
            return true;
        }

        UWorld World = GetWorld();
        UTaskTableMgr TableMgr = UTaskTableMgr::Get();
        if(World == nullptr || TableMgr == nullptr)
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetLevelDataRef : if(World == nullptr || TableMgr == nullptr)");
            return false;
        }

        auto GameState = Cast<ALyraGameState>(World.GetGameState());
        if (!IsValid(GameState))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetLevelDataRef : if (!IsValid(GameState))");
            return false;
        }

        if (!TableMgr.GetTaskLevelDescCfgDataByKey_ST(GameState.GetTaskLineID(), LevelData))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetLevelDataRef : if (!TableMgr.GetTaskLevelDescCfgDataByKey_ST(LyraWorldSettings.TaskLevelId, LevelData))");
            return false;
        }

        InLevelData = LevelData;

        return true;
    }

    bool GetTaskLineDesc(FTaskLineDesc_ST& OutTaskLineDesc)
    {
        UWorld World = GetWorld();
        UTaskTableMgr TableMgr = UTaskTableMgr::Get();
        if(World == nullptr || TableMgr == nullptr)
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetTaskLineDesc : if(World == nullptr || TableMgr == nullptr)");
            return false;
        }

        ALyraWorldSettings LyraWorldSettings = Cast<ALyraWorldSettings>(World.GetWorldSettings());
        if (!IsValid(LyraWorldSettings))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetTaskLineDesc : if (!IsValid(LyraWorldSettings))");
            return false;
        }

        auto GameState = Cast<ALyraGameState>(World.GetGameState());
        if (!IsValid(GameState))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetTaskLineDesc : if (!IsValid(GameState))");
            return false;
        }

        if (LyraWorldSettings.ModeMapDifficultID > 0)
        {
            if (!TableMgr.GetTaskLineDescCfgDataByKey(UNeonPCGSpawnSubsystem::Get().TaskLineID, OutTaskLineDesc))
            {
                Warning(n"LogStateTree", "UTaskDataProvider::GetTaskLineDesc : if (!TableMgr.GetTaskLineDescCfgDataByKey(PCGComponent.TaskLineID, OutTaskLineDesc))");
                return false;
            }
        }
        else
        {
            if (!TableMgr.GetTaskLevelDescCfgDataByKey_ST(GameState.GetTaskLineID(), LevelData))
            {
                Warning(n"LogStateTree", "UTaskDataProvider::GetTaskLineDesc : if (!TableMgr.GetTaskLevelDescCfgDataByKey_ST(LyraWorldSettings.TaskLevelId, LevelData))");
                return false;
            }

            if (!TableMgr.GetTaskLineDescCfgDataByKey(GameState.GetTaskLineID(), OutTaskLineDesc))
            {
                Warning(n"LogStateTree", "UTaskDataProvider::GetTaskLineDesc : if (!TableMgr.GetTaskLineDescCfgDataByKey(GameState.GetTaskLineID(), TaskLineDesc))");
                return false;
            }
        }

        return true;
    }

    bool IsPCGMap()
    {
        UWorld World = GetWorld();
        if(World == nullptr)
        {
            Warning(n"LogStateTree", "UTaskDataProvider::IsPCGMap : if(World == nullptr)");
            return false;
        }

        ALyraWorldSettings LyraWorldSettings = Cast<ALyraWorldSettings>(World.GetWorldSettings());
        if (!IsValid(LyraWorldSettings))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::IsPCGMap : if (!IsValid(LyraWorldSettings))");
            return false;
        }

        return LyraWorldSettings.ModeMapDifficultID > 0;
    }

    void SetTaskGameStateComponent(UTaskGameStateComponent_ST InComp)
    {
        bIsInClient = Neon::ActorIsNetModeClient(InComp.GetOwner());
        TaskGameStateComponent = InComp;
        PauseAISpawnPatrolActorList.Empty();
        GetAllTaskActor();

        if (bIsInClient)
        {
            return;
        }

        TaskGameStateComponent.GetAllCfgMainTaskId();
        TaskGameStateComponent.GetAllCfgLeaveTaskId();

        for (auto It : TaskActorList)
        {
            if (!IsValid(It.GetValue()))
            {
                continue;
            }

            It.GetValue().TryRegisterTask();
        }
    }

    UTaskGameStateComponent_ST GetTaskGameStateComponent()
    {
        return TaskGameStateComponent;
    }

    TaskStateTreeType::UTaskData_ST GetTaskData(FGuid InGuid)
    {
        if (!HasTaskData_ST(InGuid))
        {
            return nullptr;
        }

        return TaskList[InGuid];
    }

    bool HasTaskData_ST(FGuid InGuid)
    {
        return TaskList.Contains(InGuid);
    }

    TaskStateTreeType::UTaskData_ST& GetTaskDataRef(FGuid InGuid)
    {
        return TaskList[InGuid];
    }

    UFUNCTION()
    void RegisterTaskInfo(FGuid InGuid, int32 InTaskId)
    {
        Log(n"LogStateTree", "UTaskDataProvider::RegisterTaskInfo");
        if (HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::RegisterTaskInfo : if (!HasTaskData_ST(InGuid))");
            return;
        }

        int32 Index = GetTaskGameStateComponent().CreateServerData_ST(InGuid, InTaskId);
        if (Index < 0)
        {
            Error(n"LogStateTree", "UTaskDataProvider::RegisterTaskInfo : if (Index == -1)");
            return;
        }
        CreateTaskDataFromItem(Index);
    }

    UFUNCTION()
    int32 RegisterTaskTargetInfo(FGuid InGuid, FTaskTargetCfgParams InTargetParam)
    {
        Log(n"LogStateTree", "UTaskDataProvider::RegisterTaskTargetInfo");
        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::RegisterTaskTargetInfo : if (!HasTaskData_ST(InGuid))");
            return -1;
        }

        int32 Index = GetTaskGameStateComponent().CreateTargetServerData_ST(InGuid, InTargetParam);
        return CreateTaskTargetDataFromItem(Index);
    }

    UFUNCTION()
    void RestoreTaskData()
    {
        Log(n"LogStateTree", "UTaskDataProvider::RestoreTaskData");
        bRestoreComplete = true;
        FTaskMessageStruct EmptyTaskMsgStruct;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_StateTree_Task_TaskReconnect, EmptyTaskMsgStruct);
    }

    void CreateTaskDataFromItem(int32 Index)
    {
        Log(n"LogStateTree", "UTaskDataProvider::CreateTaskDataFromItem");
        auto InServerData = GetTaskGameStateComponent().ServerData.Entries[Index];
        TaskStateTreeType::UTaskData_ST OutTaskData = TaskStateTreeType::UTaskData_ST();
        TaskStateTreeType::FTaskDesc_ST PeddingAcceptTaskDesc = CreateTaskDesc(InServerData.IntParam0);
        if (!PeddingAcceptTaskDesc.IsValid())
        {
            Warning(n"LogStateTree", "UTaskDataProvider::CreateTaskDataFromItem : if (!PeddingAcceptTaskDesc.IsValid())");
            return;
        }

        OutTaskData.TaskActorServerLocation = FVector(InServerData.DoubleParam0, InServerData.DoubleParam1, InServerData.DoubleParam2);
        OutTaskData.TaskId                  = InServerData.IntParam0;
        OutTaskData.OwnerTaskContextActor   = InServerData.Guid;
        OutTaskData.TaskConfig              = PeddingAcceptTaskDesc;
        OutTaskData.TaskState               = TaskStateTreeType::ETaskState(InServerData.BitParam1);
        OutTaskData.RuntimeTaskType         = TaskStateTreeType::ETaskType(InServerData.BitParam2);

        OutTaskData.TaskWidgetData          = TaskStateTreeType::FTaskWidgetData_ST();

        TaskList.Add(InServerData.Guid, OutTaskData);
    }

    int32 CreateTaskTargetDataFromItem(int32 Index)
    {
        Log(n"LogStateTree", "UTaskDataProvider::CreateTaskTargetDataFromItem");
        auto InServerData = GetTaskGameStateComponent().ServerData.Entries[Index];
        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InServerData.Guid);
        TaskStateTreeType::UTaskTarget_ST OutTaskTargetData = TaskStateTreeType::UTaskTarget_ST();

        OutTaskTargetData.TargetIndex = TaskData.TargetDatas.Num();
        OutTaskTargetData.RepKey = GetTaskGameStateComponent().GetItemReplicationID(Index);
        GetTaskGameStateComponent().TargetRepIDToIndex.Add(OutTaskTargetData.RepKey, OutTaskTargetData.TargetIndex);
        OutTaskTargetData.Desc = NeonL10N::GetCodeText(String::Conv_IntToString(InServerData.IntParam0));
        OutTaskTargetData.TargetState = TaskStateTreeType::ETaskTargetState(InServerData.BitParam1);
        OutTaskTargetData.TargetStateParams = InServerData.Int32Array;
        TaskData.TargetDatas.Add(OutTaskTargetData);

        TaskStateTreeType::FTaskTargetWidgetData_ST TaskTargetWidgetData = TaskStateTreeType::FTaskTargetWidgetData_ST();
        TaskTargetWidgetData.BarType = TaskStateTreeType::ETaskProgressBarType(InServerData.BitParam2);
        TaskTargetWidgetData.bIsShow = InServerData.bBoolParam0;
        TaskTargetWidgetData.bRevertTime = InServerData.bBoolParam1;
        TaskTargetWidgetData.bFormatFromDT  = InServerData.bBoolParam2;
        if (TaskTargetWidgetData.BarType == TaskStateTreeType::ETaskProgressBarType::Formatting)
        {
            TArray<int32> FormatNum;
            bool bFindedPlayceHolder = false;

            for (auto It : OutTaskTargetData.TargetStateParams)
            {
                if (It == GetTaskGameStateComponent().NeonASCII)
                {
                    bFindedPlayceHolder = true;
                    continue;
                }

                if (bFindedPlayceHolder)
                {
                    FormatNum.Add(It);
                }
            }

            TArray<FFormatArgumentValue> Args;
            for (auto It : FormatNum)
            {
                if (TaskTargetWidgetData.bFormatFromDT)
                {
                    Args.Add(FFormatArgumentValue(NeonL10N::GetCodeText(String::Conv_IntToString(It))));
                }
                else
                {
                    Args.Add(FFormatArgumentValue(FText::FromString(String::Conv_IntToString(It))));
                }
            }
            OutTaskTargetData.Desc = FText::Format(OutTaskTargetData.Desc, Args);
        }
        TaskData.TaskWidgetData.TargetWidgetDatas.Add(TaskTargetWidgetData);

        return OutTaskTargetData.TargetIndex;
    }

    void ChangeTaskDataFromItem(int32 Index)
    {
        Log(n"LogStateTree", "UTaskDataProvider::ChangeTaskDataFromItem");
        auto InServerData = GetTaskGameStateComponent().ServerData.Entries[Index];
        if (!HasTaskData_ST(InServerData.Guid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskDataFromItem : if (!HasTaskData_ST(InServerData.Guid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST OutTaskData = GetTaskDataRef(InServerData.Guid);
        auto OldTaskState                   = OutTaskData.TaskState;
        OutTaskData.TaskState               = TaskStateTreeType::ETaskState(InServerData.BitParam1);

        FGameplayTag InTag = GameplayTags::Event_StateTree_Task_TaskInfoChange;
        FTaskMessageStruct InStruct;
        InStruct.TaskActorId = OutTaskData.OwnerTaskContextActor;

        Log(n"LogStateTree", f"ChangeTaskState TaskId{String::Conv_IntToString(OutTaskData.TaskId)} : From {String::Conv_IntToString(uint8(OldTaskState))} To {String::Conv_IntToString(uint8(OutTaskData.TaskState))}"); // NT

        if (OutTaskData.TaskState == TaskStateTreeType::ETaskState::Accept)
        {
            if (OldTaskState == TaskStateTreeType::ETaskState::Init)
            {
                InTag = GameplayTags::Event_StateTree_Task_AcceptTask;
            }
            else
            {
                InTag = GameplayTags::Event_StateTree_Task_TaskActiveUpdate;
            }
        }
        else if (OutTaskData.TaskState == TaskStateTreeType::ETaskState::Active
            && OldTaskState != TaskStateTreeType::ETaskState::Active)
        {
            if (OldTaskState == TaskStateTreeType::ETaskState::Init)
            {
                if (bIsInClient && bRestoreComplete)
                {
                    InTag = GameplayTags::Event_StateTree_Task_AcceptTask;
                    UTaskDataProvider::Get().SendToAll(InTag, InStruct);
                }
            }
            InTag = GameplayTags::Event_StateTree_Task_TaskActiveUpdate;
        }
        else if (OutTaskData.TaskState == TaskStateTreeType::ETaskState::Done
            && OldTaskState != TaskStateTreeType::ETaskState::Done)
        {
            InTag = GameplayTags::Event_StateTree_Task_TaskSubmit;
            UTaskDataProvider::Get().SubmitTaskInternal(InServerData.Guid);
        }
        else
        {
            InTag = GameplayTags::Event_StateTree_Task_TaskInfoChange;
        }

        if (!bIsInClient || bRestoreComplete)
        {
            UTaskDataProvider::Get().SendToAll(InTag, InStruct);
        }
    }

    void ChangeTaskTargetDataFromItem(int32 Index)
    {
        Log(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetDataFromItem");
        auto InServerData = GetTaskGameStateComponent().ServerData.Entries[Index];
        if (!HasTaskData_ST(InServerData.Guid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskDataFromItem : if (!HasTaskData_ST(InServerData.Guid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST OutTaskData = GetTaskDataRef(InServerData.Guid);
        Log(n"LogStateTree", f"UTaskDataProvider::ChangeTaskTargetDataFromItem Begin\t: TaskId {String::Conv_IntToString(OutTaskData.TaskId)}");
        TaskStateTreeType::UTaskTarget_ST OutTaskTargetData = OutTaskData.TargetDatas[GetTaskGameStateComponent().TargetRepIDToIndex[GetTaskGameStateComponent().GetItemReplicationID(Index)]];

        OutTaskTargetData.Desc = NeonL10N::GetCodeText(String::Conv_IntToString(InServerData.IntParam0));
        OutTaskTargetData.TargetState = TaskStateTreeType::ETaskTargetState(InServerData.BitParam1);
        OutTaskTargetData.TargetStateParams = InServerData.Int32Array;

        OutTaskData.TaskWidgetData.TargetWidgetDatas[GetTaskGameStateComponent().TargetRepIDToIndex[GetTaskGameStateComponent().GetItemReplicationID(Index)]].BarType = TaskStateTreeType::ETaskProgressBarType(InServerData.BitParam2);
        OutTaskData.TaskWidgetData.TargetWidgetDatas[GetTaskGameStateComponent().TargetRepIDToIndex[GetTaskGameStateComponent().GetItemReplicationID(Index)]].bIsShow = InServerData.bBoolParam0;
        OutTaskData.TaskWidgetData.TargetWidgetDatas[GetTaskGameStateComponent().TargetRepIDToIndex[GetTaskGameStateComponent().GetItemReplicationID(Index)]].bRevertTime = InServerData.bBoolParam1;
        OutTaskData.TaskWidgetData.TargetWidgetDatas[GetTaskGameStateComponent().TargetRepIDToIndex[GetTaskGameStateComponent().GetItemReplicationID(Index)]].bFormatFromDT = InServerData.bBoolParam2;
        if (OutTaskData.TaskWidgetData.TargetWidgetDatas[GetTaskGameStateComponent().TargetRepIDToIndex[GetTaskGameStateComponent().GetItemReplicationID(Index)]].BarType == TaskStateTreeType::ETaskProgressBarType::Formatting)
        {
            TArray<int32> FormatNum;
            bool bFindedPlayceHolder = false;

            for (auto It : OutTaskTargetData.TargetStateParams)
            {
                if (It == GetTaskGameStateComponent().NeonASCII)
                {
                    bFindedPlayceHolder = true;
                    continue;
                }

                if (bFindedPlayceHolder)
                {
                    FormatNum.Add(It);
                }
            }

            TArray<FFormatArgumentValue> Args;
            for (auto It : FormatNum)
            {
                if (OutTaskData.TaskWidgetData.TargetWidgetDatas[GetTaskGameStateComponent().TargetRepIDToIndex[GetTaskGameStateComponent().GetItemReplicationID(Index)]].bFormatFromDT)
                {
                    Args.Add(FFormatArgumentValue(NeonL10N::GetCodeText(String::Conv_IntToString(It))));
                }
                else
                {
                    Args.Add(FFormatArgumentValue(FText::FromString(String::Conv_IntToString(It))));
                }
            }
            OutTaskTargetData.Desc = FText::Format(OutTaskTargetData.Desc, Args);
        }

        Log(n"LogStateTree", f"\t\t\tOutTaskTargetData.Desc\t\t{OutTaskTargetData.Desc}");
        Log(n"LogStateTree", f"\t\t\tOutTaskTargetData.TargetState\t\t{String::Conv_IntToString(uint8(OutTaskTargetData.TargetState))}");
        FString TargetParams;
        for (auto It : OutTaskTargetData.TargetStateParams)
        {
            TargetParams.Append(String::Conv_IntToString(It) + "\t");
        }
        Log(n"LogStateTree", f"\t\t\tOutTaskTargetData.TargetStateParams\t\t{TargetParams}");

        FGameplayTag InTag = GameplayTags::Event_StateTree_Task_TaskInfoChange;
        FTaskMessageStruct InStruct;
        InStruct.TaskActorId = OutTaskData.OwnerTaskContextActor;
        if (!bIsInClient || bRestoreComplete)
        {
            UTaskDataProvider::Get().SendToAll(InTag, InStruct);
        }
        Log(n"LogStateTree", f"UTaskDataProvider::ChangeTaskTargetDataFromItem End\t: TaskId {String::Conv_IntToString(OutTaskData.TaskId)}");
    }

    UFUNCTION()
    TaskStateTreeType::FTaskDesc_ST CreateTaskDesc(int32 InTaskId)
    {
        Log(n"LogStateTree", "UTaskDataProvider::CreateTaskDesc");
        TaskStateTreeType::FTaskDesc_ST OutTaskDesc;
        UTaskTableMgr TaskTableMgr = UTaskTableMgr::Get();
        if (!IsValid(TaskTableMgr) || !TaskTableMgr.GetTaskDescCfgDataByKey_ST(InTaskId, OutTaskDesc))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::CreateTaskDesc : if (!TaskTableMgr.GetTaskDescCfgDataByKey_ST(InTaskId, OutTaskDesc))");
            return OutTaskDesc;
        }

        return OutTaskDesc;
    }

    // UFUNCTION()
    // TaskStateTreeType::FTaskTargetDesc_ST CreateTaskTargetDesc(int32 InTargetId)
    // {
    //     Log(n"LogStateTree", "UTaskDataProvider::CreateTaskTargetDesc");
    //     TaskStateTreeType::FTaskTargetDesc_ST OutTaskTargetDesc;
    //     UTaskTableMgr TaskTableMgr = UTaskTableMgr::Get();
    //     if (!IsValid(TaskTableMgr) || !TaskTableMgr.GetTaskTargetDescCfgDataByKey_ST(InTargetId, OutTaskTargetDesc))
    //     {
    //         Warning(n"LogStateTree", "UTaskDataProvider::CreateTaskTargetDesc : if (!IsValid(TaskTableMgr) || !TaskTableMgr.GetTaskTargetDescCfgDataByKey_ST(InTargetId, OutTaskTargetDesc))");
    //         return OutTaskTargetDesc;
    //     }

    //     return OutTaskTargetDesc;
    // }

    void OnServerTaskActorReady(AScriptStateTreeStartActor InActor)
    {
        if (!TaskActorList.Contains(InActor.GetTaskContextActorUniqueId()))
        {
            TaskActorList.Add(InActor.GetTaskContextActorUniqueId(), InActor);
        }
    }

    void OnClientTaskActorReady(AScriptStateTreeStartActor InActor)
    {
        TaskActorList.Add(InActor.GetTaskContextActorUniqueId(), InActor);
        FTaskMessageStruct InMessage;
        InMessage.TaskActorId = InActor.GetTaskContextActorUniqueId();
        SendMsg(GameplayTags::Event_StateTree_Task_OnTaskActorClientLogin, InMessage, ETaskMessageScope::World);
        TryTaskLogin();
    }

    UFUNCTION()
    bool IsAllServerTaskActorReady()
    {
        GetAllTaskActor();
        return TaskList.Num() >= AllTaskActor.Num();
    }

    UFUNCTION()
    bool IsAllClientTaskActorReady()
    {
        Log(n"LogStateTree", f"UTaskDataProvider::IsAllClientTaskActorReady ReadyTaskActor : {FText::FromString(String::Conv_IntToString(TaskActorList.Num()))} / {FText::FromString(String::Conv_IntToString(TaskList.Num()))}");
        return TaskActorList.Num() >= TaskList.Num();
    }

    UFUNCTION()
    void TryTaskLogin()
    {
        Log(n"LogStateTree", "UTaskDataProvider::TryTaskLogin");
        if (!bRestoreComplete && bShouldRestoreData && (bFirstServerData || bServerTaskBuildDependenceComplete)) //  && IsAllClientTaskActorReady() 先不管客户端Actor正常不正常，只要服务端数据到了就直接还原。
        {
            TaskLoginInternal();
        }
    }

    UFUNCTION()
    void TaskLoginInternal()
    {
        Log(n"LogStateTree", "UTaskDataProvider::TaskLoginInternal");
        RestoreTaskData();
    }

    UFUNCTION()
    void TryClientGetAllPOIIndex()
    {
        for (auto TaskItem : TaskList)
        {
            RegisterPOIIndex(TaskItem.GetKey(), TaskItem.GetValue().TaskActorServerLocation, TaskItem.GetValue().TaskId);
        }
    }

    UFUNCTION()
    void RegisterPOIIndex(FGuid InGuid, FVector TaskActorLocation, int32 TaskID)
    {
        int32 CurPOIID = TryGetPOIIndex(TaskActorLocation, TaskID);
        TaskGUID2POIID.Add(InGuid, CurPOIID);
    }

	UFUNCTION()
	int32 TryGetPOIIndex(FVector TaskActorLocation, int32 TaskID)
	{
        int32 Result = 0;
		if (UNeonPCGSpawnSubsystem::Get().AllTaskID2POIID.Contains(TaskID))
		{
			TSet<int32> POIID;
			for (auto It : UNeonPCGSpawnSubsystem::Get().AllTaskID2POIID[TaskID].Int32Array)
			{
				POIID.Add(It);
			}

			float Dis = MAX_flt;
			for (auto CurID : POIID)
			{
				for (auto POIInfo : UNeonPCGSpawnSubsystem::Get().AllPOIProcessInfo[CurID].Array)
				{
					float CurDis = TaskActorLocation.Dist2D(POIInfo.Position);
					if (CurDis < Dis)
					{
						Result = CurID;
						Dis = CurDis;
					}
				}
			}
		}
        return Result;
	}
    
    UFUNCTION()
    void SubmitTaskRes(FGuid InGuid)
    {
        Log(n"LogStateTree", "UTaskDataProvider::SubmitTaskRes");
        if(!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::SubmitTaskRes : if(!HasTaskData_ST(InGuid))");
            return;
        }

        GetTaskGameStateComponent().ChangeServerTaskState(InGuid, TaskStateTreeType::ETaskState::Done);
    }

    UFUNCTION()
    void SubmitTaskInternal(FGuid InGuid)
    {
        if (!TaskUtil_ST::GetFirstPlayerIsStandaloneOrAutonomousProxy()) 
        {
            return;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);
        FTaskLevelDesc_ST InLevelData;
        GetLevelDataRef(InLevelData);

        if (InLevelData.ID < 0) 
        {
            return;
        }

        // TODO : 等待1-3月的Tips排队显示逻辑，目前撤离任务完成显示完成所有任务Tip

        FTaskLineDesc_ST TaskLineDesc;
        if (GetTaskLineDesc(TaskLineDesc) && TaskLineDesc.EndTask.Contains(TaskData.TaskId))
        {
            return;
        }

        // --- 确定资源配置 ---
        ETaskFinishBannerTypeEnum_ST TaskFinishBannerType;
        TSoftObjectPtr<UAkAudioEvent> Event;

        if (TaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
        {
            TaskFinishBannerType = LevelData.MainLineFinishBanner;
            Event = LevelData.MainLineFinishSound;
        }
        else
        {
            TaskFinishBannerType = LevelData.BranchFinishBanner;
            Event = LevelData.BranchFinishSound;
        }

        // --- 存入队列而非直接创建窗口 ---
        TaskStateTreeType::FTaskFinishBannerData NewData;
        NewData.Guid = InGuid;
        NewData.TipsType = TaskFinishBannerType;
        NewData.AudioEvent = Event;
        FinishBannerDatas.Add(NewData);

        Log(n"LogStateTree", f"SubmitTaskInternal: Added to queue, Current Queue Size: {FinishBannerDatas.Num()}");

        // 如果当前没在播放，立即尝试激活第一个
        if (!bIsBannerPlaying)
        {
            TryShowNextTaskFinishBanner();
        }
    }

    UFUNCTION()
    void TryShowNextTaskFinishBanner()
    {
        // 一旦开始尝试显示下一个，清除所有的旧计时器
        System::ClearAndInvalidateTimerHandle(BannerSafetyTimerHandle);

        // 新增 Log: 记录请求显示的时刻
        float StartTime = System::GetGameTimeInSeconds();
        Log(n"LogStateTree", f"[Step 1] TryShowNext: Start creating Window at {StartTime}");

        if (FinishBannerDatas.Num() == 0)
        {
            bIsBannerPlaying = false;
            return;
        }

        bIsBannerPlaying = true;
        TaskStateTreeType::FTaskFinishBannerData NextData = FinishBannerDatas[0];

        FName TaskTipsName = (NextData.TipsType == ETaskFinishBannerTypeEnum_ST::Tips2) ? 
                            GameMainWndName::TaskTips2 : GameMainWndName::TaskTips3;

        ViewUtil::HideWnd(TaskTipsName);

        FOnFinishAsyncCreateAndShowGameMainWnd OnFinishAsync;
        OnFinishAsync.BindUFunction(this, n"OnFinishAsyncCreateAndShowTaskFinishBanner");
        ViewUtil::ShowWndBack(TaskTipsName, OnFinishAsync);

        // --- 设置 8s 保底逻辑 ---
        // 如果 8s 后还没触发下一个（即动画没播完或卡住），强制重置状态并播下一个
        BannerSafetyTimerHandle = System::SetTimerByName(this, n"ForceCleanAndTryNextBanner", 8.0f, false);
    }

    UFUNCTION()
    void OnFinishAsyncCreateAndShowTaskFinishBanner(UWndBase NewCreatedWnd)
    {
        float CallbackTime = System::GetGameTimeInSeconds();
        Log(n"LogStateTree", f"[Step 2] OnFinish Callback: Window created at {CallbackTime}");
        System::ClearAndInvalidateTimerHandle(BannerSafetyTimerHandle);
        if (!IsValid(NewCreatedWnd) || FinishBannerDatas.Num() == 0)
        {
            ForceCleanAndTryNextBanner();
            return;
        }

        // 获取队列首位数据并移除
        TaskStateTreeType::FTaskFinishBannerData CurrentData = FinishBannerDatas[0];
        FinishBannerDatas.RemoveAt(0);

        auto TaskTips = Cast<UTaskTipsBase>(NewCreatedWnd);
        auto TaskDataPtr = UTaskDataProvider::Get().GetTaskData(CurrentData.Guid);

        if (IsValid(TaskTips) && IsValid(TaskDataPtr))
        {
            TaskTips.SetData_ST(TaskDataPtr);
            
            if (!CurrentData.AudioEvent.IsNull())
            {
                UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, CurrentData.AudioEvent.ToString()));
                TaskTips.PlaySound_ST(Event);
            }
        }

        // --- 核心节奏控制 ---
        Log(n"LogStateTree", f"[Step 3] Setting Data and Starting at {CallbackTime}");
        // 确保先清理旧绑定，防止多次绑定导致一次消失触发多个逻辑
        TaskTips.OnHideAnimFinish.Clear();
        TaskTips.OnHideAnimFinish.BindUFunction(this, n"OnTaskTipsHideAnimFinishDelay");
    }

    UFUNCTION()
    void OnTaskTipsHideAnimFinishDelay()
    {
        System::SetTimerByName(this, n"OnTaskTipsHideAnimFinish", 0.5f, false);
    }

    UFUNCTION()
    void OnTaskTipsHideAnimFinish()
    {
        bIsBannerPlaying = false;
        TryShowNextTaskFinishBanner();
    }

    // 保底重置函数
    UFUNCTION()
    void ForceCleanAndTryNextBanner()
    {
        Log(n"LogStateTree", "Banner Safety Triggered: Forcing next tip.");
        bIsBannerPlaying = false;
        TryShowNextTaskFinishBanner();
    }

    UFUNCTION()
    void ChangeTargetState(FGuid InGuid, int32 TargetIndex, TaskStateTreeType::ETaskTargetState InState)
    {
        Log(n"LogStateTree", "UTaskDataProvider::ChangeTargetState");
        if (!HasTaskData_ST(InGuid))
        {
            Error(n"LogStateTree", "UTaskDataProvider::ChangeTargetState : if (!HasTaskData_ST(InGuid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))
        {
            Error(n"LogStateTree", "UTaskDataProvider::ChangeTargetState : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))");
            return;
        }

        GetTaskGameStateComponent().ChangeServerTaskTargetState(TaskData.TargetDatas[TargetIndex].RepKey, InState);
    }

    UFUNCTION()
    void ChangeTargetWidgetVisiable(FGuid InGuid, int32 TargetIndex, bool bIsShow)
    {
        Log(n"LogStateTree", "UTaskDataProvider::ChangeTargetWidgetVisiable");
        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTargetWidgetVisiable : if (!HasTaskData_ST(InGuid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTargetWidgetVisiable : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))");
            return;
        }

        GetTaskGameStateComponent().ChangeTargetWidgetVisiable(TaskData.TargetDatas[TargetIndex].RepKey, bIsShow);
    }

    UFUNCTION()
    void ChangeTaskTargetStr(FGuid InGuid, int32 TargetIndex, int32 InStrKey)
    {
        Log(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetStr");
        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetStr : if (!HasTaskData_ST(InGuid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetStr : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))");
            return;
        }

        GetTaskGameStateComponent().ChangeTaskTargetStr(TaskData.TargetDatas[TargetIndex].RepKey, InStrKey);
    }

    UFUNCTION()
    void ChangeTaskTargetWidgetType(FGuid InGuid, int32 TargetIndex, TaskStateTreeType::ETaskProgressBarType InType)
    {
        Log(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetWidgetType");
        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetWidgetType : if (!HasTaskData_ST(InGuid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetWidgetType : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))");
        }

        GetTaskGameStateComponent().ChangeTaskTargetWidgetType(TaskData.TargetDatas[TargetIndex].RepKey, InType);
    }

    UFUNCTION()
    void ChangeTaskTargetWidgetTimeStyle(FGuid InGuid, int32 TargetIndex, bool bIsRevert)
    {
        Log(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetWidgetTimeStyle");
        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetWidgetTimeStyle : if (!HasTaskData_ST(InGuid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetWidgetTimeStyle : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))");
        }

        GetTaskGameStateComponent().ChangeTaskTargetWidgetTimeStyle(TaskData.TargetDatas[TargetIndex].RepKey, bIsRevert);
    }

    UFUNCTION()
    void ChangeTaskTargetDescFormat(FGuid InGuid, int32 TargetIndex, TArray<int32> Format)
    {
        Log(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetDescFormat");
        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetDescFormat : if (!HasTaskData_ST(InGuid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::ChangeTaskTargetDescFormat : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))");
        }

        GetTaskGameStateComponent().ChangeTaskTargetDescFormat(TaskData.TargetDatas[TargetIndex].RepKey, Format);
    }

    UFUNCTION(BlueprintCallable)
    int32 GetServerIntParam1(FGuid InGuid, int32 TargetIndex)
    {
        Log(n"LogStateTree", "UTaskDataProvider::GetServerIntParam1");

        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetServerIntParam1 : if (!HasTaskData_ST(InGuid))");
            return -1;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex) || !TaskData.TargetDatas[TargetIndex].TargetStateParams.IsValidIndex(0))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetServerIntParam1 : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex) || !TaskData.TargetDatas[TargetIndex].TargetStateParams.IsValidIndex(0))");
            return -1;
        }

        return TaskData.TargetDatas[TargetIndex].TargetStateParams[0];
    }

    UFUNCTION(BlueprintCallable)
    int32 GetServerIntParam2(FGuid InGuid, int32 TargetIndex)
    {
        Log(n"LogStateTree", "UTaskDataProvider::GetServerIntParam2");

        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetServerIntParam2 : if (!HasTaskData_ST(InGuid))");
            return -1;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex) || !TaskData.TargetDatas[TargetIndex].TargetStateParams.IsValidIndex(0))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetServerIntParam2 : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex) || !TaskData.TargetDatas[TargetIndex].TargetStateParams.IsValidIndex(0))");
            return -1;
        }

        return TaskData.TargetDatas[TargetIndex].TargetStateParams[1];
    }

    UFUNCTION(BlueprintCallable)
    int32 GetServerIntParam3(FGuid InGuid, int32 TargetIndex)
    {
        Log(n"LogStateTree", "UTaskDataProvider::GetServerIntParam3");

        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetServerIntParam3 : if (!HasTaskData_ST(InGuid))");
            return -1;
        }

        TaskStateTreeType::UTaskData_ST TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex) || !TaskData.TargetDatas[TargetIndex].TargetStateParams.IsValidIndex(0))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::GetServerIntParam3 : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex) || !TaskData.TargetDatas[TargetIndex].TargetStateParams.IsValidIndex(0))");
            return -1;
        }

        return TaskData.TargetDatas[TargetIndex].TargetStateParams[2];
    }

    UFUNCTION(BlueprintCallable)
    void SetServerIntParam1(FGuid InGuid, int32 TargetIndex, int32 InNum)
    {
        Log(n"LogStateTree", "UTaskDataProvider::SetServerIntParam1");
        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::SetServerIntParam1 : if (!HasTaskData_ST(InGuid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST& TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::SetServerIntParam1 : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))");
            return;
        }

        GetTaskGameStateComponent().ChangeTargetStateDatas(TaskData.TargetDatas[TargetIndex].RepKey, 0, Math::Max(0, InNum));
    }

    UFUNCTION(BlueprintCallable)
    void SetServerIntParam2(FGuid InGuid, int32 TargetIndex, int32 InNum)
    {
        Log(n"LogStateTree", "UTaskDataProvider::SetServerIntParam2");
        if (!HasTaskData_ST(InGuid))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::SetServerIntParam2 : if (!HasTaskData_ST(InGuid))");
            return;
        }

        TaskStateTreeType::UTaskData_ST& TaskData = GetTaskDataRef(InGuid);

        if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))
        {
            Warning(n"LogStateTree", "UTaskDataProvider::SetServerIntParam2 : if (!TaskData.TargetDatas.IsValidIndex(TargetIndex))");
            return;
        }

        GetTaskGameStateComponent().ChangeTargetStateDatas(TaskData.TargetDatas[TargetIndex].RepKey, 1, Math::Max(0, InNum));
    }

    void ResetCurrentTaskData(FGuid InGuid)
    {
        Log(n"LogStateTree", "UTaskDataProvider::ResetCurrentTaskData");
        GetTaskGameStateComponent().ResetCurrentTaskData(InGuid);
    }

    void SendToAll(FGameplayTag InGameplayTag, FTaskMessageStruct InStruct)
    {
        if (TaskActorList.Contains(InStruct.TaskActorId))
        {
            UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(TaskActorList[InStruct.TaskActorId], InGameplayTag, InStruct);
        }
        UGameplayMessageSubsystem::Get().BroadcastMessage(InGameplayTag, InStruct);
    }

    void SendMsg(FGameplayTag InGameplayTag, FTaskMessageStruct InStruct, ETaskMessageScope InScope = ETaskMessageScope::LevelInstance, AActor InActor = nullptr)
    {
        switch(InScope)
        {
            case ETaskMessageScope::LevelInstance :
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(InActor, InGameplayTag, InStruct);
                break;
            case ETaskMessageScope::World :
                UGameplayMessageSubsystem::Get().BroadcastMessage(InGameplayTag, InStruct);
                break;
            case ETaskMessageScope::All :
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(InActor, InGameplayTag, InStruct);
                UGameplayMessageSubsystem::Get().BroadcastMessage(InGameplayTag, InStruct);
        }
    }

    // 设置虫潮入侵 服务端调用
    void ChangePauseAISpawnPatrolActorList(FGuid TaskGuid,bool bPause)
    {
        Log(f"ChangePauseAISpawnPatrolActorList{TaskList[TaskGuid].TaskId},{bPause}");
        if(PauseAISpawnPatrolActorList.Contains(TaskGuid))
        {
            PauseAISpawnPatrolActorList[TaskGuid] = bPause;
        }else
        {
            PauseAISpawnPatrolActorList.Add(TaskGuid,bPause);
        }

        bool bNeedPause = false;
        for(auto KeyValue : PauseAISpawnPatrolActorList)
        {
            if(KeyValue.GetValue())
            {
                bNeedPause = true;
                Log(f"SetDeliverySubsystem bNeedPause:{TaskList[TaskGuid].TaskId}");
                break;
            }
        }
        SetDeliverySubsystem(bNeedPause);
    }

    // 设置虫潮入侵 服务端调用
    UFUNCTION()
    void SetDeliverySubsystem(bool bNeedPause)
    {
        Log(f"SetDeliverySubsystem{bNeedPause}");
        bool bIsPauseDeliverySubsystem = GetFlag(ESTTaskFlagEnum::IsPauseDeliverySubsystem);
        if(bNeedPause)
        {
            if(!bIsPauseDeliverySubsystem)
            {
                UNeonAIInvasionSubsystem InvasionSubsystem = UNeonAIInvasionSubsystem::Get();
                InvasionSubsystem.PauseInvasionEventCooldown();
                Log("PauseInvasionEventCooldown");
                SetFlag(ESTTaskFlagEnum::IsPauseDeliverySubsystem,true);
            }

        }else
        {
             if(bIsPauseDeliverySubsystem)
            {
                UNeonAIInvasionSubsystem InvasionSubsystem = UNeonAIInvasionSubsystem::Get();
                InvasionSubsystem.ResumeInvasionEventCooldown();
                Log("ResumeInvasionEventCooldown");
                SetFlag(ESTTaskFlagEnum::IsPauseDeliverySubsystem,false);
            }
        }
    }

    UFUNCTION()
    void SetFlag(ESTTaskFlagEnum Flag,bool bValue)
    {
        if(TaskFlagList.Contains(Flag))
        {
            TaskFlagList[Flag] = bValue;
        }else
        {
            TaskFlagList.Add(Flag,bValue);
        }
    }

    UFUNCTION()
    bool GetFlag(ESTTaskFlagEnum Flag)
    {
         if(TaskFlagList.Contains(Flag))
         {
            return TaskFlagList[Flag];
         }else
         {
            return false;
         }
    }


    // 结束
    void NTFTaskEnd(int32 Reson)
    {
        Log(f"NTFTaskEnd{Reson}");
        EGameOverReson EReson = EGameOverReson(Reson);
        if(EReson == EGameOverReson::WIN)
        {
            // UUserWidget Widget = ViewUtil::Show("Task_Tips1");
            // if(Widget != nullptr)
            // {
            //     UTaskTips1 Tips1 = Cast<UTaskTips1>(Widget);
            //     Tips1.SetData(nullptr);
            // }
            ViewUtil::ShowWnd(GameMainWndName::TaskTips1);
            auto Tips1 = Cast<UTaskTips1>(ViewUtil::GetWnd(GameMainWndName::TaskTips1));
            if(Tips1 != nullptr)        
            {
                Tips1.SetData(nullptr);
            }

            TimeHandle = System::SetTimer(this,f"ShowEndPanel",4,false);
        }else
        {
            ShowTaskEndView(EReson);
        }
        
    }

    UFUNCTION()
    void ShowEndPanel()
    {
        System::ClearTimer(this,f"ShowEndPanel");
        System::ClearAndInvalidateTimerHandle(TimeHandle);
        ShowTaskEndView(EGameOverReson::WIN);
    }

    void ShowTaskView()
    {
        Log("ShowTaskView");

        ViewUtil::ShowWnd(GameMainWndName::TaskPanel);
        
        UTaskDataProvider::Get().bShouldRestoreData = true;
        UTaskDataProvider::Get().TryTaskLogin();
        #if EDITOR 
            //编辑器不播放视频
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_UI_Startvideo, FStartVideoParam(false,MediaTagName::EnterLevel));
            TaskUtil::SetTaskStage(ETaskStage::Task);
		#else
            bool bJump = USaveDataMgr::Get().GetFirstVideoHasShow();
            if(bJump)
            {
                //CG只会首次播放, 第二次进入游戏不播CG
                UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_UI_Startvideo, FStartVideoParam(false,MediaTagName::EnterLevel));
                TaskUtil::SetTaskStage(ETaskStage::Task);
            }
            else
            {
                auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
                auto CreatedWndData = WndMgr.GetOrCreateWndData(n"StartVideo");
                auto WndData = Cast<UStartVideoWndData>(CreatedWndData);
                WndData.MediaTag = MediaTagName::EnterLevel;
                ViewUtil::ShowWnd(n"StartVideo");
                USaveDataMgr::Get().SetFirstVideoHasShow(true);
            }   
        #endif
        UGameTaskComponent TaskComponent = TaskUtil::GetTaskComponent();
        if(TaskComponent != nullptr)
        {
            TaskComponent.GetNtyPullUpData();
        }
    }

    void ShowTaskEndView(EGameOverReson Reson)
    {
        Log("ShowTaskEndView");
        int32 Score = 0;
        UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
        if(TaskComp != nullptr)
        {
            Score = TaskComp.TaskCountData.TaskScore;
        }
        
        FTaskOverMsg Msg;
        Msg.Reson = Reson;
        Msg.Score = Score;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_TaskOver,Msg);
        
        //任务结束，关闭背包
        BagUtil::CloseBag();
        
        FString ScoreStr = GetTaskTeamTitle(Score);
        OpenTaskFinishCountView(Reson, Score, ScoreStr, false);
        Log(f"ShowTaskEndView Score:{Score},ScoreStr:{ScoreStr}");
        
        ViewUtil::HideWnd(GameMainWndName::TaskPanel);


        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::StartVideo);
        auto WndData = Cast<UStartVideoWndData>(CreatedWndData);
        if(Reson == EGameOverReson::WIN)
        {
            WndData.MediaTag = MediaTagName::EndTask;
        }else
        {
            WndData.MediaTag = MediaTagName::FailEndTask;
        }
        ViewUtil::ShowWnd(GameMainWndName::StartVideo);

    }

    void OpenTaskFinishCountView(EGameOverReson InReson, int32 InScore, FString InScoreStr, bool bIsForm)
    {
        USettlementCountMainData WidgetData = Cast<USettlementCountMainData>(ViewUtil::GetOrCreateWndData(GameMainWndName::Task_FinishCountUI));
        WidgetData.GameOverReson = InReson;
        WidgetData.Score = InScore;
        WidgetData.ScoreStr = InScoreStr;
        WidgetData.bIsFormView = bIsForm;

        if(InReson == EGameOverReson::WIN && !bIsForm)
        {
            ViewUtil::ShowWnd(GameMainWndName::BagSettlement);
            return;
        }

        
        ViewUtil::ShowWnd(GameMainWndName::Task_FinishCountUI);
    }

    void OpenTaskFinishCountListView(EGameOverReson InReson, int32 InScore, FString InScoreStr)
    {
        USettlementCountListData WidgetData = Cast<USettlementCountListData>(ViewUtil::GetOrCreateWndData(GameMainWndName::Task_FinishCountListUI));
        WidgetData.GameOverReson = InReson;
        WidgetData.Score = InScore;
        WidgetData.ScoreStr = InScoreStr;
        ViewUtil::ShowWnd(GameMainWndName::Task_FinishCountListUI);
    }

    FString GetTaskTeamTitle(int32 Value)
    {
        UTaskTableMgr  TableMgr = UTaskTableMgr::Get();
        FTaskScoreTitle TaskScoreTitle = TableMgr.GetTaskScoreTitleByKey(Value);
        FString BackData = TaskScoreTitle.EnGrade.ToString();
        return BackData;
    }

    //获取此次任务评级
    ETaskEnGradeType GetEnGradeType()
    {
        UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
        if(TaskComp != nullptr)
        {
            UTaskTableMgr TableMgr = UTaskTableMgr::Get();
            FTaskScoreTitle TaskScoreTitle = TableMgr.GetTaskScoreTitleByKey(TaskComp.TaskCountData.TaskScore);
            Log(f"UTaskDataProvider GetEnGradeType Score:{TaskComp.TaskCountData.TaskScore}");
            return TaskScoreTitle.GradeType;
        }
        
        return ETaskEnGradeType::D;
    }

//#region REGION BuoyTest  暂时放在这里[只能客户端调用]

    UPROPERTY()
    TMap<FString,AActor> BeamActorList;

    UFUNCTION()
    void AddBuoyActor(FString ActorName , AActor Acotr)
    {
        if(BeamActorList.Contains(ActorName))
        {
            BeamActorList[ActorName] = Acotr;
        }else
        {
            BeamActorList.Add(ActorName,Acotr);
        }
        CheckShowBeam();
    }

    UFUNCTION()
    void RemoveBuoyActor(FString ActorName)
    {
        BeamActorList.Remove(ActorName);
        CheckShowBeam();
    }

    UFUNCTION()
    void ClearBeam()
    {
        BeamActorList.Empty();
         CheckShowBeam();
    }

    void CheckShowBeam()
    {
        UScriptNeonUIManagerSubsystem UIManagerSubsystem = UScriptNeonUIManagerSubsystem::Get();

        if(BeamActorList.Num() > 0 )
        {
            ViewUtil::ShowWnd(GameMainWndName::TaskBeamHud);
        }else
        {
            ViewUtil::HideWnd(GameMainWndName::TaskBeamHud);
        }
    }

//#endregion REGION BuoyTest

    void EndTaskServer(EGameOverReson Reason)
    {
        UTaskGameStateComponent_ST TaskComp = TaskUtil_ST::GetTaskGameStateComponent();
        if(TaskComp != nullptr)
        {
            TaskComp.EndTaskServer(Reason);
        }
    }

}

enum ESTTaskFlagEnum
{

    //入侵事件对应的投放系统
    IsPauseDeliverySubsystem,
    //任务总时间
    InitStartTaskTime,
}
