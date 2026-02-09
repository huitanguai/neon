UCLASS(Meta = (DisplayName = "播放单个Sequence", Category = "任务系统|通用任务|Sequence"))
class USTT_PlaySequence :USTT_TaskBase
{
    //音效
    UPROPERTY()
    TSoftObjectPtr<ULevelSequence> LevelSequence;

    UPROPERTY(DisplayName = "发送时机")
    ETaskSendTagTiming InTiming = ETaskSendTagTiming::EnterState;

    UPROPERTY(DisplayName = "监听器-PlaySequence", Meta = (EditCondition = "InTiming == ETaskSendTagTiming::OnDelegate", EditConditionHides))
    FStateTreeDelegateListener ListenerPlaySequence;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);
        if (InTiming == ETaskSendTagTiming::OnDelegate)
        {
            FStateTreeDynamicDelegate DynDelegate1;
            DynDelegate1.BindUFunction(this, FName("DynDelegate1"));
            BindDelegate(ListenerPlaySequence, DynDelegate1);
        }

        if (InTiming != ETaskSendTagTiming::EnterState)
        {
            return;
        }
        PlaySequenceInternal();
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Super::ExitState(Transition);
        if (InTiming != ETaskSendTagTiming::ExitState)
        {
            return;
        }

        PlaySequenceInternal();
    }

    UFUNCTION()
    void DynDelegate1()
    {
        PlaySequenceInternal();
    }

    UFUNCTION()
    void PlaySequenceInternal()
    {
        TaskContextActor.PlaySequenceInternal_NetMulticast(LevelSequence.ToSoftObjectPath().ToString());
        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }
}
