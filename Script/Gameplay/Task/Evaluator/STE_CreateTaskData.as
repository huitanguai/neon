UCLASS(Meta = (DisplayName = "获取任务数据", Category = "任务系统|求值器"))
class USTE_CreateTaskData : UStateTreeEvaluatorBlueprintBase
{
    UPROPERTY(Category = "Context")
    AActor TaskContextActor;

    UPROPERTY(Category = "Output")
    TaskStateTreeType::FTaskDesc_ST OutTaskDesc;

    UFUNCTION(BlueprintOverride)
    void TreeStart()
    {
        Log(n"LogStateTree", "USTE_CreateTaskData::TreeStart");

        AScriptStateTreeStartActor NeonTaskActor = Cast<AScriptStateTreeStartActor>(TaskContextActor);
        if (!IsValid(NeonTaskActor))
        {
            Warning(n"LogStateTree", f"USTE_CreateTaskData::TreeStart : Can't Cast {TaskContextActor.GetName()} To Type AScriptStateTreeStartActor!");
            return;
        }

        auto TaskData = UTaskDataProvider::Get().GetTaskData(NeonTaskActor.GetTaskContextActorUniqueId());
        if (!IsValid(TaskData))
        {
            Warning(n"LogStateTree", f"USTE_CreateTaskData::TreeStart : if (!IsValid(TaskData))");
            return;
        }

        OutTaskDesc = TaskData.TaskConfig;
    }

    UFUNCTION(BlueprintOverride)
    FText GetDescription(EStateTreeNodeFormatting Formatting) const
    {
        return FText::FromString("获取任务数据");
    }
}