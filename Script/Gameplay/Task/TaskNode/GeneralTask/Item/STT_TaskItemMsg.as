UCLASS(Meta = (DisplayName = "任务物件警示", Category = "任务系统|通用任务|物件"))
class USTT_TaskItemMsg :USTT_TaskBase
{
    UPROPERTY(DisplayName = "任务物件警示")
    FText Msg;

    UPROPERTY(DisplayName = "触发GameplayTag")
    FGameplayTag TrigerTag;

    FGameplayMessageListenerHandle MsgHandle;
    

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_TaskItemMsg::LatentEnterState");
        Super::LatentEnterState(Transition);
        if(TrigerTag.IsValid())
        {
            MsgHandle = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this.GetTaskContextActor(),TrigerTag,this,n"UpdatePlayMsg",FTaskMessageStruct());
            
        }else
        {
            UpdatePlayMsg(TrigerTag,FTaskMessageStruct());
        }
    }


    UFUNCTION()
    void UpdatePlayMsg(FGameplayTag GameTag,FTaskMessageStruct MsgData)
    {
        UGameTaskComponent_ST GameTaskComponent = TaskUtil_ST::GetTaskComponent();
        if(GameTaskComponent != nullptr)
        {
            GameTaskComponent.ShowTaskItemMsg_NetMulticast(Msg);
        }
        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_TaskItemMsg::ExitState");
        Super::ExitState(Transition);
        UGameplayMessageSubsystem::Get().UnregisterListener(MsgHandle);
    }

}