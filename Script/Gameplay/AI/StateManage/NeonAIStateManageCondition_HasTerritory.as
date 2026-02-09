
// 判断AI是否拥有领地
UCLASS(Meta = (DisplayName = "Has Territory", Category = "NeonAI|StateManage"))
class UNeonAIStateManageCondition_CanRoam : UNeonAIStateTreeConditionBlueprintBase
{
    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;
    
    UFUNCTION(BlueprintOverride)
    bool TestCondition() const
    {
        if (!IsValid(AICharacter))
        {
            return false;
        }

        UAngelscriptAbilitySystemComponent ASC = AICharacter.GetComponentByClass(UAngelscriptAbilitySystemComponent);

        if (!IsValid(ASC))
        {
            return false;
        }

        if (ASC.HasGameplayTag(GameplayTags::StatusTag_AI_Affiliation_TerritoryMonster))
        {
            return true;
        }

        if (ASC.HasGameplayTag(GameplayTags::StatusTag_AI_Affiliation_TrackMonster))
        {
            return true;
        }

        return false;
    }
}