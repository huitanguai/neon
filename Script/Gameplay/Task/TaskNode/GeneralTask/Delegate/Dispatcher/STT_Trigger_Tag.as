UCLASS(Meta = (DisplayName = "触发器-Tag", Category = "任务系统|通用任务|委托|触发器"))
class USTT_Dispatcher_Tag : USTT_TaskBase
{
    UPROPERTY(DisplayName = "需要监听的Tags")
    TArray<FGameplayTag> ListenTags;

    UPROPERTY(DisplayName = "是否Check物件ID")
    bool bIsCheckItemId = true;

    UPROPERTY(DisplayName = "Check物件ID", Meta = (EditCondition = "bIsCheckItemId"))
    int32 ItemID;

    UPROPERTY(DisplayName = "信息作用域")
    ETaskMessageScope InMsgScope = ETaskMessageScope::LevelInstance;

    UPROPERTY(DisplayName = "触发器")
    FStateTreeDelegateDispatcher Dispatcher;

    UPROPERTY(Category = "Output", DisplayName = "任务信息结构体")
    FTaskMessageStruct OutMessageStruct;

    TArray<FGameplayMessageListenerHandle> HandleList;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_KillMonster::LatentEnterState");
        Super::LatentEnterState(Transition);
        for (auto It : ListenTags)
        {
            switch (InMsgScope)
            {
                case ETaskMessageScope::LevelInstance:
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(GetTaskContextActor(), It, this, n"OnReceivedEvent", FTaskMessageStruct()));
                    break;
                case ETaskMessageScope::World:
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(It, this, n"OnReceivedEvent", FTaskMessageStruct()));
                    break;
                case ETaskMessageScope::All:
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(GetTaskContextActor(), It, this, n"OnReceivedEvent", FTaskMessageStruct()));
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(It, this, n"OnReceivedEvent", FTaskMessageStruct()));
                    break;
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Super::ExitState(Transition);
        for (auto It : HandleList)
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(It);
        }
    }

    UFUNCTION()
    void OnReceivedEvent(FGameplayTag InGameplayTag, FTaskMessageStruct InMsg)
    {
        Log(n"LogStateTree", "USTT_TaskGeneralTarget::OnReceivedEvent");
        if (bIsCheckItemId && InMsg.ItemActorId != ItemID)
        {
            return;
        }

        OutMessageStruct = InMsg;
        BroadcastDelegate(Dispatcher);
        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }
}