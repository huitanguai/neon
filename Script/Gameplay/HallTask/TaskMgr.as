
class UTaskMgr :UScriptGameInstanceSubsystem
{

    TArray<FGameplayMessageListenerHandle> HandleList;

    // 客户端任务数据
    TMap<int32,UTaskData> TaskList;

    // 局内 任务数据 DS
    TMap<int64,FRoomTaskListData> RoomTaskList;

    ENetMode CurNetMode;
    bool bHasSetNetMode = false;

    bool bHasGetHallTask = false;


    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        bHasSetNetMode = false;
    }

    void InitTaskEvent()
    {
        if(CurNetMode == ENetMode::NM_Client || CurNetMode == ENetMode::NM_Standalone)
        {
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_TargetUpdate,this,n"TaskTargetUpdate",FTaskTargetUpdateParam()));
        }
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
        bHasSetNetMode = false;
    }



    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        if(!bHasSetNetMode)
        {
            UWorld CurWorld = GetWorld();
            if(CurWorld != nullptr)
            {
                CurNetMode = CurWorld.GetNetMode();
                bHasSetNetMode = true;
                InitTaskEvent();
            }
        }
        
    }

    UFUNCTION()
    void TaskTargetUpdate(FGameplayTag GameTag, FTaskTargetUpdateParam TaskTargetUpdateParam)
    {
        int32 TaskTargetType = TaskTargetUpdateParam.TaskTargetType;
        FTaskNodeParam Param = TaskTargetUpdateParam.Param;
        int64 MyPlayerUID = TaskUtil::GetMyPlayerUID();
        if(Param.PlayerUID == 0 || (Param.PlayerUID > 0 && Param.PlayerUID == MyPlayerUID))
        {
            for(auto KeyValue : TaskList)
            {
                UTaskData TaskData = KeyValue.GetValue();
                if(!TaskData.ServerData.Valid() || TaskData.ServerData.TaskStatus == UProtoETaskStatus::InProgress())
                {
                    UTaskNodeBase Node = TaskData.TargetNode;
                    if(Node != nullptr)
                    {
                        if(Node.TaskTargetType == TaskTargetType)
                        {
                            FTaskNodeParam BackData = Node.UpdateTarget(Param);
                            if(BackData.IntParam1 > 0)
                            {
                                int32 NewProgress = Node.GetCurRate() + BackData.IntParam1;
                                int32 TotalProgress = Node.GetTotal();
                                if(NewProgress >= TotalProgress)
                                {
                                    Client_SendTaskFinishMsg(TaskData.TaskId,MyPlayerUID);
                                }else
                                {
                                    Client_SendTaskProgressUpdateMsg(TaskData.TaskId,BackData.IntParam1,MyPlayerUID);
                                }
                            }
                        }
                        
                    }
                }
                 
            }
        }
    }


    UFUNCTION()
    UTaskData CreateTaskDataById(int32 TaskId)
    {
        UTaskData BackData = NewObject(this,UTaskData);
        BackData.TaskId = TaskId;
        FTableCfg_TaskNormal TaskNormal;
        bool bHas = UHallTaskTableMgr::Get().GetTaskNormalCfgDataByKey(TaskId,TaskNormal);
        if(bHas)
        {
            BackData.TaskConfig.TaskNormal = TaskNormal;
            FTableCfg_TaskPool TaskDetail;
            bool bHas2 = UHallTaskTableMgr::Get().GetTaskPoolCfgDataByKey(TaskId,TaskDetail);
            if(bHas2)
            {
                BackData.TaskConfig.TaskDetail = TaskDetail;
                FTableCfg_TaskTemp TaskMode;
                bool bHas3 = UHallTaskTableMgr::Get().GetTaskTempCfgDataByKey(TaskDetail.TaskTempID,TaskMode);
                if(bHas3)
                {
                    BackData.TaskConfig.TaskMode = TaskMode;
                    BackData.bConfigHasInit = true;
                    BackData.MakeNodeList();
                }
            }

        }
        return BackData;
    }

    UFUNCTION()
    UTaskData CreateTaskDataBySeverData(FTaskServerData ServerData)
    {
        UTaskData BackData;
        if(ServerData.TaskId > 0)
        {
            BackData = CreateTaskDataById(ServerData.TaskId);
            BackData.UpdateSeverData(ServerData);
        }
        return BackData;
    }

    // 客户端调用-请求任务信息
    UFUNCTION()
    void SendTaskInfoReq()
    {
        Log("TaskMgr:SendTaskInfoReq");
        // if(bHasGetHallTask)
        // {
        //     UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_HallTask_TaskListRead,FHallTaskMsg());
        //     Log("TaskMgr:SendTaskInfoReq no get");
        // }else
        // {
            auto MsgObject = Cast<UC2STaskListReadMsgObject>(NewObject(this, UC2STaskListReadMsgObject));
		    ClientGameUitls::SendPbMesgToGameServer(MsgObject);
            Log("TaskMgr:SendTaskInfoReq to get");
       // }
        
    }

    void BackTaskListReadMsg(US2CTaskListReadMsgObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
        Log(f"TaskMgr:BackTaskListReadMsg,ErrorCode:{ErrCode}");
		if (ErrCode == 0)
		{
            TaskList.Empty();
            bHasGetHallTask = true;
            int Len = InMsgObj.SizeTaskInfoList();
            for (int i = 0; i < Len; i++)
            {
                auto TaskInfo = InMsgObj.GetTaskInfoList(i);
                FTaskServerData TaskServerData = GetTaskServerData(TaskInfo);
                UTaskData TaskData = CreateTaskDataBySeverData(TaskServerData);
                TaskData.bIsInClient = true;
                if(TaskData.bConfigHasInit)
                {
                    TaskList.Add(TaskData.TaskId,TaskData);
                }else
                {
                    Log(f"TaskMgr:BackTaskListReadMsg TaskConfig is null TaskId:{TaskData.TaskId}");
                }
            }
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_HallTask_TaskListRead,FHallTaskMsg());
		}else
        {
            ClientGameUitls::ShowErrorCodeTip(ErrCode);
        }
	}

    // 服务端调用-完成任务
    UFUNCTION()
    void Server_SendTaskFinishMsg(int32 TaskId,int64 PlayerUID)
    {
        Log(f"TaskMgr:SendTaskFinishMsg TaskId:{TaskId},PlayerUID:{PlayerUID}");
        auto MsgObject = Cast<UC2STaskFinishMsgObject>(NewObject(this, UC2STaskFinishMsgObject));
        MsgObject.SetCfgID(TaskId);
        MsgObject.SetPlayerID(PlayerUID);
        MsgObject.SetDSID(UBILogMgr::Get().NtyPullUpData.DSID);
        TaskUtil::SendPbMsgToGameServer(UProtoMsgId::MSG_ID_C2STaskFinishMsg(), MsgObject);
    }

    //客户端调用-完成任务
    UFUNCTION()
    void Client_SendTaskFinishMsg(int32 TaskId,int64 PlayerUID)
    {
        Log(f"TaskMgr:Client_SendTaskFinishMsg TaskId:{TaskId},PlayerUID:{PlayerUID}");
        auto MsgObject = Cast<UC2STaskFinishMsgObject>(NewObject(this, UC2STaskFinishMsgObject));
        MsgObject.SetCfgID(TaskId);
        MsgObject.SetPlayerID(PlayerUID);

		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
    }

    // 服务端 or 客户端 返回完成任务
    void BackTaskFinishMsg(US2CTaskFinishMsgObject InMsgObj)
	{
        auto ErrCode = InMsgObj.GetErrorCode();
        Log(f"TaskMgr:BackTaskFinishMsg,ErrorCode:{ErrCode}");

        int64 PlayerUID = InMsgObj.GetPlayerID();
        auto TaskInfo = InMsgObj.MutableTask();
        FTaskServerData TaskServerData = GetTaskServerData(TaskInfo);

        if(CurNetMode == ENetMode::NM_Client||CurNetMode == ENetMode::NM_Standalone)
        {
            if (ErrCode == 0)
            {

                if(PlayerUID ==  TaskUtil::GetMyPlayerUID())
                {
                    BackTaskFinishMsg_Client(PlayerUID,TaskServerData);
                }
                
            }else
            {
                ClientGameUitls::ShowErrorCodeTip(ErrCode);
                
            }
        }else
        {
            UGameTaskComponent GameTaskComponent = TaskUtil::GetTaskComponentByPlayerUID(PlayerUID);
            if(GameTaskComponent != nullptr)
            {
                GameTaskComponent.Server_BackTaskFinishMsg(PlayerUID,TaskServerData);
            }
        }
		
	}

    //  任务完成-局内触发
    void BackTaskFinishMsg_Client(int64 M_PlayerUID,FTaskServerData M_TaskServerData)
    {
        Log(f"TaskMgr:BackTaskFinishMsg_Client,ErrorCode:{M_TaskServerData.TaskId}");
        if(TaskList.Contains(M_TaskServerData.TaskId))
        {
            UTaskData& TaskData = TaskList[M_TaskServerData.TaskId];
            TaskData.UpdateSeverData(M_TaskServerData);

            auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
            auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::TaskTips2);
            auto WndData = Cast<UTaskTipWndData>(CreatedWndData);
            WndData.TaskData = TaskData;
            ViewUtil::ShowWnd(GameMainWndName::TaskTips2);
        }else
        {
            UTaskData TaskData = CreateTaskDataBySeverData(M_TaskServerData);
            TaskData.bIsInClient = true;
            if(TaskData.bConfigHasInit)
            {
                TaskList.Add(TaskData.TaskId,TaskData);
                auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
                auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::TaskTips2);
                auto WndData = Cast<UTaskTipWndData>(CreatedWndData);
                WndData.TaskData = TaskData;
                ViewUtil::ShowWnd(GameMainWndName::TaskTips2);
            }else
            {
                Log(f"TaskMgr:BackTaskFinishMsg_Client TaskConfig is null TaskId:{TaskData.TaskId}");
            }
        }

        FHallTaskMsg HallTaskMsg;
        HallTaskMsg.PlayerUID = M_PlayerUID;
        HallTaskMsg.TaskServerData = M_TaskServerData;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_HallTask_TaskFinish,HallTaskMsg);

    }

    // 客户端调用-任务领奖
    UFUNCTION()
    void SendTaskRewardReq(int32 TaskId)
    {
        Log(f"TaskMgr:SendTaskRewardReq:{TaskId}");
        auto MsgObject = Cast<UC2STaskRewardMsgObject>(NewObject(this, UC2STaskRewardMsgObject));
        MsgObject.SetCfgID(TaskId);
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
    }

    void BackTaskRewardMsg(US2CTaskRewardMsgObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
        Log(f"TaskMgr:BackTaskRewardMsg,ErrorCode:{ErrCode}");
		if (ErrCode == 0)
		{
            auto TaskInfo = InMsgObj.MutableTask();
            FTaskServerData TaskServerData = GetTaskServerData(TaskInfo);
            int32 TaskId = TaskInfo.GetCfgID();
            if(TaskList.Contains(TaskId))
            {
                TaskList[TaskId].UpdateSeverData(TaskServerData);
                TaskList.Remove(TaskId);
            }

            TArray<FHallTaskRewardItem> TaskRewardList;

            int Len = InMsgObj.SizeRewardItemList();
            for (int i = 0; i < Len; i++)
            {
                auto RewardItemList = InMsgObj.GetRewardItemList(i);
                FHallTaskRewardItem TaskRewardItem;
                TaskRewardItem.CfgID = RewardItemList.GetCfgID();
                TaskRewardItem.Count = RewardItemList.GetCount();
                TaskRewardItem.Durability = RewardItemList.GetDurability();
                TaskRewardList.Add(TaskRewardItem);
            }
            if(!TaskRewardList.IsEmpty())
            {
                auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
                auto CreatedWndData = WndMgr.GetOrCreateWndData(n"HallTaskRewardTip");
                auto WndData = Cast<UHallTaskRewardTipWndData>(CreatedWndData);
                FHallTaskRewardTipData HoverTipData;
                HoverTipData.TaskRewardList = TaskRewardList;
                WndData.HoverTipData = HoverTipData;
                ViewUtil::ShowWnd(n"HallTaskRewardTip");
            }

            FHallTaskMsg HallTaskMsg;
            HallTaskMsg.PlayerUID = TaskUtil::GetMyPlayerUID();
            HallTaskMsg.TaskServerData = TaskServerData;
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_HallTask_TaskReward,HallTaskMsg);

		}else
        {
            ClientGameUitls::ShowErrorCodeTip(ErrCode);
        }
	}

    //激活新任务通知  服务端/客户端
    void TaskActivateNotify(US2CTaskActivateNotifyObject InMsgObj)
	{
        int Len = InMsgObj.SizeTaskList();
        Log(f"TaskMgr:TaskActivateNotify:{Len}");
        int64 PlayerUID = InMsgObj.GetPlayerID();
        TArray<FTaskServerData> TempList;
        
        for (int i = 0; i < Len; i++)
        {
            auto TaskInfo = InMsgObj.GetTaskList(i);
            FTaskServerData TaskServerData = GetTaskServerData(TaskInfo);
            TempList.Add(TaskServerData);
            
        }
        if(!TempList.IsEmpty())
        {
            if(CurNetMode == ENetMode::NM_Client || CurNetMode == ENetMode::NM_Standalone)
            {
                if(PlayerUID ==  TaskUtil::GetMyPlayerUID())
                {
                    Client_TaskActivateNotify(TempList);
                }
                
            }else
            {
                UGameTaskComponent GameTaskComponent = TaskUtil::GetTaskComponentByPlayerUID(PlayerUID);
                if(GameTaskComponent != nullptr)
                {
                    GameTaskComponent.Server_TaskActivateNotify(PlayerUID,TempList);
                }
            }
        }
		
	}

    void Client_TaskActivateNotify(TArray<FTaskServerData> M_TaskList)
    {
        for(auto Value : M_TaskList)
        {
            if(TaskList.Contains(Value.TaskId))
            {
                TaskList[Value.TaskId].UpdateSeverData(Value);
            }else
            {
                UTaskData TaskData = CreateTaskDataBySeverData(Value);
                TaskData.bIsInClient = true;
                if(TaskData.bConfigHasInit)
                {
                    TaskList.Add(TaskData.TaskId,TaskData);
                }else
                {
                    Log(f"TaskMgr:Client_TaskActivateNotify TaskConfig is null TaskId:{TaskData.TaskId}");
                }
            }
        }

        FHallTaskActivateNotifyMsg HallTaskMsg;
        HallTaskMsg.TaskList = M_TaskList;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_HallTask_TaskActivateNotify,HallTaskMsg);
        
    }

    // 服务端调用 - 更新任务进度
    UFUNCTION()
    void Server_SendTaskProgressUpdateMsg(int32 TaskId,int32 Progress,int64 PlayerUID)
    {
        Log(f"TaskMgr:Server_SendTaskProgressUpdateMsg TaskId:{TaskId},Progress:{Progress},PlayerUID:{PlayerUID}");
        auto MsgObject = Cast<UC2STaskProgressUpdateMsgObject>(NewObject(this, UC2STaskProgressUpdateMsgObject));
        MsgObject.SetCfgID(TaskId);
        MsgObject.SetProgress(Progress);
        MsgObject.SetPlayerID(PlayerUID);
        MsgObject.SetDSID(UBILogMgr::Get().NtyPullUpData.DSID);

        TaskUtil::SendPbMsgToGameServer(UProtoMsgId::MSG_ID_C2STaskProgressUpdateMsg(), MsgObject);
    }

    //客户端调用 - 更新任务进度
    UFUNCTION()
    void Client_SendTaskProgressUpdateMsg(int32 TaskId,int32 Progress,int64 PlayerUID)
    {
        Log(f"TaskMgr:Client_SendTaskProgressUpdateMsg TaskId:{TaskId},Progress:{Progress},PlayerUID:{PlayerUID}");
        auto MsgObject = Cast<UC2STaskProgressUpdateMsgObject>(NewObject(this, UC2STaskProgressUpdateMsgObject));
        MsgObject.SetCfgID(TaskId);
        MsgObject.SetProgress(Progress);
        MsgObject.SetPlayerID(PlayerUID);

		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
    }

    //更新任务进度  服务端/客户端
    void TaskProgressUpdate(US2CTaskProgressUpdateMsgObject InMsgObj)
	{
        auto ErrCode = InMsgObj.GetErrorCode();
        Log(f"TaskMgr:TaskProgressUpdate,ErrorCode:{ErrCode}");
		if (ErrCode == 0)
		{
            int64 PlayerUID = InMsgObj.GetPlayerID();
            auto TaskInfo = InMsgObj.MutableTask();
            FTaskServerData TaskServerData = GetTaskServerData(TaskInfo);
            if(CurNetMode == ENetMode::NM_Client||CurNetMode == ENetMode::NM_Standalone)
            {
                if(PlayerUID ==  TaskUtil::GetMyPlayerUID())
                {
                    Client_TaskProgressUpdate(PlayerUID,TaskServerData);
                }
                
            }else
            {
                UGameTaskComponent GameTaskComponent = TaskUtil::GetTaskComponentByPlayerUID(PlayerUID);
                if(GameTaskComponent != nullptr)
                {
                    GameTaskComponent.Server_TaskProgressUpdate(PlayerUID,TaskServerData);
                }
                
            }

        }
		
	}

    void Client_TaskProgressUpdate(int64 M_PlayerUID,FTaskServerData M_TaskServerData)
    {
        if(TaskList.Contains(M_TaskServerData.TaskId))
        {
            TaskList[M_TaskServerData.TaskId].UpdateSeverData(M_TaskServerData);
        }

        if(M_TaskServerData.TaskStatus == UProtoETaskStatus::Completed())
        {
            BackTaskFinishMsg_Client(M_PlayerUID,M_TaskServerData);
        }else
        {
            FHallTaskMsg HallTaskMsg;
            HallTaskMsg.PlayerUID = TaskUtil::GetMyPlayerUID();
            HallTaskMsg.TaskServerData = M_TaskServerData;
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_HallTask_TaskProgressUpdate,HallTaskMsg);
        }
        
    }

    // DS 进房间 全量任务状态列表  服务端
    void DSNtyPullUp(US2CDSNtyPullUpMsgObject InMsgObj)
	{
        int PlayerCount = InMsgObj.SizeRoomMemberInfoList();
        Log(f"TaskMgr:DSNtyPullUp,PlayerCount:{PlayerCount}");
        RoomTaskList.Empty();
        for (int32 i = 0; i < PlayerCount; i++)
        {
            auto RoomMemberInfo = InMsgObj.GetRoomMemberInfoList(i);
            auto RoleInfo = RoomMemberInfo.MutableRoleInfo();
            auto PlayerUUID = RoleInfo.GetPlayerUUID();
            TMap<int32,FTaskServerData> TempList;
            int Len = RoomMemberInfo.SizeTaskInfoList();
            for (int m = 0; m < Len; m++)
            {
                auto TaskInfo = RoomMemberInfo.GetTaskInfoList(m);
                FTaskServerData TaskServerData = GetTaskServerData(TaskInfo);
                TempList.Add(TaskServerData.TaskId,TaskServerData);
            }
            FRoomTaskListData RoomTaskListData;
            RoomTaskListData.TaskList = TempList;
            RoomTaskList.Add(PlayerUUID,RoomTaskListData);
            Print(f"DSNtyPullUp PlayerUUID:{PlayerUUID},TaskList:{TempList.Num()}");
        }


	}

    // 服务端调用
    void Server_EndHallTask(FTaskOverMsg TaskOverMsg)
    {
        int32 ScoreId = UTaskTableMgr::Get().GetTaskScoreIdByKey(TaskOverMsg.Score);
        FTaskTargetUpdateParam TaskTargetUpdateParam;
        TaskTargetUpdateParam.TaskTargetType = HallTaskDef::TaskTargetMode::Score_1001;
        TaskTargetUpdateParam.Param.PlayerUID = 0;
        TaskTargetUpdateParam.Param.IntParam1 = 1;
        TaskTargetUpdateParam.Param.IntParam2 = ScoreId;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_TargetUpdate,TaskTargetUpdateParam);
    }


    FTaskServerData GetTaskServerData(UTaskInfoObject& TaskInfo)
    {
        FTaskServerData TaskServerData;
        TaskServerData.TaskId = TaskInfo.GetCfgID();
        TaskServerData.TaskStatus = TaskInfo.GetStatus();
        TaskServerData.TargetParam = TaskInfo.GetProgress();
        return TaskServerData;
    }


};

