UCLASS(Meta = (DisplayName = "阶段修改任务物件状态", Category = "任务系统|通用任务|物件"))
class USTT_SendTag_ListChangeItemState : USTT_TaskBase
{
    UPROPERTY(DisplayName = "目标Tag")
    FGameplayTag InTag = GameplayTags::Event_StateTree_Item_General_ChangeState;

    UPROPERTY(Category = "Input", DisplayName = "绑定进度")
    int32 CurProgressNum = 0;

    UPROPERTY(DisplayName = "目标阶段")
    TArray<FTaskChangeItemStateStep> TaskChangeItemStateStepList;

    UPROPERTY(DisplayName = "目标物件的ID")
    TArray<int32> InItemActorsId;

    UPROPERTY(DisplayName = "监听器-修改物件状态", Meta = (EditCondition = "InTiming == ETaskSendTagTiming::OnDelegate"))
    FStateTreeDelegateListener CheckChangeStateListener;

    int32 LastExecutedStageIndex = -1;
    FTaskItemChangeStateMsgStruct TaskItemCfg;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_SendTag_ListChangeItemState::LatentEnterState");
        Super::LatentEnterState(Transition);

        FStateTreeDynamicDelegate DynDelegate1;
        DynDelegate1.BindUFunction(this, FName("DynDelegate1"));
        BindDelegate(CheckChangeStateListener, DynDelegate1);

        SendMsgInternal();
    }

    UFUNCTION()
    void DynDelegate1()
    {
        SendMsgInternal();
    }

    void SendMsgInternal()
    {
        Log(n"LogStateTree", "USTT_SendTag_ListChangeItemState::SendMsgInternal");

        if (TaskChangeItemStateStepList.IsEmpty())
        {
            Log(n"LogStateTree", "没有阶段配置，直接退出");
            return;
        }

        if (InItemActorsId.IsEmpty())
        {
            Log(n"LogStateTree", "没有物件配置，直接退出");
            return;
        }

        // 1. 首先找到当前进度应该执行到哪个阶段
        int32 TargetStageIndex = -1;

        for (int32 i = 0; i < TaskChangeItemStateStepList.Num(); ++i)
        {
            if (CurProgressNum >= TaskChangeItemStateStepList[i].IntParam1)
            {
                TargetStageIndex = i;
            }
            else
            {
                break; // 因为列表已排序
            }
        }

        // 如果没有任何阶段满足 CurProgressNum，则无需执行
        if (TargetStageIndex == -1)
        {
            return;
        }

        // 2. 处理是否回退
        if (TargetStageIndex <= LastExecutedStageIndex)
        {
            return;
        }

        // 3. 需要从 LastExecutedStageIndex+1 一直执行到 TargetStageIndex（跨阶段执行）
        for (int32 Index = LastExecutedStageIndex + 1; Index <= TargetStageIndex; ++Index)
        {
            const FTaskChangeItemStateStep& Step = TaskChangeItemStateStepList[Index];

            Log(n"LogStateTree", f"执行阶段：Index={String::Conv_IntToString(Index)} 阶段值={String::Conv_IntToString(Step.IntParam1)} 新状态={String::Conv_IntToString(uint8(Step.InTargetState))}");

            // ------------ 执行阶段逻辑（发消息） ------------
            for (auto It : InItemActorsId)
            {
                TaskItemCfg.TaskItemActorId = It;
                TaskItemCfg.NewState = Step.InTargetState;
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(
                    GetTaskContextActor(), InTag, TaskItemCfg
                );
            }
        }

        // 更新已执行阶段
        LastExecutedStageIndex = TargetStageIndex;
    }
}

struct FTaskChangeItemStateStep
{
    UPROPERTY(DisplayName = "阶段值")
    int32 IntParam1;

    UPROPERTY(DisplayName = "新状态")
    ETaskItemState InTargetState;
}