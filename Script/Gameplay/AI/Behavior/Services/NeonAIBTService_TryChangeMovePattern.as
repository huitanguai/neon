UCLASS(meta = (DisplayName = "Try Change Move Pattern", Category = "NeonAI", HideCategories = "Advance Service"))
class UNeonAIBTService_TryChangeMovePattern : UNeonBTService_BlueprintBase
{
    UPROPERTY(DisplayName = "移动模式尝试列表", Meta = (GetOptions = "/Script/NeonGame.NeonAIAnimSettings.GetAllStanceGaitCombinations"))
    TArray<FName> CandidateMovePatterns;

    UPROPERTY(DisplayName = "退出时是否重置为原始移动模式", EditAnywhere)
    bool bResetToOriginMovePatternWhenExit = true;

    UPROPERTY(DisplayName = "原始移动模式", VisibleAnywhere)
    FName OriginMovePattern;

    UFUNCTION(BlueprintOverride)
    void ActivationAI(AAIController OwnerController, APawn ControlledPawn)
    {
        OriginMovePattern = NAME_None;
        ANeonAICharacter NeonAICharacter = Cast<ANeonAICharacter>(ControlledPawn);
        if (IsValid(NeonAICharacter))
        {
            UNeonAICharacterMovementComponent MovementComp = NeonAICharacter.GetAIMovementComponent();
            if (IsValid(MovementComp))
            {
                OriginMovePattern = MovementComp.GetMovementPatternPresetName();

                for (FName MovePattern : CandidateMovePatterns)
                {
                    if (MovementComp.IsMovementPatternPresetValid(MovePattern))
                    {
                        Log(f"UNeonAIBTService_TryChangeMovePattern {OriginMovePattern} to {MovePattern}");
                        MovementComp.UpdateMovementPatternPreset(MovePattern);
                        break;
                    }
                }
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void DeactivationAI(AAIController OwnerController, APawn ControlledPawn)
    {
        if (bResetToOriginMovePatternWhenExit && !OriginMovePattern.IsNone())
        {
            ANeonAICharacter NeonAICharacter = Cast<ANeonAICharacter>(ControlledPawn);
            if (IsValid(NeonAICharacter))
            {
                UNeonAICharacterMovementComponent MovementComp = NeonAICharacter.GetAIMovementComponent();
                if (IsValid(MovementComp))
                {
                    FName CurrentMovePattern = MovementComp.GetMovementPatternPresetName();
                    MovementComp.UpdateMovementPatternPreset(OriginMovePattern);
                    Log(f"UNeonAIBTService_TryChangeMovePattern ResetMovePattern {CurrentMovePattern} to {OriginMovePattern}");
                }
            }
        }
    }
}