// 玩家打怪触发跳弹时，切换至下一状态
UCLASS()
class ACourseBulletJump_AS : ABulletJumpBase_AS
{
  	UPROPERTY(Category = "任务|跳弹", DisplayName = "当前状态")
	ETaskItemState CurrentTaskState = ETaskItemState::State2;

	UPROPERTY(Category = "任务|跳弹", DisplayName = "下一状态")
	ETaskItemState NextTaskState = ETaskItemState::State3;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        SetTaskItemState(CurrentTaskState);
    }

    void OnCharacterBulletJumpImpl() override
    {
        Print(f"ACourseBulletJump_AS::OnCharacterBulletJumpImpl");
        if (GetTaskItemState() == CurrentTaskState)
        {
            SetTaskItemState(NextTaskState);
        }
    }
}