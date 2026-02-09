UCLASS()
class UTaskItemBase:UUserWidget
{

    UPROPERTY()
    TaskStateTreeType::UTaskData_ST TaskData_ST;

    UPROPERTY()
    int32 NodeIndex = 0;

    TArray<FGameplayMessageListenerHandle> HandleList;

    FTimerHandle TimeHandle;

    // UPROPERTY(BindWidget)
    // UCanvasPanel Canvas_TaskCompleted;

    FTimerHandle LaterActiveWidgetHandle;
    FTimerHandle CheckLocationHandle;

    bool bIsPlayerInRange = false;

    bool bCurShowItem = false;

    UFUNCTION()
    void ConstructEvent_ST()
    {
        // StateTree
        // FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(UTaskDataProvider::Get().TaskActorList[TaskData_ST.OwnerTaskContextActor], GameplayTags::Event_StateTree_Task_TaskActiveUpdate,this,n"ReceivedTaskActiveUpdate_ST",FTaskMessageStruct());
        // FGameplayMessageListenerHandle Handle2 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(UTaskDataProvider::Get().TaskActorList[TaskData_ST.OwnerTaskContextActor], GameplayTags::Event_StateTree_Task_TaskInfoChange,this,n"ReceivedTaskInfoUpdate_ST",FTaskMessageStruct());

        FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_TaskActiveUpdate,this,n"ReceivedTaskActiveUpdate_ST",FTaskMessageStruct());
        FGameplayMessageListenerHandle Handle2 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_TaskInfoChange,this,n"ReceivedTaskInfoUpdate_ST",FTaskMessageStruct());
        FGameplayMessageListenerHandle Handle3 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_OnTaskActorClientLogin,this,n"ReceivedTaskInfoUpdate_ST",FTaskMessageStruct());
        HandleList.Add(Handle1);
        HandleList.Add(Handle2);
        HandleList.Add(Handle3);
    }

    UFUNCTION()
    void DestructEvent()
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
        System::ClearAndInvalidateTimerHandle(CheckLocationHandle);
    }

    UFUNCTION()
    void ReceivedTaskActiveUpdate_ST(FGameplayTag GameTag, FTaskMessageStruct InTaskMessageStruct)
    {
        if(TaskData_ST.OwnerTaskContextActor == InTaskMessageStruct.TaskActorId)
        {
            TaskActiveUpdate_ST();
        }
    }

    UFUNCTION()
    void ReceivedTaskInfoUpdate_ST(FGameplayTag GameTag, FTaskMessageStruct InTaskMessageStruct)
    {
        if(TaskData_ST.OwnerTaskContextActor == InTaskMessageStruct.TaskActorId)
        {
            TaskInfoUpdate_ST();
        } 
    }

    UFUNCTION(BlueprintEvent)
    void SetTaskFinished(bool bIsFinished)
    {

    }

    UFUNCTION(BlueprintEvent)
    void SetTaskProgressVis(bool bVisible,bool bIsST)
    {

    }


    UFUNCTION(BlueprintEvent)
    void SetData_ST(TaskStateTreeType::UTaskData_ST M_TaskData)
    {
        TaskData_ST = M_TaskData;
        SetTaskProgressVis(false,true);
        UpdateTaskName_ST();
        CheckLocationAndTryShowItem();
    }



    UFUNCTION(BlueprintEvent)
    void TaskActiveUpdate_ST()
    {
        CheckLocationAndTryShowItem();
    }

    UFUNCTION(BlueprintEvent)
    void TaskInfoUpdate_ST()
    {
        CheckLocationAndTryShowItem();
    }

    UFUNCTION(BlueprintEvent)
    void ShowTaskWidget_ST(bool bIsShow)
    {
        ViewUtil::SetActive(this, bIsShow);
    }

    UFUNCTION(BlueprintEvent)
    void ShowItemDetail_ST()
    {
        //ViewUtil::SetActive(Canvas_TaskCompleted,false);
        Log(n"LogStateTree", f"UTaskItemBase::ShowItemDetail_ST() : TaskId {String::Conv_IntToString(TaskData_ST.TaskId)}  TaskState {String::Conv_IntToString(uint8(TaskData_ST.TaskState))}");

        if(TaskData_ST.TaskState == TaskStateTreeType::ETaskState::Active && CanShowDetail())
        {
            UpdateTaskProgress_ST();
            SetTaskProgressVis(true,true);
            if (!bCurShowItem)
            {
                bCurShowItem = true;
                EnterAnimation();
            }
            if(TaskData_ST.RuntimeTaskType == TaskStateTreeType::ETaskType::Branch)
            {
                ShowTaskWidget_ST(true);
            }
        }else
        {
            SetTaskProgressVis(false,true);
            LaterActiveWidgetHandle = System::SetTimer(this,f"LaterActiveItemFuc_ST",0.3,false);
            if (bCurShowItem)
            {
                bCurShowItem = false;
                //SetTaskProgressVis(false,true);
                ExitAnimation();
                //System::SetTimer(this,f"LaterActiveItemFuc_ST",0.3,false);
            }
        }
    }

    UFUNCTION()
    void LaterActiveItemFuc_ST()
    {
        System::ClearAndInvalidateTimerHandle(LaterActiveWidgetHandle);
        if(TaskData_ST.RuntimeTaskType == TaskStateTreeType::ETaskType::Branch)
        {
            ShowTaskWidget_ST(false);
        }
    }

    UFUNCTION(BlueprintEvent)
    void UpdateTaskProgress_ST()
    {

    }

    UFUNCTION(BlueprintEvent)
    void EnterAnimation()
    {

    }

    UFUNCTION(BlueprintEvent)
    void ExitAnimation()
    {
        
    }

    void UpdateTaskName_ST()
    {
    }

    void CheckVisiable()
    {
        if (TaskData_ST.RuntimeTaskType == TaskStateTreeType::ETaskType::MainLine)
        {
            if (TaskData_ST.TaskState != TaskStateTreeType::ETaskState::Init && !ViewUtil::GetActive(this))
            {
                Warning(n"LogStateTree", f"UTaskItemBase::CheckVisiable : if (TaskData_ST.TaskState != TaskStateTreeType::ETaskState::Init && !ViewUtil::GetActive(this)) TaskId {String::Conv_IntToString(TaskData_ST.TaskId)}");
                ShowTaskWidget_ST(true);
            }
        }
        else if (TaskData_ST.RuntimeTaskType == TaskStateTreeType::ETaskType::Branch)
        {
            if (TaskData_ST.TaskState == TaskStateTreeType::ETaskState::Active && CanShowDetail() && !ViewUtil::GetActive(this) && !System::IsValidTimerHandle(LaterActiveWidgetHandle))
            {
                Warning(n"LogStateTree", f"UTaskItemBase::CheckVisiable : if (TaskData_ST.TaskState == TaskStateTreeType::ETaskState::Active && CanShowDetail() && !ViewUtil::GetActive(this) && !System::IsValidTimerHandle(LaterActiveWidgetHandle)) TaskId {String::Conv_IntToString(TaskData_ST.TaskId)}");
                ShowTaskWidget_ST(true);
            }
        }
    }

    UFUNCTION()
    void CheckLocationAndTryShowItem()
    {
        float GoalDistance_Meter = TaskData_ST.TaskConfig.TaskActiveDis;
        APawn PlayerPawn = GetOwningPlayerPawn();

        if (!IsValid(PlayerPawn))
        {
            float NextInterval = GetOptimalInterval(500);
            System::ClearAndInvalidateTimerHandle(CheckLocationHandle);
            CheckLocationHandle = System::SetTimerByName(this, n"CheckLocationAndTryShowItem", NextInterval, bLooping=false);
            Log(n"LogStateTree", f"UTaskItemBase::CheckLocationAndTryShowItem : if (!IsValid(PlayerPawn)) Maybe Player Is Die");
            return;
        }

        float Distance = (PlayerPawn.GetActorLocation() - TaskData_ST.TaskActorServerLocation).Size();

        bool bNewResult = (Distance / 100.0f) < GoalDistance_Meter;

        if (bNewResult != bIsPlayerInRange)
        {
            bIsPlayerInRange = bNewResult;

            // 获取 LevelData 来判断是否为撤离任务
            bool bIsEvacTask = false;
            FTaskLineDesc_ST InLevelData;
            if (UTaskDataProvider::Get().GetTaskLineDesc(InLevelData))
            {
                if (InLevelData.EndTask.Contains(TaskData_ST.TaskId))
                {
                    bIsEvacTask = true;
                }
            }

            if (bIsEvacTask)
            {
                UTaskGameStateComponent_ST TaskStateComp = UTaskDataProvider::Get().TaskGameStateComponent;
                if (IsValid(TaskStateComp))
                {
                    if (bIsPlayerInRange)
                        TaskStateComp.OnEnterEvacArea(TaskData_ST.TaskId);
                    else
                        TaskStateComp.OnExitEvacArea(TaskData_ST.TaskId);
                }
            }
            UpdateTaskName_ST();
        }

        ShowItemDetail_ST();
        CheckVisiable();

        // 这里应该是按照接近边界的距离。
        float NextInterval = GetOptimalInterval(Math::Abs(Distance - GoalDistance_Meter*100.f));
        System::ClearAndInvalidateTimerHandle(CheckLocationHandle);
        CheckLocationHandle = System::SetTimerByName(this, n"CheckLocationAndTryShowItem", NextInterval, bLooping=false);
    }

    float GetOptimalInterval(float Distance)
    {
        if (Distance < 300)
        {
            return 0.3f;
        }

        if (Distance < 800)
        {
            return 0.7f;
        }

        if (Distance < 2000)
        {
            return 2.f;
        }

        if (Distance < 6000)
        {
            return 5.f;
        }

        return 10.0f;    
    }

    bool CanShowDetail()
    {
        Log(n"LogStateTree", f"UTaskItemBase::CanShowDetail Begin\t: TaskId {String::Conv_IntToString(TaskData_ST.TaskId)}");
        Log(n"LogStateTree", f"\t\t\tbIsPlayerInRange {bIsPlayerInRange}");

        bool Result = false;
        for (int i=0; i<TaskData_ST.TargetDatas.Num(); ++i)
        {
            Log(n"LogStateTree", f"\t\t\tTaskData_ST.TargetDatas[i].Desc\t\t{TaskData_ST.TargetDatas[i].Desc}");
            Log(n"LogStateTree", f"\t\t\tTaskData_ST.TargetDatas[i].TargetState\t\t{String::Conv_IntToString(uint8(TaskData_ST.TargetDatas[i].TargetState))}");
            FString TargetParams;
            for (auto It : TaskData_ST.TargetDatas[i].TargetStateParams)
            {
                TargetParams.Append(String::Conv_IntToString(It) + "\t");
            }
            Log(n"LogStateTree", f"\t\t\tTaskData_ST.TargetDatas[i].TargetStateParams\t\t{TargetParams}");
            if (TaskData_ST.TargetDatas[i].TargetState == TaskStateTreeType::ETaskTargetState::Active)
            {
                if (!TaskData_ST.TaskWidgetData.TargetWidgetDatas.IsValidIndex(i))
                {
                    continue;
                }

                if (!TaskData_ST.TaskWidgetData.TargetWidgetDatas[i].bIsShow)
                {
                    continue;
                }

                Result = bIsPlayerInRange;
                break;
            }
        }

        Log(n"LogStateTree", f"\t\t\tResult {Result}");
        Log(n"LogStateTree", f"UTaskItemBase::CanShowDetail End\t: TaskId {String::Conv_IntToString(TaskData_ST.TaskId)}");

        return Result;
    }
}