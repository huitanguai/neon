UCLASS(Meta = (DisplayName = "招怪任务", Category = "任务系统|通用任务|怪物"))
class USTT_AIFlowActive :USTT_TaskBase
{
    //招怪ID
    UPROPERTY()
    int32 AIId;

    //招怪
    UPROPERTY()
    int32 FlowIndex = 1;

    UPROPERTY(DisplayName = "招怪时机")
    ETaskSendTagTiming InTiming = ETaskSendTagTiming::EnterState;

    UPROPERTY(DisplayName = "监听器-触发招怪", Meta = (EditCondition = "InTiming == ETaskSendTagTiming::OnDelegate", EditConditionHides))
    FStateTreeDelegateListener ListenerFlowActive;

    //招怪
    UPROPERTY(DisplayName = "招怪开关")
    bool bActive = true;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_AIFlowActive::LatentEnterState"); 
        Super::LatentEnterState(Transition);
        if (InTiming == ETaskSendTagTiming::OnDelegate)
        {
            FStateTreeDynamicDelegate DynDelegate1;
            DynDelegate1.BindUFunction(this, FName("FlowActiveInternal"));
            BindDelegate(ListenerFlowActive, DynDelegate1);
        }

        if (InTiming != ETaskSendTagTiming::EnterState)
        {
            return;
        }
        FlowActiveInternal();
    }

    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_AIFlowActive::ExitState");
        Super::ExitState(Transition);
        if (InTiming != ETaskSendTagTiming::ExitState)
        {
            return;
        }
        FlowActiveInternal();
    }

    UFUNCTION()
    void FlowActiveInternal()
    {
        TaskUtil::SetAIActorActive_Server(AIId, bActive);
        TaskUtil::SetAIFlowActive_Server(AIId,FlowIndex,bActive);
        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }

}


