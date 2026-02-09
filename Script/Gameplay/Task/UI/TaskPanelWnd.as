class UTaskPanelWnd : UWndBase
{
    UTaskpanel TaskPanelWidget;

    TMap<FGuid,UTaskItemBase> TaskItemWidget_ST;

    TArray<FGameplayMessageListenerHandle> HandleList;

    bool bIsInitTask = false;

    ALyraPlayerState CurLPS = nullptr;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        TaskPanelWidget = Cast<UTaskpanel>(UMGWidget);
        if (UTaskDataProvider::Get().bRestoreComplete)
        {
            InitPanel_ST();
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        FGameplayMessageListenerHandle Handle10 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_AcceptTask,this,n"AcceptRes_ST",FTaskMessageStruct());
        FGameplayMessageListenerHandle Handle11 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_TaskSubmit,this,n"SubmitRes_ST",FTaskMessageStruct());
        FGameplayMessageListenerHandle Handle12 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_TaskReconnect,this,n"TaskGetInfo_ST",FTaskMessageStruct());
        FGameplayMessageListenerHandle Handle13 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_Offline,this,n"OnPlayerOffline",FLyraVerbMessage());
        HandleList.Add(Handle10);
        HandleList.Add(Handle11);
        HandleList.Add(Handle12);
        HandleList.Add(Handle13);

        UTaskCountdown TaskCountdown = Cast<UTaskCountdown>(UMGWidget.FindChildWidget(n"WBP_TaskCountdown"));
        if(TaskCountdown != nullptr)
        {
            TaskCountdown.OnShow();
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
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

        for(auto KeyValue:TaskItemWidget_ST)
        {
            KeyValue.GetValue().DestructEvent();
        }
        TaskItemWidget_ST.Empty();
        bIsInitTask = false;
        TaskPanelWidget.VBox_MainMission.ClearChildren();
        TaskPanelWidget.VBox_BranchMission.ClearChildren();
    }

    UTaskItemBase GetTaskWidget_ST(FGuid InGuid)
    {
        UTaskItemBase Widget;
        if (TaskItemWidget_ST.Contains(InGuid))
        {
            Widget = TaskItemWidget_ST[InGuid];
        } 

        return Widget;
    }

    void CreateTaskWidget_ST(FGuid InGuid, TaskStateTreeType::UTaskData_ST InTaskData)
    {
        UUserWidget Widget;
        if(InTaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
        {
            Widget = WidgetBlueprint::CreateWidget(TaskPanelWidget.MainMissionItemClass, TaskUtil::GetPlayerController());
            TaskPanelWidget.VBox_MainMission.AddChild(Widget);
        }
        else
        {
            Widget = WidgetBlueprint::CreateWidget(TaskPanelWidget.BranchMissionItemClass, TaskUtil::GetPlayerController());
            TaskPanelWidget.VBox_BranchMission.AddChild(Widget);
        }

        if(Widget == nullptr)
        {
            Warning(n"LogStateTree", "UTaskpanel::CreateTaskWidget_ST : if(Widget == nullptr)");
            return;
        }

        UTaskItemBase TaskWidget = Cast<UTaskItemBase>(Widget);
        TaskWidget.ShowTaskWidget_ST(InTaskData.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine);
        TaskWidget.SetData_ST(InTaskData);
        TaskWidget.ConstructEvent_ST();
        if (InTaskData.TaskState == TaskStateTreeType::ETaskState::Done)
        {
            TaskWidget.SetTaskFinished(true);
        }

        TaskItemWidget_ST.Add(InGuid, TaskWidget);
        //ShowTaskWidget_ST(InGuid, false);
    }

    void ShowTaskWidget_ST(FGuid InGuid, bool bIsShow)
    {
        UTaskItemBase Widget = GetTaskWidget_ST(InGuid);

        if(Widget == nullptr)
        {
            Warning(n"LogStateTree", "UTaskpanel::ShowTaskWidget_ST if(Widget == nullptr)");
            return;
        }

        Widget.ShowTaskWidget_ST(bIsShow);
    }


    void InitPanel_ST()
    {
        if (bIsInitTask)
        {
            return;
        }

        bIsInitTask = true;

        TArray<TaskStateTreeType::UTaskData_ST> TaskList;
        TArray<TaskStateTreeType::UTaskData_ST> PeddingAddTaskList;

        TaskItemWidget_ST.Empty();
        TaskPanelWidget.VBox_MainMission.ClearChildren();
        TaskPanelWidget.VBox_BranchMission.ClearChildren();

        for(auto It : UTaskDataProvider::Get().TaskList)
        {
            auto TaskData = It.GetValue();
            if (!IsValid(TaskData))
            {
                Warning(n"LogStateTree", "UTaskpanel::InitPanel_ST : if (!IsValid(It.GetValue()))");
                continue;
            }

            if (TaskData.TaskState == TaskStateTreeType::ETaskState::Done)
            {
                TaskList.Add(TaskData);
            }
            else if (TaskData.TaskState != TaskStateTreeType::ETaskState::Init)
            {
                PeddingAddTaskList.Add(TaskData);
            }
        }

        if (!PeddingAddTaskList.IsEmpty())
        {
            TaskList.Append(PeddingAddTaskList);
        }

        for (auto It : TaskList)
        {
            if (TaskItemWidget_ST.Contains(It.OwnerTaskContextActor))
            {
                continue;
            }

            Log(n"LogStateTree", f"UTaskpanel::InitPanel_ST : CreateTaskWidget_ST : {String::Conv_IntToString(It.TaskId)}"); // NT

            CreateTaskWidget_ST(It.OwnerTaskContextActor, It);

            if (!TaskItemWidget_ST.Contains(It.OwnerTaskContextActor))
            {
                Warning(n"LogStateTree", "UTaskpanel::InitPanel_ST : if (!TaskItemWidget_ST.Contains(It.OwnerTaskContextActor))");
                continue;
            }

            //TaskItemWidget_ST[It.OwnerTaskContextActor].EnterAnimation();
        }

        ViewUtil::SetActive(TaskPanelWidget.WBP_TIps_StatusList, false);
    }



    UFUNCTION()
    void AcceptRes_ST(FGameplayTag GameTag, FTaskMessageStruct InTaskMessageStruct)
    {
        Log(n"LogStateTree", "UTaskpanel::AcceptRes_ST");

        if (!UTaskDataProvider::Get().HasTaskData_ST(InTaskMessageStruct.TaskActorId))
        {
            Warning(n"LogStateTree", "UTaskpanel::AcceptRes_ST : if (!UTaskDataProvider::Get().HasTaskData_ST(InTaskMessageStruct.TaskActorId))");
            return;
        }

        TaskStateTreeType::UTaskData_ST& TaskData = UTaskDataProvider::Get().GetTaskDataRef(InTaskMessageStruct.TaskActorId);

        Log(n"LogStateTree", f"UTaskpanel::AcceptRes_ST : CreateTaskWidget_ST : {String::Conv_IntToString(TaskData.TaskId)}"); // NT

        CreateTaskWidget_ST(InTaskMessageStruct.TaskActorId, TaskData);
    }


    UFUNCTION()
    void TaskGetInfo_ST(FGameplayTag GameTag, FTaskMessageStruct MsgData)
    {
        InitPanel_ST();
    }


    UFUNCTION()
    void SubmitRes_ST(FGameplayTag GameTag, FTaskMessageStruct InMsg)
    {
       if(TaskItemWidget_ST.Contains(InMsg.TaskActorId))
       {
           UTaskItemBase Item = TaskItemWidget_ST[InMsg.TaskActorId];
           Item.SetTaskFinished(true);
           Item.SetTaskProgressVis(false,true);
       }
    }

    UFUNCTION()
    void OnPlayerOffline(FGameplayTag GameTag, FLyraVerbMessage Message)
    {
        ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(Message.Instigator);
        if (!IsValid(LyraCharacter)) return;
        ALyraPlayerState LPS = LyraCharacter.GetLyraPlayerState();
        if (!IsValid(LPS)) return;

        CurLPS = LPS;
        System::SetTimer(this, f"DelayGetPlayerData", 0.5f, false);
    }

    UFUNCTION()
    void DelayGetPlayerData()
    {
        if(!IsValid(CurLPS)) return;

        ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return;
        }

        int64 PlayerUID = CurLPS.GetPlayerUID();
        FString PlayerName = CurLPS.GetPlayerName();
        FWholeGameCountData PlayerCountData= GS.GetPlayerCountData(PlayerUID);
        Log(f"UTaskpanel OnPlayerOffline PlayerUID:{PlayerUID} PlayerName:{PlayerName} bOffline:{PlayerCountData.bOffline}");
        ViewUtil::SetActive(TaskPanelWidget.WBP_TIps_StatusList, true);

        FText PlayerStatus = PlayerCountData.bOffline ? NeonL10N::GetCodeText("Disconnected") : NeonL10N::GetCodeText("Connected");
        TaskPanelWidget.WBP_TIps_StatusList.SetData(FText::FromString(PlayerName), PlayerStatus);
        CurLPS = nullptr;
    }


    UFUNCTION()
    void LoadingScreen(FGameplayTag GameTag, FLoadingScreenParam TaskIdMsg)
    {
    //    if(TaskIdMsg.InFlag == "end")
    //    {
    //         GetTaskInfoReq();
    //    }
    }

}