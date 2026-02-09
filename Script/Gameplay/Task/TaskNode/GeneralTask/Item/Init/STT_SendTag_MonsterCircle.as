UCLASS(Meta = (DisplayName = "初始化怪物圈", Category = "任务系统|通用任务|物件|初始化"))
class USTT_SendTag_MonsterCircle : USTT_TaskBase
{
    UPROPERTY(DisplayName = "目标Tag")
    FGameplayTag InTag;

    UPROPERTY(DisplayName = "怪物圈参数")
    FTaskMonsterCircleData CircleCfg;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_SendTag::USTT_SendTag");
        Super::LatentEnterState(Transition);

        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(
            GetTaskContextActor(), InTag, CircleCfg
        );

        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }
}