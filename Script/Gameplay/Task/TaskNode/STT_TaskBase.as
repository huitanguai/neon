UCLASS(Abstract)
class USTT_TaskBase : UStateTreeTaskBlueprintBase
{
    UPROPERTY(Category = "Context")
    AActor ContextActor;

    UPROPERTY(DisplayName = "是否完成后自动结束任务")
    bool bAutoFinish = false;

    AScriptStateTreeStartActor TaskContextActor;

    bool bIsFinish = false;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_TaskBase::LatentEnterState");
        TaskContextActor = Cast<AScriptStateTreeStartActor>(ContextActor);
        if (!IsValid(TaskContextActor))
        {
            Warning(n"LogStateTree", f"USTT_TaskBase::LatentEnterState : Can't Cast {TaskContextActor.GetName()} To Type AScriptStateTreeStartActor!");
            return;
        }
    }

    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NEON任务系统|任务|通用")
    AScriptStateTreeStartActor GetTaskContextActor()
    {
        return TaskContextActor;
    }

    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NEON任务系统|任务|通用")
    TaskStateTreeType::UTaskData_ST GetTaskData()
    {
        return UTaskDataProvider::Get().GetTaskData(TaskContextActor.GetTaskContextActorUniqueId());
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        if (!bIsFinish)
        {
            ExitStateInternal();
        }
    }

    UFUNCTION(BlueprintEvent)
    void ExitStateInternal()
    {
    }
}