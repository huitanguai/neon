namespace TaskUtil
{

    UFUNCTION()
    int64 GetServerTime()
    {
        //FDateTime DateTime = FDateTime::Now();
        int64 Timestamp = 0;//DateTime.ToUnixTimestamp();
        AGameStateBase GameState = Gameplay::GetGameState();
        if(GameState != nullptr)
        {
            Timestamp = Math::FloorToInt(GameState.GetServerWorldTimeSeconds());
        }
        return Timestamp;//服务端开启时间 非时间戳
    }

    UFUNCTION()
    int64 GetServerMillTime()
    {
        // FDateTime DateTime = FDateTime::Now();
        // int64 Timestamp = DateTime.ToUnixTimestamp() * 1000 + DateTime.GetMillisecond();
        int64 Timestamp = 0;
        AGameStateBase GameState = Gameplay::GetGameState();
        if(GameState != nullptr)
        {
            Timestamp = Math::FloorToInt(GameState.GetServerWorldTimeSeconds() * 1000);
        }
        return Timestamp;//服务端开启时间 非时间戳
    }

    UFUNCTION()
    ANeonPlayerController GetPlayerController()
    {
        ANeonPlayerController BackData;
        APlayerController Pc = Gameplay::GetPlayerController(0);
        if(Pc != nullptr)
        {
            BackData = Cast<ANeonPlayerController>(Pc);
        }
        return BackData;
    }

    UFUNCTION()
    ALyraCharacter GetLyraCharacter()
    {
        ALyraCharacter BackData;
        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if(Character != nullptr)
        {
            BackData = Cast<ALyraCharacter>(Character);
        }
        return BackData;
    }

    UFUNCTION()
    int64 GetMyPlayerUID()
    {
        int64 BackData = 0;
        ALyraPlayerController PlayerController = GetPlayerController();
        if(PlayerController != nullptr)
        {
            ALyraPlayerState PlayerState = PlayerController.GetLyraPlayerState();
            if(PlayerState != nullptr)
            {
                BackData = PlayerState.GetPlayerUID();
            }
        }
        return BackData;
    }

    UFUNCTION()
    int64 GetPlayerUID(ALyraPlayerController PlayerController)
    {
        int64 BackData = 0;
        if(PlayerController != nullptr)
        {
            ALyraPlayerState PlayerState = PlayerController.GetLyraPlayerState();
            if(PlayerState != nullptr)
            {
                BackData = PlayerState.GetPlayerUID();
            }
        }
        return BackData;
    }

    UFUNCTION()
    int32 GetIntParam(TArray<int32>IntParamList,int32 Index)
    {
        int32 BackData = 0;
        if(!IntParamList.IsEmpty())
        {
            if(IntParamList.Num() > Index)
            {
                BackData = IntParamList[Index];
            }
        }
        return BackData;
    }

    UFUNCTION()
    FString GetStrParam(TArray<FString>IntParamList,int32 Index)
    {
        FString BackData;
        if(!IntParamList.IsEmpty())
        {
            if(IntParamList.Num() > Index)
            {
                BackData = IntParamList[Index];
            }
        }
        return BackData;
    }


    UFUNCTION()
    UGameTaskComponent GetTaskComponent()
    {
        UGameTaskComponent BackData;
        UTaskComponent Tp = Neon::GetTaskComponent(GetPlayerController());
        if(Tp != nullptr)
        {
            BackData = Cast<UGameTaskComponent>(Tp);
        }
        return BackData;
    }


    UTaskGameStateComponent GetTaskGameStateComponent()
    {
        UTaskGameStateComponent BackData;
        AGameStateBase GameState = Gameplay::GetGameState();
        if(GameState != nullptr)
        {
            ALyraGameState LyraGameState = Cast<ALyraGameState>(GameState);
            if(LyraGameState != nullptr)
            {
                BackData = LyraGameState.GetComponentByClass(UTaskGameStateComponent);
            }
        }
        
        return BackData;
    }


    //服务端函数
    UFUNCTION()
    TArray<ANeonAIBasePOIActor> GetAIActorList_Server(int32 ActorId)
    {
        TArray<ANeonAIBasePOIActor> BackData;
        BackData.Empty();
        TArray<AActor> FoundActors;
        Gameplay::GetAllActorsOfClass(ANeonAIBasePOIActor,FoundActors);
        for(auto & KeyValue : FoundActors)
        {
            ANeonAIBasePOIActor AiActor = Cast<ANeonAIBasePOIActor>(KeyValue);
            if(AiActor != nullptr && AiActor.ActorId == ActorId)
            {
                BackData.Add(AiActor);
            }
        }
        return BackData;
    }

    //服务端函数
    UFUNCTION()
    void SetAIActorActive_Server(int32 ActorId, bool bActive)
    {
        TArray<ANeonAIBasePOIActor> FoundActors = GetAIActorList_Server(ActorId);
        for(auto KeyValue : FoundActors)
        {
            KeyValue.SetActive(bActive);
        }
    }

    //服务端函数
    UFUNCTION()
    void SetAIActorPause_Server(int32 ActorId, bool bPause)
    {
        TArray<ANeonAIBasePOIActor> FoundActors = GetAIActorList_Server(ActorId);
        for(auto KeyValue : FoundActors)
        {
            KeyValue.SetPause(bPause);
        }
    }

    //服务端函数
    UFUNCTION()
    void SetAIFlowActive_Server(int32 ActorId,int32 FlowIndex, bool bActive)
    {
        TArray<ANeonAIBasePOIActor> FoundActors = GetAIActorList_Server(ActorId);
        for(auto KeyValue : FoundActors)
        {
            ANeonAIProcessPOIActor AiActor = Cast<ANeonAIProcessPOIActor>(KeyValue);
            if(AiActor != nullptr)
            {
                FName FlowName = FName(String::Conv_IntToString(FlowIndex));
                AiActor.SetFlowActive(FlowName,bActive);
                Log(f"SetAIFlowActive_Server{ActorId},{FlowName},{bActive}");
            }
        }
    }

    UFUNCTION()
    TArray<AActor> GetLocationActorList(int32 ActorId)
    {
        
        return TaskUtil_ST::GetLocationActorList(ActorId);
    }

    UFUNCTION()
    UTaskNodeBase MakeTaskNode(UObject Outer,int32 TargetType)
    {
        UTaskNodeBase Node;

        if(TargetType == HallTaskDef::TaskTargetMode::Score_1001)
        {
            Node = NewObject(Outer,UTaskScoreNode);
        }else if(TargetType == HallTaskDef::TaskTargetMode::Monster_1002)
        {
            Node = NewObject(Outer,UTaskKillMonsterNode);
        }else if(TargetType == HallTaskDef::TaskTargetMode::Item_2001)
        {
            Node = NewObject(Outer,UTaskCollectItemNode);
        }

        return Node;
    }

    UFUNCTION()
    FString SecondsToHMS(float Seconds)
    {
        // int32 Hours = Math::FloorToInt(Seconds / 3600);
        // int32 Minutes = Math::FloorToInt((Seconds % 3600) / 60);
        // int32 Secs = Math::FloorToInt(Seconds % 60);
        // return FString::Format("{00}:{01}:{02}",Hours,Minutes,Secs);
        return Neon::TimeToString(Math::CeilToInt(Seconds));

    }
    UFUNCTION()
    void BindKey(UObject Listener,FName InputkeyFuc)
    {
        if(Listener != nullptr)
        {
             ANeonPlayerController PlayerController = GetPlayerController();
            if(PlayerController != nullptr)
            {
                PlayerController.OnInputKeyDelegate.AddUFunction(Listener,InputkeyFuc);
            }
        }else
        {
            Log(f"BindKey Listener is Null");
        }
    }

    UFUNCTION()
    void UnBindKey(UObject Listener,FName InputkeyFuc)
    {
        ANeonPlayerController PlayerController = GetPlayerController();
        if(PlayerController != nullptr)
        {
            PlayerController.OnInputKeyDelegate.Unbind(Listener,InputkeyFuc);
        }
    }

    UFUNCTION()
    bool GetBit32(int32 InValue, int32 Index)
    {
        return ((InValue >> Index) & 1) > 0;
    }

    UFUNCTION()
    int32 SetBit32(int32 InValue, int32 Index, bool bItValue)
    {
        if (bItValue)
        {
            return InValue | (1 << Index);
        }
        else 
        {
            return InValue & ~(1 << Index);
        }
    }



    UFUNCTION()
    void SetTaskStage(ETaskStage TaskStage)
    {
        UTaskDataProvider TaskMgr = UTaskDataProvider::Get();
        if(TaskMgr != nullptr)
        {
            TaskMgr.TaskStage = TaskStage;
        }
    }

    ETaskStage GetTaskStage()
    {
        ETaskStage TaskStage = ETaskStage::Other;
        UTaskDataProvider TaskMgr = UTaskDataProvider::Get();
        if(TaskMgr != nullptr)
        {
            TaskStage = TaskMgr.TaskStage;
        }
        return TaskStage;
    }

    FStateTreeEvent GetTaskTrigerEvent(FGameplayTag InTag, FInstancedStruct InPayload, FName InOrigin)
    {
        FStateTreeEvent BackData;
        BackData.Tag = InTag;
        BackData.Payload = InPayload;
        BackData.Origin = InOrigin;
        return BackData;
    }

    UFUNCTION()
    void SetFlag(ESTTaskFlagEnum Flag,bool bValue)
    {
        UTaskDataProvider TaskDataProvider = UTaskDataProvider::Get();
        if(TaskDataProvider != nullptr)
        {
            TaskDataProvider.SetFlag(Flag,bValue);
        }
        
    }

    UFUNCTION()
    bool GetFlag(ESTTaskFlagEnum Flag)
    {
        bool bBackData = false;
        UTaskDataProvider TaskDataProvider = UTaskDataProvider::Get();
        if(TaskDataProvider != nullptr)
        {
            bBackData = TaskDataProvider.GetFlag(Flag);
        }
        return bBackData;
    }

    UFUNCTION()
    void AddBuoyActor(FString ActorName , AActor Acotr)
    {
        UTaskDataProvider TaskMgr = UTaskDataProvider::Get();
        if(TaskMgr != nullptr)
        {
            TaskMgr.AddBuoyActor(ActorName,Acotr);
        }
    }

    UFUNCTION()
    void RemoveBuoyActor(FString ActorName)
    {
        UTaskDataProvider TaskMgr = UTaskDataProvider::Get();
        if(TaskMgr != nullptr)
        {
            TaskMgr.RemoveBuoyActor(ActorName);
        }
    }

    //DS 发PB协议
    UFUNCTION()
    bool SendPbMsgToGameServer(int32 PbMesgID, UBaseProtobufMsgObject Msg)
    {
        return UNeonDsSysMgr::Get().DsLogicSubSys.SendPbMsgToGameServer(PbMesgID,Msg);
    }

    ALyraPlayerController GetPlayerControllerByPlayerUID(int64 PlayerUID)
    {
        ALyraPlayerController BackData;
        TArray<ALyraPlayerController> PcList = Neon::FindAllPCList(GetCurrentWorld());
        for(auto Value : PcList)
        {
            int64 PUID = GetPlayerUID(Value);
            if(PlayerUID == PUID)
            {
                BackData = Value;
                break;
            }
        }
        return BackData;
    }


    UFUNCTION()
    UGameTaskComponent GetTaskComponentByPlayerUID(int64 PlayerUID)
    {
        UGameTaskComponent BackData;
        ALyraPlayerController PlayerController = GetPlayerControllerByPlayerUID(PlayerUID);
        if(PlayerController != nullptr)
        {
            BackData = PlayerController.GetComponentByClass(UGameTaskComponent);
            // UTaskComponent Tp = Neon::GetTaskComponent(PlayerController);
            // if(Tp != nullptr)
            // {
            //     BackData = Cast<UGameTaskComponent>(Tp);
            // }
        }
        return BackData;
    }

    UFUNCTION()
    TArray<FHallTaskRewardItem> GetHallTaskAwardItem(FTableCfg_TaskNormal& TaskNormal)
    {
        TArray<FHallTaskRewardItem> BackData;
        BackData.Empty();
        if(TaskNormal.Reward1ItemID > 0 && TaskNormal.Reward1ItemCount > 0)
        {
            FHallTaskRewardItem RewardItem;
            RewardItem.CfgID = TaskNormal.Reward1ItemID;
            RewardItem.Count = TaskNormal.Reward1ItemCount;
            BackData.Add(RewardItem);
        }

        if(TaskNormal.Reward2ItemID > 0 && TaskNormal.Reward2ItemCount > 0)
        {
            FHallTaskRewardItem RewardItem;
            RewardItem.CfgID = TaskNormal.Reward2ItemID;
            RewardItem.Count = TaskNormal.Reward2ItemCount;
            BackData.Add(RewardItem);
        }

        if(TaskNormal.Reward3ItemID > 0 && TaskNormal.Reward3ItemCount > 0)
        {
            FHallTaskRewardItem RewardItem;
            RewardItem.CfgID = TaskNormal.Reward3ItemID;
            RewardItem.Count = TaskNormal.Reward3ItemCount;
            BackData.Add(RewardItem);
        }

        if(TaskNormal.Reward4ItemID > 0 && TaskNormal.Reward4ItemCount > 0)
        {
            FHallTaskRewardItem RewardItem;
            RewardItem.CfgID = TaskNormal.Reward4ItemID;
            RewardItem.Count = TaskNormal.Reward4ItemCount;
            BackData.Add(RewardItem);
        }

        if(TaskNormal.Reward5ItemID > 0 && TaskNormal.Reward5ItemCount > 0)
        {
            FHallTaskRewardItem RewardItem;
            RewardItem.CfgID = TaskNormal.Reward5ItemID;
            RewardItem.Count = TaskNormal.Reward5ItemCount;
            BackData.Add(RewardItem);
        }
        
        return BackData;
    }




    

}