class UGameTaskComponent_ST:UNeonTaskComponent
{

     TArray<FGameplayMessageListenerHandle> HandleList;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
		if (!TaskUtil_ST::IsTaskMap())
		{
            Warning(n"LogStateTree", "UGameTaskComponent_ST::BeginPlay : if (!TaskUtil_ST::IsTaskMap())");
			return;
		}

        AActor Oer = GetOwner();
        bool bIsInClient = Neon::IsClientOrStandalone(Oer);
        if(bIsInClient)
        {
           HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener( GameplayTags::Event_UI_Startvideo, this, n"PlayAudio", FStartVideoParam()));
        }
        
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                GPMSubSystem.UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
    }

    UFUNCTION()
    void PlayAudio(FGameplayTag Tag, FStartVideoParam StartVideoParam)
    {
        if(!StartVideoParam.bValue && StartVideoParam.MediaTag == MediaTagName::EnterLevel)
        {
            StartTaskTime_Server();
        }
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

    UFUNCTION(NetMulticast)
    void PlaySequence_NetMulticast(FString Path)
    {
        Log(f"PlaySequence_NetMulticast:{Path}");
		if (!TaskUtil_ST::GetFirstPlayerIsStandaloneOrAutonomousProxy())
		{
			return;
		}

        if(!Path.IsEmpty())
        {
            ULevelSequence Event = Cast<ULevelSequence>(LoadObject(this, Path));
            if (!IsValid(Event))
            {
                Error(f"PlaySequence_NetMulticast : if (!IsValid(Event)) {Path}");
                return;
            }

            FMovieSceneSequencePlaybackSettings Settings;
            //Settings.StartTime = 0.f;
            Settings.bAutoPlay = false;
            ALevelSequenceActor SequenceActor = nullptr;
            ULevelSequencePlayer SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(Event, Settings, SequenceActor);
            if (!IsValid(SequencePlayer))
            {
                Error(f"PlaySequence_NetMulticast : if (!IsValid(SequencePlayer)) {Path}");
                return;
            }

            // FMovieSceneSequencePlaybackParams PlaybackParams = FMovieSceneSequencePlaybackParams();
            // FMovieSceneSequencePlayToParams PlayToParams = FMovieSceneSequencePlayToParams();

            // PlaybackParams.Time = 0.0;
            // PlaybackParams.UpdateMethod = EUpdatePositionMethod::Play;
            // SequencePlayer.PlayTo(PlaybackParams, PlayToParams);
            SequencePlayer.Play();
        }
    }

    UFUNCTION(NetMulticast)
    void ShowTaskItemMsg_NetMulticast(FText TaskItemMsg)
    {
        Log(f"ShowTaskItemMsg_NetMulticast:{TaskItemMsg}");
        ClientGameUitls::ShowCommonTips(TaskItemMsg);
    }

    UFUNCTION(Server)
    void AddExcavatorProgress()
    {
        Log(f"GM AddExcavatorProgress");
        FTaskItemProgressData TaskItemProgressData;
        TaskItemProgressData.ItemActorId = 2100809;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_StateTree_Item_Progress, TaskItemProgressData);
    }

    UFUNCTION(Server)
    void StartTaskTime_Server()
    {
        UTaskDataProvider::Get().TaskGameStateComponent.StartTaskTime();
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

    //老版基类设备使用
    // UFUNCTION(Server)
    // void SendTaskMessageTag_Server(FGameplayTag GameTag, AInteractDeviceBase Device)
    // {
    //     //StateTree     发送交互第一步交互结束
    //     FTaskMessageStruct SendStruct;
    //     SendStruct.ItemActorId = Device.ActorId;
    //     SendStruct.TaskActorId = Device.TaskActorId;
    //     UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(Device,GameTag, SendStruct);
    // }
    //新版基类设备使用  如果有特殊需求则修改int32 ActorID
    UFUNCTION(Server)
    void SendTaskMessageTagN_Server(FGameplayTag GameTag, ANeonTaskItemActorBase Device, int32 ActorID = 0)
    {
        if(!Device.HasAuthority()) return;
        //StateTree     发送交互第一步交互结束
        FTaskMessageStruct SendStruct;
        SendStruct.ItemActorId = Device.ActorId;
        if(ActorID != 0)
        {
            SendStruct.ItemActorId = ActorID;
        }
        SendStruct.TaskActorId = Device.GetOuterLevelInstanceOwnerTaskActorGuid();
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(Device,GameTag, SendStruct);
    }

    /** 设置交互设备状态 客户端调用 只 用于切换至关闭状态*/
    UFUNCTION(Server)
    void SetDeviceState_Server(ANeonTaskItemActorBase InDevice, ETaskItemState DeviceState = ETaskItemState::State3)
    {
        if(IsValid(InDevice))
            InDevice.SetTaskItemState(DeviceState);
    }

    /** 角色在控制台提交物品 */
    UFUNCTION(Server)
    void PlayerSubmitItem(ANeonTaskItemActorBase Device, int64 PlayerUID, int32 ActorID, int32 BigSpawnerID, FVector SpawnerLoc)
    {
        float32 DisLen;
        AActor ItemActor = TaskUtil_ST::GetNearestLocationActor(SpawnerLoc,BigSpawnerID,DisLen);
        ATaskPickSpawnerItemActor SpawnerItemActor = Cast<ATaskPickSpawnerItemActor>(ItemActor);
        if(IsValid(SpawnerItemActor))
        {
            TArray<ANeonTaskItemActorBase> ItemActorList =  SpawnerItemActor.GetAllTaskItemActorSafe();
            for(auto KeyVaue : ItemActorList)
            {
                int32 CurActorId = ULocationActorSubsystem::Get().GetActorLocationId(KeyVaue);
                ACollectItem_ST Item = Cast<ACollectItem_ST>(KeyVaue);
                if(Item.OwnerPlayer == PlayerUID && (!Item.bHasGet))
                {
                    FTaskMessageStruct SendStruct;
                    SendStruct.ItemActorId = ActorID;
                    SendStruct.TaskActorId = Device.GetOuterLevelInstanceOwnerTaskActorGuid();
                    UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(Device,GameplayTags::Event_StateTree_Task_FinishActorInteraction, SendStruct);
                }
            }
        }
    }

    //gm
    UFUNCTION(Server)
    void SetTaskDone(FGuid InGuid)
    {
        Log(f"GM_SetTaskDone");
        UTaskGameStateComponent_ST TaskGameStateCp = TaskUtil_ST::GetTaskGameStateComponent();
        if(TaskGameStateCp != nullptr)
        {
            AScriptStateTreeStartActor CurStateTreeActor;
            for(auto KeyValue : UTaskDataProvider::Get().TaskActorList)
            {
                if(InGuid == KeyValue.GetValue().GetTaskContextActorUniqueId())
                {
                    CurStateTreeActor = KeyValue.GetValue();
                    break;
                }
            }
            if(CurStateTreeActor != nullptr)
            {
                CurStateTreeActor.SubmitRes();
                CurStateTreeActor.StopAllStateTreeComponent();
            }
        }
        
    }


    UFUNCTION(Server)
    void ResetCurTask(FGuid InGuid)
    {
        Log(f"GM_ResetCurTask");
        UTaskGameStateComponent_ST TaskGameStateCp = TaskUtil_ST::GetTaskGameStateComponent();
        if(TaskGameStateCp != nullptr)
        {
            AScriptStateTreeStartActor CurStateTreeActor;
            for(auto KeyValue : UTaskDataProvider::Get().TaskActorList)
            {
                if(InGuid == KeyValue.GetValue().GetTaskContextActorUniqueId())
                {
                    CurStateTreeActor = KeyValue.GetValue();
                    break;
                }
            }
            if(CurStateTreeActor != nullptr)
            {
                UTaskDataProvider::Get().ResetCurrentTaskData(InGuid);
                for(auto KeyValue :CurStateTreeActor.StateTreeCompnents)
                {
                    KeyValue.RestartLogic();
                }
                //CurStateTreeActor.SendMsgToAllPlayer_NetMulticast(GameplayTags::Event_StateTree_Task_TaskInfoChange);
            }
        }
        
    }


    UFUNCTION(Server)
    void SetTaskTargetDone(FGuid InGuid)
    {
        Log(f"GM_SetTaskTargetDone");
        UTaskGameStateComponent_ST TaskGameStateCp = TaskUtil_ST::GetTaskGameStateComponent();
        if(TaskGameStateCp != nullptr)
        {
            AScriptStateTreeStartActor CurStateTreeActor = UTaskDataProvider::Get().TaskActorList[InGuid];
            if(CurStateTreeActor != nullptr)
            {
                TaskStateTreeType::UTaskData_ST TaskData = UTaskDataProvider::Get().GetTaskData(InGuid);
                if(TaskData != nullptr)
                {
                    TaskStateTreeType::UTaskTarget_ST  TaskTarget = TaskData.GetLastActiveTaskTarget();
                    if(TaskTarget != nullptr)
                    {
                        
                        int32 Pram2 = TaskTarget.TargetStateParams[1];
                        //int32 CurNum = UTaskDataProvider::Get().GetServerIntParam1(CurStateTreeActor.GetTaskContextActorUniqueId(), TaskTarget.TargetIndex);
                        int32 NewNum = Pram2;
                        //UTaskDataProvider::Get().SetServerIntParam1(CurStateTreeActor.GetTaskContextActorUniqueId(), TaskTarget.TargetIndex, NewNum);
                        CurStateTreeActor.SetTargetStateIntParam1(TaskTarget.TargetIndex, NewNum);
                        // UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(CurStateTreeActor,GameplayTags::Event_StateTree_Task_TaskInfoChange,FTaskMessageStruct());
                        // CurStateTreeActor.SendMsgToAll_NetMulticast(GameplayTags::Event_StateTree_Task_TaskInfoChange);
                    }
                }
            }

            //ChangeTargetState_NetMulticast
        }
        
    }


    UFUNCTION(Server)
    void DoneAllTask()
    {
        Log(f"GM_DoneAllTask");
        UTaskGameStateComponent_ST TaskGameStateCp = TaskUtil_ST::GetTaskGameStateComponent();
        if(TaskGameStateCp != nullptr)
        {
            AScriptStateTreeStartActor CurStateTreeActor;
            for(auto KeyValue : UTaskDataProvider::Get().TaskActorList)
            {
                CurStateTreeActor = KeyValue.GetValue();
                CurStateTreeActor.SubmitRes();
                for(auto M_KeyValue :CurStateTreeActor.StateTreeCompnents)
                {
                    M_KeyValue.StopLogic("GM_DoneAllTask");
                }
            }
            TaskGameStateCp.EndTaskServer(EGameOverReson::WIN);
        }
        
    }


    UFUNCTION(Server)
    void SendCollectItem_Server(int64 M_PlayerUID,FVector CharacterLoc,int32 ActorId)
    {
        float32 DisLen;
        AActor ItemActor = TaskUtil_ST::GetNearestLocationActor(CharacterLoc,ActorId,DisLen);
        if(ItemActor != nullptr)
        {
            ATaskPickSpawnerItemActor SpawnerItemActor = Cast<ATaskPickSpawnerItemActor>(ItemActor);
            SpawnerItemActor.SendCollectItem_Server(M_PlayerUID,CharacterLoc);
        }

    }


    UFUNCTION(Server)
    void SendSubmitItem_Server(int64 M_PlayerUID,FVector CharacterLoc,int32 ActorId)
    {
        float32 DisLen;
        AActor ItemActor = TaskUtil_ST::GetNearestLocationActor(CharacterLoc,ActorId,DisLen);
        if(ItemActor != nullptr)
        {
            ATaskPickSpawnerItemActor SpawnerItemActor = Cast<ATaskPickSpawnerItemActor>(ItemActor);
            SpawnerItemActor.SendSubmitItem_Server(M_PlayerUID);
        }
    }


    // ServerRPC, 设置死亡原因,
    UFUNCTION(Server)
    void SendBoundaryDeath_Server(ALyraPlayerController PlayerController, FVector NewPosition)
    {
        if (PlayerController != nullptr)
        {
            UNeonPlayerRespawnComponent PlayerRespawnComp = PlayerController.GetComponentByClass(UNeonPlayerRespawnComponent);
            if (PlayerRespawnComp != nullptr)
            {
                FNeonRespawnRuntimeParams RuntimeParams = PlayerRespawnComp.GetRespawnRuntimeParams();
                RuntimeParams.DeathReason = EDeathReason::Boundary;
                // 设置死亡原因
                RuntimeParams.BoundaryLocation = NewPosition;
                PlayerRespawnComp.SetRespawnRuntimeParams(RuntimeParams);
            }

            // 发送死亡事件, 令玩家死亡
            ULyraAbilitySystemComponent LyraAbilitySystemComponent =  PlayerController.GetLyraAbilitySystemComponent();
            if (LyraAbilitySystemComponent != nullptr)
            {
                // 该事件Tag将会触发GA_Hero_Death
                LyraAbilitySystemComponent.SendGameplayEvent(GameplayTags::GameplayEvent_Death, FGameplayEventData());
            }
        }
    }

    UFUNCTION(Server)
    void SendToBoundaryPosition_Server(ALyraPlayerController PlayerController, FVector NewPosition)
    {
        if (PlayerController != nullptr)
        {
            UNeonPlayerRespawnComponent PlayerRespawnComp = PlayerController.GetComponentByClass(UNeonPlayerRespawnComponent);
            if (PlayerRespawnComp != nullptr)
            {
                FNeonRespawnRuntimeParams RuntimeParams = PlayerRespawnComp.GetRespawnRuntimeParams();
                RuntimeParams.DeathReason = EDeathReason::Boundary;
                RuntimeParams.BoundaryLocation = NewPosition;
                PlayerRespawnComp.SetRespawnRuntimeParams(RuntimeParams);
            }
        }
    }
}
