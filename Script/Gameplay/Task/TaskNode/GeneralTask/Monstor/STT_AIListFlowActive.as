UCLASS(Meta = (DisplayName = "阶段招怪任务", Category = "任务系统|通用任务|怪物"))
class USTT_AIListFlowActive :USTT_TaskBase
{
    UPROPERTY(DisplayName = "招怪ID")
    int32 AIId;

    UPROPERTY(Category = "Input", DisplayName = "绑定进度")
    int32 CurProgressNum = 0;

    UPROPERTY(DisplayName = "进度阶段")
    TArray<FTaskAIFlowStep> TaskDefAIFlowList;

    UPROPERTY(DisplayName = "监听器-进度变更")
    FStateTreeDelegateListener ProgressChangeListener;

    FGameplayMessageListenerHandle AIHandle;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "STT_AIListFlowActive::LatentEnterState");
        Super::LatentEnterState(Transition);
        for (auto& It : TaskDefAIFlowList)
        {
            It.bHasDone = false;
        }
        FStateTreeDynamicDelegate DynDelegate1;
        DynDelegate1.BindUFunction(this, FName("TaskInfoUpdate_ST"));
        BindDelegate(ProgressChangeListener, DynDelegate1);
        TaskInfoUpdate_ST();
    }

    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "STT_AIListFlowActive::ExitState");
        Super::ExitState(Transition);
        UGameplayMessageSubsystem::Get().UnregisterListener(AIHandle);
        if(AIId > 0)
        {
            if(!TaskDefAIFlowList.IsEmpty())
            {
                for(int32 i = 0 ; i < TaskDefAIFlowList.Num();i++)
                {
                    TaskUtil::SetAIFlowActive_Server(AIId,i,false);
                }
            }
            TaskUtil::SetAIActorActive_Server(AIId, false);
        }
    }

    UFUNCTION()
    void TaskInfoUpdate_ST()
    {
        for(int32 i = 0 ; i < TaskDefAIFlowList.Num();i++)
        {
            FTaskAIFlowStep& TaskDefAIFlowStep = TaskDefAIFlowList[i];
            
            if(!TaskDefAIFlowStep.bHasDone && CurProgressNum >= TaskDefAIFlowStep.IntParam1)
            {
                if( i > 0)
                {
                    TaskUtil::SetAIFlowActive_Server(AIId,i-1,false);
                }else
                {
                    TaskUtil::SetAIActorActive_Server(AIId, true);
                }
                TaskUtil::SetAIFlowActive_Server(AIId,i,true);
                TaskDefAIFlowStep.bHasDone = true;
                break;
            }
        }
    }

}


struct FTaskAIFlowStep
{
    //进度
    UPROPERTY()
    int32 IntParam1;

    // 不需填写 false
    bool bHasDone = false;
}


