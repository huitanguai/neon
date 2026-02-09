UCLASS(Meta = (DisplayName = "结束游戏", Category = "任务系统|通用任务"))
class USTT_TaskEnd :USTT_TaskBase
{
    UPROPERTY()
    EGameOverReson Reason = EGameOverReson::WIN;

    UPROPERTY(DisplayName = "发送时机")
    ETaskSendTagTiming InTiming = ETaskSendTagTiming::EnterState;

    UPROPERTY(DisplayName = "监听器-TaskEnd", Meta = (EditCondition = "InTiming == ETaskSendTagTiming::OnDelegate", EditConditionHides))
    FStateTreeDelegateListener ListenerTaskEnd;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);
        if (InTiming == ETaskSendTagTiming::OnDelegate)
        {
            FStateTreeDynamicDelegate DynDelegate1;
            DynDelegate1.BindUFunction(this, FName("DynDelegate1"));
            BindDelegate(ListenerTaskEnd, DynDelegate1);
        }

        if (InTiming != ETaskSendTagTiming::EnterState)
        {
            return;
        }
        TaskEndInternal();
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Super::ExitState(Transition);
        if (InTiming != ETaskSendTagTiming::ExitState)
        {
            return;
        }

        TaskEndInternal();
    }

    UFUNCTION()
    void DynDelegate1()
    {
        TaskEndInternal();
    }

    UFUNCTION()
    void TaskEndInternal()
    {
        TaskContextActor.EndTaskServer(Reason);
        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }
}
