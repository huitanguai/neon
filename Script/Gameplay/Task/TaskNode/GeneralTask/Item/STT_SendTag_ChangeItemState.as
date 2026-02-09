UCLASS(Meta = (DisplayName = "修改任务物件状态", Category = "任务系统|通用任务|物件"))
class USTT_SendTag_ChangeItemState : USTT_TaskBase
{
    UPROPERTY(DisplayName = "目标Tag")
    FGameplayTag InTag = GameplayTags::Event_StateTree_Item_General_ChangeState;

    UPROPERTY(DisplayName = "目标物件的ID")
    TArray<int32> InItemActorsId;

    UPROPERTY(DisplayName = "目标状态")
    ETaskItemState InTargetState;

    UPROPERTY(DisplayName = "发送时机")
    ETaskSendTagTiming InTiming = ETaskSendTagTiming::EnterState;

    UPROPERTY(DisplayName = "信息作用域")
    ETaskMessageScope InMsgScope = ETaskMessageScope::LevelInstance;

    UPROPERTY(DisplayName = "监听器-修改物件状态", Meta = (EditCondition = "InTiming == ETaskSendTagTiming::OnDelegate"))
    FStateTreeDelegateListener CheckChangeStateListener;

    FTaskItemChangeStateMsgStruct TaskItemCfg;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_SendTag_ChangeItemState::LatentEnterState");
        Super::LatentEnterState(Transition);

        if (InTiming == ETaskSendTagTiming::OnDelegate)
        {
            FStateTreeDynamicDelegate DynDelegate1;
            DynDelegate1.BindUFunction(this, FName("DynDelegate1"));
            BindDelegate(CheckChangeStateListener, DynDelegate1);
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
        Log(n"LogStateTree", "USTT_SendTag_ChangeItemState::ExitState");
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
        Log(n"LogStateTree", "USTT_SendTag_ChangeItemState::SendMsgInternal");
        for (auto It : InItemActorsId)
        {
            TaskItemCfg.TaskItemActorId = It;
            TaskItemCfg.NewState = InTargetState;
            switch (InMsgScope)
            {
                case ETaskMessageScope::LevelInstance:
                    UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(GetTaskContextActor(), InTag, TaskItemCfg);
                    break;
                case ETaskMessageScope::World:
                    UGameplayMessageSubsystem::Get().BroadcastMessage(InTag, TaskItemCfg);
                    break;
                case ETaskMessageScope::All:
                    UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(GetTaskContextActor(), InTag, TaskItemCfg);
                    UGameplayMessageSubsystem::Get().BroadcastMessage(InTag, TaskItemCfg);
                    break;
            }
            // UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(
            //     GetTaskContextActor(), InTag, TaskItemCfg
            // );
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
        return FText::FromString(f"{Timing}-修改任务物件状态"); // NT
    }
}