enum ETaskSendTagTiming
{
    EnterState                  UMETA(DisplayName = "进入状态"),
    ExitState                   UMETA(DisplayName = "退出状态"),
    OnDelegate                  UMETA(DisplayName = "触发委托")
}

enum ETaskMessageScope
{
    // 信息作用域为该LevelInstance。
    LevelInstance               UMETA(DisplayName = "LevelInstance"),
    // 信息作用域为除了LevelInstance之外的整个world
    World                       UMETA(DisplayName = "World"),
    // 信息作用域为全部
    All                         UMETA(DisplayName = "All")
}

UCLASS(Meta = (DisplayName = "发送Tag", Category = "任务系统|通用任务"))
class USTT_SendTag : USTT_TaskBase
{
    UPROPERTY(DisplayName = "目标Tag")
    FGameplayTag InTag;

    // 需要多条更多信息时可以配置，为空默认只携带Tag信息
    UPROPERTY(DisplayName = "发送信息")
    TArray<FTaskMessageStruct> InMessages;

    UPROPERTY(DisplayName = "发送时机")
    ETaskSendTagTiming InTiming = ETaskSendTagTiming::EnterState;

    UPROPERTY(DisplayName = "信息作用域")
    ETaskMessageScope InMsgScope = ETaskMessageScope::LevelInstance;

    UPROPERTY(DisplayName = "发送作用域")
    TaskStateTreeType::EMsgSendScore InScore = TaskStateTreeType::EMsgSendScore::ServerOnly;

    UPROPERTY(DisplayName = "监听器-发送Tag", Meta = (EditCondition = "InTiming == ETaskSendTagTiming::OnDelegate", EditConditionHides))
    FStateTreeDelegateListener ListenerSendMsg;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_SendTag::LatentEnterState");
        Super::LatentEnterState(Transition);

        if (InTiming == ETaskSendTagTiming::OnDelegate)
        {
            FStateTreeDynamicDelegate DynDelegate1;
            DynDelegate1.BindUFunction(this, FName("DynDelegate1"));
            BindDelegate(ListenerSendMsg, DynDelegate1);
        }

        if (InTiming != ETaskSendTagTiming::EnterState)
        {
            return;
        }

        SendMsgInternal();
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_SendTag::ExitState");
        Super::ExitState(Transition);

        if (InTiming != ETaskSendTagTiming::ExitState)
        {
            return;
        }

        SendMsgInternal();
    }

    UFUNCTION()
    void DynDelegate1()
    {
        SendMsgInternal();
    }

    void SendMsgInternal()
    {
        Log(n"LogStateTree", "USTT_SendTag::SendMsgInternal");
        if (InMessages.IsEmpty())
        {
            InMessages.Add(FTaskMessageStruct());
        }

        for (auto It : InMessages)
        {
            FTaskMessageStruct Temp = It;
            Temp.TaskActorId = TaskContextActor.GetTaskContextActorUniqueId();
            GetTaskContextActor().SendMsg_NetMulticast(InTag, Temp, InScore, InMsgScope);
        }

        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }

    UFUNCTION(BlueprintOverride)
    FText GetDescription(EStateTreeNodeFormatting Formatting) const
    {
        FString Score;
        switch(InScore)
        {
            case TaskStateTreeType::EMsgSendScore::ServerOnly:
                Score = "服务端";
                break;
            case TaskStateTreeType::EMsgSendScore::ClientOnly:
                Score = "客户端";
                break;
            case TaskStateTreeType::EMsgSendScore::PlayerOnly:
                Score = "玩家端";
                break;
            case TaskStateTreeType::EMsgSendScore::All:
                Score = "全部";
                break;
        }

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
        return FText::FromString(f"{Timing}-发送Tag {InTag} 到 {Score}"); // NT
    }
}