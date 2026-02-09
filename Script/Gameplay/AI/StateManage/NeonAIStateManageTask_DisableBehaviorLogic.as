UCLASS(meta = (DisplayName = "Disable Behavior Logic", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_DisableBehaviorLogic : UNeonAIStateTreeTaskBlueprintBase
{

#if EDITOR
#if EDITORONLY_DATA
    default bConsideredForCompletion = true;
    default bCanEditConsideredForCompletion = false;
#endif
#endif

    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    UPROPERTY(EditAnywhere)
    bool bEnableBehaviorLogicWhenExit = false;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if (IsValid(AICharacter))
        {
            AICharacter.SetBehaviorEnable(false);
            Log(f"UNeonAIStateManageTask_DisableBehaviorLogic Disable Behavior Logic for {AICharacter.GetName()}");
        }
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        if (IsValid(AICharacter))
        {
            AICharacter.SetBehaviorEnable(bEnableBehaviorLogicWhenExit);
            Log(f"UNeonAIStateManageTask_DisableBehaviorLogic Set Behavior Logic Enable to {bEnableBehaviorLogicWhenExit} for {AICharacter.GetName()}");
        }
    }
}