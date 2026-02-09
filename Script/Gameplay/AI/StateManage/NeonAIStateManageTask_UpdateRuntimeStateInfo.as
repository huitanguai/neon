UCLASS(meta = (DisplayName = "Update Runtime State Info", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_UpdateRuntimeStateInfo : UNeonAIStateTreeTaskBlueprintBase
{
    default bShouldStateChangeOnReselect = true;
    default bShouldCopyBoundPropertiesOnTick = true;
    default bShouldCallTickOnlyOnEvents = false;
    default bShouldCopyBoundPropertiesOnExitState = false;

    UPROPERTY(EditAnywhere)
    ANeonAICharacter AICharacter;

    UPROPERTY(EditAnywhere)
    ENeonAILifeCycleState LifeCycleState;

    UPROPERTY(EditAnywhere)
    ENeonAIOutOfLogicControlState OutOfLogicControlState;

    UPROPERTY(EditAnywhere)
    ENeonAIBehaviorState OverrideDefaultBehaviorState;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        UpdateRuntimeStateInfo(true);
    }

    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
        UpdateRuntimeStateInfo(false);
    }

    void UpdateRuntimeStateInfo(bool bEntering)
    {
        if (IsValid(AICharacter))
        {
            auto AIStateManageComponent = AICharacter.GetAIStateManageComponent();
            if (IsValid(AIStateManageComponent))
            {
                LifeCycleState = AIStateManageComponent.GetLifeCycleState();
                OutOfLogicControlState = AIStateManageComponent.GetOutOfLogicControlState();

                if (bEntering)
                {
                    const bool bHasOverrideBehaviorState = AIStateManageComponent.GetOverrideBehaviorStateInfo().bOverride;
                    if (bHasOverrideBehaviorState)
                    {
                        OverrideDefaultBehaviorState = AIStateManageComponent.GetOverrideBehaviorStateInfo().BehaviorStateDesc.BehaviorState;
                    }
                }
            }
        }
    }
}