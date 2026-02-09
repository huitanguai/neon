// 玩家开启宝箱时，切换至下一状态
UCLASS()
class ACourseOpenBox_AS : AOpenBoxBase_AS
{
  	UPROPERTY(Category = "任务|奖励箱", DisplayName = "当前状态")
	ETaskItemState CurrentTaskState = ETaskItemState::State3;

	UPROPERTY(Category = "任务|奖励箱", DisplayName = "下一状态")
	ETaskItemState NextTaskState = ETaskItemState::State4;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        SetTaskItemState(CurrentTaskState);
    }

    void OnOpenBoxImpl() override
    {
        Print(f"ACourseOpenBox_AS::OnOpenBoxImpl");
        if (GetTaskItemState() == CurrentTaskState)
        {
            SetTaskItemState(NextTaskState);
        }
    }
}