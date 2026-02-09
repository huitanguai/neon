UCLASS(meta = (DisplayName = "Set Focus", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_SetFocus : UNeonAIStateTreeTaskBlueprintBase
{
    default bShouldStateChangeOnReselect = false;
    default bShouldCopyBoundPropertiesOnTick = true;
    default bShouldCallTickOnlyOnEvents = false;
    default bShouldCopyBoundPropertiesOnExitState = false;

#if EDITOR
#if EDITORONLY_DATA
    default bConsideredForCompletion = false;
    default bCanEditConsideredForCompletion = false;
#endif
#endif

    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    // 目标Actor
    UPROPERTY(EditAnywhere)
    TObjectPtr<AActor> TargetActor;

    // 目标位置
    UPROPERTY(EditAnywhere)
    FVector TargetLocation;
    default TargetLocation = NeonAI::GetInvalidLocation();

    // 焦点优先级
    UPROPERTY(EditAnywhere)
    ENeonAIFocusPriority FocusPriority = ENeonAIFocusPriority::Default;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        UpdateFocusLocation(true);
    }
    
    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
        UpdateFocusLocation(false);
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        if (IsValid(AICharacter))
        {
            ANeonAIController AIController = Cast<ANeonAIController>(AICharacter.GetController());
            if (IsValid(AIController))
            {
                NeonAI::NeonClearFocus(AIController, FocusPriority);
            }
        }
    }
    
    void UpdateFocusLocation(bool bEntering)
    {
        if (IsValid(AICharacter))
        {
            ANeonAIController AIController = Cast<ANeonAIController>(AICharacter.GetController());
            if (IsValid(AIController))
            {
                if (IsValid(TargetActor.Get()))
                {
                    NeonAI::NeonSetFocus(AIController, TargetActor.Get(), FocusPriority, bEntering);
                }
                else if (AIHelper::IsValidAILocation(TargetLocation))
                {
                    NeonAI::NeonSetFocalPoint(AIController, TargetLocation, FocusPriority, bEntering);
                }
                else
                {
                    NeonAI::NeonClearFocus(AIController, FocusPriority);
                }
            }
        }
    }
}