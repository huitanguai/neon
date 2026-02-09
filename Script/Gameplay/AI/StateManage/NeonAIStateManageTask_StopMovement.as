UCLASS(meta = (DisplayName = "Stop Movement", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_StopMovement : UNeonAIStateTreeTaskBlueprintBase
{
    default bShouldStateChangeOnReselect = false;
    default bShouldCopyBoundPropertiesOnTick = false;
    default bShouldCallTickOnlyOnEvents = false;
    default bShouldCopyBoundPropertiesOnExitState = false;
    
#if EDITOR
// TODO: 论坛显示支持当前标识符，实际想要使用还需要额外包裹一层
#if EDITORONLY_DATA
    default bConsideredForCompletion = false;
    default bCanEditConsideredForCompletion = false;
#endif
#endif

    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if (IsValid(AICharacter))
        {
            UNeonAICharacterMovementComponent MovementComponent = AICharacter.GetAIMovementComponent();
            if (IsValid(MovementComponent))
            {
                MovementComponent.StopMovement();
            }
        }
    }
}