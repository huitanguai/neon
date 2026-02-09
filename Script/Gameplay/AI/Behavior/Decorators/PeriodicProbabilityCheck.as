UCLASS(meta = (DisplayName = "Periodic Probability Check", Category = "NeonAI|Utility"))
class UNeonAIBTDecorator_PeriodicProbabilityCheck : UNeonBTDecorator_BlueprintBase
{
    UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0"))
    float CheckInterval = 2.f;

    UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float TriggerProbability = 0.5f;

    private float LastCheckTimestamp = -1.f;
    private bool bHasPerformedCheck = false;

    default NodeName = "PeriodicProbabilityCheck";

    UFUNCTION(BlueprintOverride)
    bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
    {
        if (!IsValid(OwnerController))
        {
            return false;
        }

        UWorld World = OwnerController.GetWorld();
        if (!IsValid(World))
        {
            return false;
        }

        float CurrentTime = World.GetTimeSeconds();
        bool bShouldEvaluate = !bHasPerformedCheck;

        if (!bShouldEvaluate)
        {
            bShouldEvaluate = CheckInterval <= 0.f || (CurrentTime - LastCheckTimestamp) >= CheckInterval;
        }

        if (!bShouldEvaluate)
        {
            return false;
        }

        bHasPerformedCheck = true;
        LastCheckTimestamp = CurrentTime;

        if (TriggerProbability <= 0.f)
        {
            return false;
        }

        if (TriggerProbability >= 1.f)
        {
            return true;
        }

        float RandomValue = Math::FRand();
        return RandomValue <= TriggerProbability;
    }
}


