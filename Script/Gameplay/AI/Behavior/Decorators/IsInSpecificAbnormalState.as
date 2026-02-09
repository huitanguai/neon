UCLASS(meta = (DisplayName = "IsInSpecificAbnormalState", Category = "NeonAI|StateManage"))
class UNeonAIBTDecorator_IsInSpecificAbnormalState : UNeonBTDecorator_BlueprintBase
{
    UPROPERTY(EditAnywhere)
    ENeonAIAbnormalState AbnormalStateType;
    default NodeName = "IsInSpecificAbnormalState";

    UFUNCTION(BlueprintOverride)
    bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
    {
        ANeonAICharacter NeonAICharacter = Cast<ANeonAICharacter>(ControlledPawn);
        if (IsValid(NeonAICharacter))
        {
            const UNeonAIStateManageComponent StateManageComp = NeonAICharacter.GetAIStateManageComponent();
            if (IsValid(StateManageComp))
            {
                return StateManageComp.IsInAbnormalState(AbnormalStateType, ENeonAIStateBitwiseOperation::And);
            }
        }
        return false;
    }
}
