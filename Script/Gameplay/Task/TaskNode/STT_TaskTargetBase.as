USTRUCT()
struct FTaskTargetCfgParams
{
    UPROPERTY(DisplayName = "目标描述Key")
    int32 DescKey;

    //总进度
    UPROPERTY(DisplayName = "目标进度")
    int32 TotalTimes;

    UPROPERTY(DisplayName = "初始显示任务目标UI")
    bool bDefaultShowUI = true;

    UPROPERTY(DisplayName = "任务目标UI类型")
    TaskStateTreeType::ETaskProgressBarType UIType = TaskStateTreeType::ETaskProgressBarType::Normal;

    UPROPERTY(DisplayName = "进度条是否倒计时", Meta = (EditCondition = "UIType == ETaskProgressBarType::Time", EditConditionHides))
    bool bRevertTime = false;

    UPROPERTY(DisplayName = "格式化参数", Meta = (EditCondition = "UIType == ETaskProgressBarType::Formatting", EditConditionHides))
    TArray<int32> FormatParams;

    UPROPERTY(DisplayName = "格式化参数是否读取本地化文本", Meta = (EditCondition = "UIType == ETaskProgressBarType::Formatting", EditConditionHides))
    bool bFormatFromDT = true;
}

UCLASS(Meta = (DisplayName = "通用任务目标", Category = "任务系统|任务目标"))
class USTT_TaskTargetBase : USTT_TaskBase
{
    USTT_TaskTargetBase()
    {
        bAutoFinish = true;
    }

    UPROPERTY(DisplayName = "任务目标参数")
    FTaskTargetCfgParams TargetParams;

    UPROPERTY(Category = "Output", DisplayName = "任务目标索引")
    int32 TargetIndex = -1;

    UPROPERTY(Category = "OutPut", DisplayName = "当前进度")
    int32 ReceivedTimes = 0;

    UPROPERTY(DisplayName = "监听器-进度加一")
    FStateTreeDelegateListener AddProgressListener;

    UPROPERTY(DisplayName = "监听器-进度减一")
    FStateTreeDelegateListener SubProgressListener;

    UPROPERTY(DisplayName = "监听器-进度清空")
    FStateTreeDelegateListener ClearProgressListener;

    UPROPERTY(DisplayName = "监听器-完成进度")
    FStateTreeDelegateListener CompleteProgressListener;

    UPROPERTY(Category = "Output", DisplayName = "触发器-进度变更")
    FStateTreeDelegateDispatcher ProgressChangedDispatcher;

    UPROPERTY(Category = "Output", DisplayName = "触发器-进度完成")
    FStateTreeDelegateDispatcher CompleteDispatcher;

    TArray<FGameplayMessageListenerHandle> HandleList;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_TaskTargetBase::LatentEnterState");
        Super::LatentEnterState(Transition);

        if (!IsValid(TaskContextActor))
        {
            Warning(n"LogStateTree", f"USTT_TaskTargetBase::LatentEnterState : Can't Cast ContextActor To Type AScriptStateTreeStartActor!");
            return;
        }

        ReceivedTimes = 0;
        TargetIndex = TaskContextActor.AddTaskTarget(TargetParams);
        if (TargetIndex < 0)
        {
            Warning(n"LogStateTree", f"USTT_TaskTargetBase::LatentEnterState : if (TargetIndex < 0)");
            return;
        }

        auto TaskData = UTaskDataProvider::Get().GetTaskData(TaskContextActor.GetTaskContextActorUniqueId());
        if (!IsValid(TaskData))
        {
            Warning(n"LogStateTree", f"USTT_TaskTargetBase::LatentEnterState : if (!IsValid(TaskData))");
            return;
        }

        ChangeTargetState(TaskStateTreeType::ETaskTargetState::Active);

        BindEvent();
    }

    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Super::ExitState(Transition);
    }

    UFUNCTION(BlueprintEvent)
    void BindEvent()
    {
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(GetTaskContextActor(),GameplayTags::Event_StateTree_Task_TaskInfoChange, this, n"OnTaskInfoChange", FTaskMessageStruct()));

        FStateTreeDynamicDelegate DynDelegate1;
        DynDelegate1.BindUFunction(this, FName("OnAddProgress"));
        BindDelegate(AddProgressListener, DynDelegate1);

        FStateTreeDynamicDelegate DynDelegate2;
        DynDelegate2.BindUFunction(this, FName("OnSubProgress"));
        BindDelegate(SubProgressListener, DynDelegate2);

        FStateTreeDynamicDelegate DynDelegate3;
        DynDelegate3.BindUFunction(this, FName("OnClearProgress"));
        BindDelegate(ClearProgressListener, DynDelegate3);

        FStateTreeDynamicDelegate DynDelegate4;
        DynDelegate4.BindUFunction(this, FName("OnCompleteProgress"));
        BindDelegate(CompleteProgressListener, DynDelegate4);
    }

    UFUNCTION()
    void OnAddProgress()
    {
        ReceivedTimes = GetServerIntParam1() + 1;
        SetTaskStateParam1(ReceivedTimes);
    }

    UFUNCTION()
    void OnSubProgress()
    {
        ReceivedTimes = GetServerIntParam1() - 1;
        SetTaskStateParam1(ReceivedTimes);
    }

    UFUNCTION()
    void OnClearProgress()
    {
        ReceivedTimes = 0;
        SetTaskStateParam1(ReceivedTimes);
    }

    UFUNCTION()
    void OnCompleteProgress()
    {
        ReceivedTimes = TargetParams.TotalTimes;
        SetTaskStateParam1(ReceivedTimes);
    }

    UFUNCTION(BlueprintOverride)
    void ExitStateInternal()
    {
        Super::ExitStateInternal();

        for (auto It : HandleList)
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(It);
        }

        ChangeTargetState(TaskStateTreeType::ETaskTargetState::Done);
        BroadcastDelegate(CompleteDispatcher);
    }

    UFUNCTION()
    void OnTaskInfoChange(FGameplayTag InGameplayTag, FTaskMessageStruct InMsg)
    {
        ReceivedTimes = GetServerIntParam1();
        TargetParams.TotalTimes = GetServerIntParam2();
        BroadcastDelegate(ProgressChangedDispatcher);
        if (ReceivedTimes >= TargetParams.TotalTimes)
        {
            bIsFinish = true;
            ExitStateInternal();

            if (bAutoFinish)
            {
                FinishTask(true);
            }
        }
    }

    UFUNCTION(BlueprintCallable, Category = "NEON任务系统|任务|任务目标")
    void ChangeTargetState(TaskStateTreeType::ETaskTargetState InState)
    {
        TaskContextActor.ChangeTargetState(TargetIndex, InState);
    }

    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NEON任务系统|任务|任务目标")
    int32 GetServerIntParam1()
    {
        Log(n"LogStateTree", "USTT_TaskTargetBase::GetServerIntParam1");
        return UTaskDataProvider::Get().GetServerIntParam1(TaskContextActor.GetTaskContextActorUniqueId(), TargetIndex);
    }

    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NEON任务系统|任务|任务目标")
    int32 GetServerIntParam2()
    {
        Log(n"LogStateTree", "USTT_TaskTargetBase::GetServerIntParam2");
        return UTaskDataProvider::Get().GetServerIntParam2(TaskContextActor.GetTaskContextActorUniqueId(), TargetIndex);
    }

    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NEON任务系统|任务|任务目标")
    int32 GetServerIntParam3()
    {
        Log(n"LogStateTree", "USTT_TaskTargetBase::GetServerIntParam3");
        return UTaskDataProvider::Get().GetServerIntParam3(TaskContextActor.GetTaskContextActorUniqueId(), TargetIndex);
    }

    UFUNCTION(BlueprintCallable, Category = "NEON任务系统|任务|任务目标")
    void SetTaskStateParam1(int32 InNum)
    {
        TaskContextActor.SetTargetStateIntParam1(TargetIndex, InNum);
    }
}