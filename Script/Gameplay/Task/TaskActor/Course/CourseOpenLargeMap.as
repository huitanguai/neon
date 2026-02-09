// 玩家按M键打开大地图时，切换至下一状态
UCLASS()
class ACourseOpenLargeMap_AS : AOpenLargeMapBase_AS
{
  	UPROPERTY(Category = "任务|大地图", DisplayName = "当前状态")
	ETaskItemState CurrentTaskState = ETaskItemState::State1;

	UPROPERTY(Category = "任务|大地图", DisplayName = "下一状态")
	ETaskItemState NextTaskState = ETaskItemState::State2;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        SetTaskItemState(CurrentTaskState);
    }

    void OnOpenLargeMapImpl() override
    {
        Print(f"ACourseOpenLargeMapTask_AS::OnOpenLargeMapImpl");
        if (GetTaskItemState() == CurrentTaskState)
        {
            SetTaskItemState(NextTaskState);
        }
    }
}