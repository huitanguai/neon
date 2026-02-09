// 是否需要切换LOD
UCLASS(Meta = (DisplayName = "Is Change Mass LOD", Category = "NeonAI|StateManage"))
class UNeonAIStateManageCondition_IsChangeMassLOD : UNeonAIStateTreeConditionBlueprintBase
{
    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    // 对比的MssLOD
    UPROPERTY(EditAnywhere, Category = "Input")
    int32 InputMassLOD = -1;

    UFUNCTION(BlueprintOverride)
    bool TestCondition() const
    {
        if (!IsValid(AICharacter))
        {
            return false;
        }

        if (!IsValid(AICharacter.GetAIStateManageComponent()))
        {
            return false;
        }

        if (!IsValid(AICharacter.GetController()))
        {
            return false;
        }

        UNeonAIBehaviorTreeBaseComponent BSC = AICharacter.GetController().GetComponentByClass(UNeonAIBehaviorTreeBaseComponent);
        if (!IsValid(BSC))
        {
            return false;
        }

        if (!BSC.GetEnableLODUpdate())
        {
            return false;
        }
    
        return AICharacter.GetMassLOD() != InputMassLOD;
    }
}