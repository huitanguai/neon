UCLASS()
class UNeonAIHatredFactor_Disengagement : UNeonAIHatredFactorUnSenseBase
{
    UFUNCTION(BlueprintOverride)
    float32 InternalCalculateScore(FNeonAIHatredScoreContext ScoreContext) const
    {
        bool bAnySenseBeenBlocked = ScoreContext.StimulusInfo.bAnySenseBeenBlocked;
        bool bHasAnySuccessfulSense = ScoreContext.StimulusInfo.bHasSuccessfulSense;
        // 存在有效感知信息，或者感知信息通道没有被阻挡
        if (bHasAnySuccessfulSense || !bAnySenseBeenBlocked)
        {
            double LastSuccessfullySensedTime = ScoreContext.StimulusInfo.LastSuccessfulSenseTime;
            double CurrentTime = ScoreContext.TargetActor.IsValid() ? ScoreContext.TargetActor.Get().GetWorld().GetTimeSeconds() : -1.f;
            if (LastSuccessfullySensedTime > 0.f && CurrentTime > 0.f)
            {
                double TimeSinceLastSuccessfullySensed = CurrentTime - LastSuccessfullySensedTime;
                if (TimeSinceLastSuccessfullySensed < DisengagementTime)
                {
                    return HatredScore;
                }
            }
        }
        return 0.f;
    }

    default bValidOnlyWhenForwardScoreGreaterThanZero = false;
    default bValidOnlyWhenAnySenseActive = false;
    default FactorName = n"脱战因子";
    default bEnableTick = true;
    default ExecutionOrder = ENeonAIHatredFactorExecutionOrder::Lowest;
    default ScoringMethod = ENeonAIHatredFactorScoringMethod::AdditiveCalculation;

    UPROPERTY(DisplayName = "脱战时间", Category = "HatredFactor_Disengagement")
    float32 DisengagementTime = 10.f;

    UPROPERTY(DisplayName = "仇恨分数", Category = "HatredFactor_Disengagement")
    float32 HatredScore = 10.f;
}