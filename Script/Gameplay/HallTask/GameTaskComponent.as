class UGameTaskComponent:UTaskComponent
{
    TMap<int32,UTaskData> TaskList;

    bool bWaitGetRoomRask = false;
    bool bIsInClient;
    TArray<FGameplayMessageListenerHandle> HandleList;
    

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        AActor Oer = GetOwner();
        bIsInClient = Neon::ActorIsNetModeClient(Oer);
        if(!bIsInClient)
        {
            Server_InitMyRoomTask();
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_TargetUpdate,this,n"TaskTargetUpdate",FTaskTargetUpdateParam()));
        }
        Log(f"UGameTaskComponent:BeginPlay {bIsInClient}");
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        for(auto KeyValue : HandleList)
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
        }
        HandleList.Empty();
        Log(f"UGameTaskComponent:EndPlay {bIsInClient}");
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(!bIsInClient && bWaitGetRoomRask)
        {
            Server_InitMyRoomTask();
        }
    }

    UFUNCTION()
    void TaskTargetUpdate(FGameplayTag GameTag, FTaskTargetUpdateParam TaskTargetUpdateParam)
    {
        Log(f"TaskTargetUpdate:{GameTag},{TaskList.Num()}");
        int32 TaskTargetType = TaskTargetUpdateParam.TaskTargetType;
        FTaskNodeParam Param = TaskTargetUpdateParam.Param;
        int64 MyPlayerUID = GetPlayerUID();
        if(Param.PlayerUID == 0 || (Param.PlayerUID > 0 && Param.PlayerUID == MyPlayerUID))
        {
            Log(f"TaskTargetUpdate2:{Param.PlayerUID},{TaskTargetType},{Param.IntParam1},{Param.IntParam2},{Param.IntParam3}");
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
                            Log(f"BackData.IntParam1:{BackData.IntParam1}");
                            if(BackData.IntParam1 > 0)
                            {
                                int32 NewProgress = Node.GetCurRate() + BackData.IntParam1;
                                int32 TotalProgress = Node.GetTotal();
                                if(NewProgress >= TotalProgress)
                                {
                                    //TaskData.ServerData.TaskStatus = UProtoETaskStatus::Completed();
                                    UTaskMgr::Get().Server_SendTaskFinishMsg(TaskData.TaskId,MyPlayerUID);
                                }else
                                {
                                    UTaskMgr::Get().Server_SendTaskProgressUpdateMsg(TaskData.TaskId,BackData.IntParam1,MyPlayerUID);
                                }
                            }
                        }
                        
                    }
                }
                
            }
        }
        
    }

    UFUNCTION(Server)
    void GetPlayerNum_Server(FVector Position,float ActiveLen,int32 TaskId)
    {
        int32 TotalNum = 1;
        int32 CurNum = 0;
        TArray<ALyraPlayerController> PcList = Neon::FindAllPCList(GetOwner());
        TotalNum = PcList.Num();
        for(auto KeyValue : PcList)
        {
            AActor Character = KeyValue.GetControlledPawn();
            if(Character != nullptr)
            {
                FVector PcLoction = Character.GetActorLocation();
                float Dis = Position.Distance(PcLoction)/100;
                if(Dis <= ActiveLen)
                {
                    CurNum = CurNum + 1;
                }
            }
        }
        BackPlayerNum_Client(TotalNum,CurNum,TaskId);
    }

    UFUNCTION(Client)
    void BackPlayerNum_Client(int32 TotalNum,int32 CurNum,int32 TaskId)
    {
        FTaskActivePlayerData TaskActivePlayerData;
        TaskActivePlayerData.TotalNum = TotalNum;
        TaskActivePlayerData.CurNum = CurNum;
        TaskActivePlayerData.TaskId = TaskId;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_GetActivePlayer,TaskActivePlayerData);
    }

    void Server_InitMyRoomTask()
    {
        int64 PlayerUID = GetPlayerUID();
        if(PlayerUID > 1000)//有个大于0的初始id 
        {
            TaskList.Empty();
            if(UTaskMgr::Get().RoomTaskList.Contains(PlayerUID))
            {
                FRoomTaskListData RoomTaskListData = UTaskMgr::Get().RoomTaskList[PlayerUID];
                for(auto KeyValue : RoomTaskListData.TaskList)
                {
                    UTaskData TaskData = UTaskMgr::Get().CreateTaskDataBySeverData(KeyValue.GetValue());
                    TaskData.bIsInClient = false;
                    if(TaskData.bConfigHasInit)
                    {
                        TaskList.Add(TaskData.TaskId,TaskData);
                        Log(f"UGameTaskComponent:Server_InitMyRoomTask TaskId:{TaskData.TaskId}");
                    }else
                    {
                        Log(f"UGameTaskComponent:Server_InitMyRoomTask TaskConfig is null TaskId:{TaskData.TaskId}");
                    }
                }
            }else
            {
                Log("Server_InitMyRoomTask is null");
            }
            bWaitGetRoomRask = false;
            
        }else
        {
            bWaitGetRoomRask = true;
        }
        //Log(f"Server_InitMyRoomTask{PlayerUID},{TaskList.Num()}");
    }


    void Server_BackTaskFinishMsg(int64 M_PlayerUID,FTaskServerData M_TaskServerData)
	{
        if(TaskList.Contains(M_TaskServerData.TaskId))
        {
            TaskList.Remove(M_TaskServerData.TaskId);
            BackTaskFinishMsg_Client(M_PlayerUID,M_TaskServerData);
        }
		
	}

    UFUNCTION(Client)
    void BackTaskFinishMsg_Client(int64 M_PlayerUID,FTaskServerData M_TaskServerData)
	{
		UTaskMgr::Get().BackTaskFinishMsg_Client(M_PlayerUID,M_TaskServerData);
	}

    int64 GetPlayerUID()
    {
        int64 BackData = 0;
        AActor Oer = GetOwner();
        ALyraPlayerController Pc = Cast<ALyraPlayerController>(Oer);
        if(Pc != nullptr)
        {
            BackData = TaskUtil::GetPlayerUID(Pc);
        }
        return BackData;
    }

    void Server_TaskActivateNotify(int64 M_PlayerUID,TArray<FTaskServerData> M_TaskList)
    {
        for(auto Value : M_TaskList)
        {
            if(TaskList.Contains(Value.TaskId))
            {
                TaskList[Value.TaskId].UpdateSeverData(Value);
            }else
            {
                UTaskData TaskData = UTaskMgr::Get().CreateTaskDataBySeverData(Value);
                TaskData.bIsInClient = false;
                if(TaskData.bConfigHasInit)
                {
                    TaskList.Add(TaskData.TaskId,TaskData);
                }else
                {
                    Log(f"UGameTaskComponent:Server_TaskActivateNotify TaskConfig is null TaskId:{TaskData.TaskId}");
                }
            }
        }
        Client_TaskActivateNotify(M_PlayerUID,M_TaskList);
    }

    UFUNCTION(Client)
    void Client_TaskActivateNotify(int64 M_PlayerUID,TArray<FTaskServerData> M_TaskList)
	{
		UTaskMgr::Get().Client_TaskActivateNotify(M_TaskList);
	}

    
    void Server_TaskProgressUpdate(int64 M_PlayerUID,FTaskServerData M_TaskServerData)
    {
        if(TaskList.Contains(M_TaskServerData.TaskId))
        {
            TaskList[M_TaskServerData.TaskId].UpdateSeverData(M_TaskServerData);
        }
        Client_TaskProgressUpdate(M_PlayerUID,M_TaskServerData);
        
    }

    UFUNCTION(Client)
    void Client_TaskProgressUpdate(int64 M_PlayerUID,FTaskServerData M_TaskServerData)
    {
        UTaskMgr::Get().Client_TaskProgressUpdate(M_PlayerUID,M_TaskServerData);
    }

    UFUNCTION(Server)
    void GetNtyPullUpData()
    {
        Client_BackNtyPullUpData(UBILogMgr::Get().NtyPullUpData);
    }

    UFUNCTION(Client)
    void Client_BackNtyPullUpData(FDSNtyPullUpData M_NtyPullUpData)
    {
        Log("Client_BackNtyPullUpData");
        UBILogMgr::Get().ClientSetDSNtyPullUpData(M_NtyPullUpData);
    }

}