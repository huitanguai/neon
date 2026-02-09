UCLASS(Meta = (DisplayName = "修改任务目标UI", Category = "任务系统|任务目标|UI"))
class USTT_ChangeTargetWidget : USTT_TaskBase
{
    UPROPERTY(Category = "Input", DisplayName = "任务目标索引")
    int32 TargetIndex = -1;

    UPROPERTY(DisplayName = "是否修改任务目标UI可视性")
    bool bIsChangeTargetWidgetVisiable = false;

    UPROPERTY(DisplayName = "任务目标UI可视性", Meta = (EditCondition = "bIsChangeTargetWidgetVisiable", EditConditionHides))
    bool bIsShowWidget = true;

    UPROPERTY(DisplayName = "是否修改任务目标描述")
    bool bIsChangeTargetText = false;

    UPROPERTY(DisplayName = "任务目标描述Key", Meta = (EditCondition = "bIsChangeTargetText", EditConditionHides))
    int32 InTargetTextKey;

    UPROPERTY(DisplayName = "是否修改任务目标UI类型")
    bool bIsChangeTargetUIType = false;

    UPROPERTY(DisplayName = "任务目标UI类型", Meta = (EditCondition = "bIsChangeTargetUIType", EditConditionHides))
    TaskStateTreeType::ETaskProgressBarType InType;

    UPROPERTY(DisplayName = "进度条是否倒计时", Meta = (EditCondition = "bIsChangeTargetUIType && InType == ETaskProgressBarType::Time", EditConditionHides))
    bool bRevertTime;

    UPROPERTY(DisplayName = "是否修改任务目标描述Format")
    bool bIsChangeTargetTextFormat = false;

    UPROPERTY(DisplayName = "任务目标描述Format", Meta = (EditCondition = "bIsChangeTargetTextFormat", EditConditionHides))
    TArray<int32> InTargetTextFormat;

    UPROPERTY(DisplayName = "是否修改任务目标当前进度")
    bool bIsChangeTargetState1 = false;

    UPROPERTY(DisplayName = "新当前进度", Meta = (EditCondition = "bIsChangeTargetState1", EditConditionHides))
    int32 NewState1;

    UPROPERTY(DisplayName = "是否修改任务目标总进度")
    bool bIsChangeTargetState2 = false;

    UPROPERTY(DisplayName = "新总进度", Meta = (EditCondition = "bIsChangeTargetState2", EditConditionHides))
    int32 NewState2;
    
    UPROPERTY(DisplayName = "发送时机")
    ETaskSendTagTiming InTiming = ETaskSendTagTiming::EnterState;

    UPROPERTY(DisplayName = "监听器-修改任务目标UI", Meta = (EditCondition = "InTiming == ETaskSendTagTiming::OnDelegate", EditConditionHides))
    FStateTreeDelegateListener ListenerChangeTargetUI;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);

        if (InTiming == ETaskSendTagTiming::OnDelegate)
        {
            FStateTreeDynamicDelegate DynDelegate1;
            DynDelegate1.BindUFunction(this, FName("DynDelegate1"));
            BindDelegate(ListenerChangeTargetUI, DynDelegate1);
        }

        if (InTiming != ETaskSendTagTiming::EnterState)
        {
            return;
        }

        ChangeUIInternal();
    }

    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Super::ExitState(Transition);
        if (InTiming != ETaskSendTagTiming::ExitState)
        {
            return;
        }

        ChangeUIInternal();
    }

    UFUNCTION()
    void DynDelegate1()
    {
        ChangeUIInternal();
    }

    void ChangeUIInternal()
    {
        if (bIsChangeTargetWidgetVisiable)
        {
            TaskContextActor.ChangeTaskTargetWidgetVisiable(TargetIndex, bIsShowWidget);
        }

        if (bIsChangeTargetText)
        {
            TaskContextActor.ChangeTaskTargetStr(TargetIndex, InTargetTextKey);
        }

        if (bIsChangeTargetUIType)
        {
            TaskContextActor.ChangeTaskTargetWidgetType(TargetIndex, InType);
            TaskContextActor.ChangeTaskTargetWidgetTimeStyle(TargetIndex, bRevertTime);
        }

        if (bIsChangeTargetTextFormat)
        {
            TaskContextActor.ChangeTaskTargetDescFormat(TargetIndex, InTargetTextFormat);
        }

        if (bIsChangeTargetState1)
        {
            TaskContextActor.SetTargetStateIntParam1(TargetIndex, NewState1);
        }

        if (bIsChangeTargetState2)
        {
            TaskContextActor.SetTargetStateIntParam2(TargetIndex, NewState2);
        }

        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }

    UFUNCTION(BlueprintOverride)
    FText GetDescription(EStateTreeNodeFormatting Formatting) const
    {
        FString Timing;
        switch(InTiming)
        {
            case ETaskSendTagTiming::EnterState:
                Timing = "进入状态时";
                break;
            case ETaskSendTagTiming::ExitState:
                Timing = "退出状态时";
                break;
            case ETaskSendTagTiming::OnDelegate:
                Timing = "委托触发时";
                break;
            default:
                break;
        }
        return FText::FromString(f"{Timing}-修改任务目标UI"); // NT
    }
}