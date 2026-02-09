UCLASS(meta = (DisplayName = "Set Behavior State Group", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_SetBehaviorStateGroup : UNeonAIStateTreeTaskBlueprintBase
{
    default bShouldStateChangeOnReselect = false;
    default bShouldCopyBoundPropertiesOnTick = false;
    default bShouldCallTickOnlyOnEvents = false;
    default bShouldCopyBoundPropertiesOnExitState = false;

#if EDITOR
#if EDITORONLY_DATA
    default bConsideredForCompletion = false;
    default bCanEditConsideredForCompletion = false; // 只对Fail状态生效
#endif
#endif

    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    UPROPERTY(EditAnywhere)
    ENeonAIBehaviorStateGroup TargetBehaviorStateGroup;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if (IsValid(AICharacter))
        {
            auto AIStateManageComponent = AICharacter.GetAIStateManageComponent();
            if (IsValid(AIStateManageComponent))
            {
                AIStateManageComponent.SwitchToBehaviorStateGroup(TargetBehaviorStateGroup);
            }
        }
    }
}