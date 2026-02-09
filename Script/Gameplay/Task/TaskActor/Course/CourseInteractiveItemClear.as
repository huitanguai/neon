// 玩家拾取完一组可拾取物时，切换至下一状态
UCLASS()
class ACourseInteractiveItemClear_AS : AInteractiveItemClearBase_AS
{
  	UPROPERTY(Category = "任务|全部拾取", DisplayName = "初始状态")
	ETaskItemState CurrentTaskState = ETaskItemState::State1;

	UPROPERTY(Category = "任务|全部拾取", DisplayName = "下一状态")
	ETaskItemState NextTaskState = ETaskItemState::State2;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        SetTaskItemState(CurrentTaskState);
    }

    void OnInteractiveItemClearImpl() override
    {
        Print(f"ACourseInteractiveItemClear_AS::OnCharacterInteractiveItemClearImpl");
        if (GetTaskItemState() == CurrentTaskState)
        {
            SetTaskItemState(NextTaskState);
        }
        else
        {
            SetTaskItemState(CurrentTaskState);
        }
    }
}