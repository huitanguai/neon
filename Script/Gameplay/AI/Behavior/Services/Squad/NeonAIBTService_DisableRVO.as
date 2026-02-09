UCLASS(meta = (DisplayName = "DisableRVO", Category = "NeonAI", HideCategories = "Advance Service"))
class UNeonAIBTService_DisableRVO : UNeonBTService_BlueprintBase
{
    UPROPERTY(EditAnywhere)
    bool bEnableRVOWhenExit = true;

    UPROPERTY(Transient, NotVisible)
    bool bCachedRVOEnable = false;

    UFUNCTION(BlueprintOverride)
    void ActivationAI(AAIController OwnerController, APawn ControlledPawn)
    {
        if (ControlledPawn == nullptr)
        {
            return;
        }
        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(ControlledPawn);
        if (AICharacter == nullptr)
        {
            return;
        }
        UCharacterMovementComponent CMC = AICharacter.GetAIMovementComponent();
        if (CMC == nullptr)
        {
            return;
        }

        bCachedRVOEnable = CMC.bUseRVOAvoidance;
        CMC.SetAvoidanceEnabled(false);
    }

    UFUNCTION(BlueprintOverride)
    void DeactivationAI(AAIController OwnerController, APawn ControlledPawn)
    {
        if (!bCachedRVOEnable)
        {
            return;
        }

        if (ControlledPawn == nullptr)
        {
            return;
        }
        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(ControlledPawn);
        if (AICharacter == nullptr)
        {
            return;
        }
        UCharacterMovementComponent CMC = AICharacter.GetAIMovementComponent();
        if (CMC == nullptr)
        {
            return;
        }

        CMC.SetAvoidanceEnabled(true);
        bCachedRVOEnable = false;
    }
}