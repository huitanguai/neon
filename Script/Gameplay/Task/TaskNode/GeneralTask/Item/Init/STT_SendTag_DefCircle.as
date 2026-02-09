UCLASS(Meta = (DisplayName = "初始化防守圈", Category = "任务系统|通用任务|物件|初始化"))
class USTT_SendTag_DefCircle : USTT_TaskBase
{
    UPROPERTY(DisplayName = "目标Tag")
    FGameplayTag InTag;

    UPROPERTY(DisplayName = "防守圈参数")
    FTaskDefenseTimeData DefCircleCfg;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_SendTag::USTT_SendTag");
        Super::LatentEnterState(Transition);

        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(
            GetTaskContextActor(), InTag, DefCircleCfg
        );

        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }
}