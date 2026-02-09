UCLASS(Meta = (DisplayName = "检测任务物件状态", Category = "任务系统|条件|物件"))
class USTC_CheckTaskItemState : USTC_TaskConditionBase
{
    UPROPERTY(Category = "Input")
    int32 ActorId;

    UPROPERTY(DisplayName = "待检查状态")
    ETaskItemState CheckState;

    UFUNCTION(BlueprintOverride)
    bool TestCondition() const
    {
        float32 OutDis;
        ANeonTaskItemActorBase TaskItem = Cast<ANeonTaskItemActorBase>(
            TaskUtil_ST::GetNearestLocationActor(
                GetTaskContextActor().GetActorLocation(), ActorId, OutDis));

        if (!IsValid(TaskItem))
        {
            return false;
        }

        if (bInvert)
        {
            return TaskItem.GetTaskItemState() != CheckState;
        }
        return TaskItem.GetTaskItemState() == CheckState;
    }

    UFUNCTION(BlueprintOverride)
    FText GetDescription(EStateTreeNodeFormatting Formatting) const
    {
        return FText::FromString((bInvert ? "Invert " : "") + "检测任务物件状态");
    }
}