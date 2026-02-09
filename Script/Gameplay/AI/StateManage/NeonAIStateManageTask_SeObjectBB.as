UCLASS(meta = (DisplayName = "Set Blackboard Object", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_SeObjectBB : UNeonAIStateTreeTaskBlueprintBase
{
    default bShouldStateChangeOnReselect = false;
    default bShouldCopyBoundPropertiesOnTick = false;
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

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FName BlackboardKeyName;

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    TObjectPtr<UObject> TargetObject;

    // 是否在退出状态时清理黑板中的对象
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    bool bClearOnExit = false;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        UpdateBlackboardObject();
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        if (bClearOnExit)
        {
            ClearBlackboardObject();
        }
    }

    void UpdateBlackboardObject()
    {
        UBlackboardComponent BlackboardComponent = GetBlackboardComponent();
        if (!IsValid(BlackboardComponent) || BlackboardKeyName.IsNone())
        {
            return;
        }

        if (IsValid(TargetObject))
        {
            BlackboardComponent.SetValueAsObject(BlackboardKeyName, TargetObject);
        }
        else
        {
            BlackboardComponent.ClearValue(BlackboardKeyName);
        }
    }

    void ClearBlackboardObject()
    {
        UBlackboardComponent BlackboardComponent = GetBlackboardComponent();
        if (IsValid(BlackboardComponent) && !BlackboardKeyName.IsNone())
        {
            BlackboardComponent.ClearValue(BlackboardKeyName);
        }
    }

    UBlackboardComponent GetBlackboardComponent()
    {
        if (!IsValid(AICharacter))
        {
            return nullptr;
        }

        AAIController AIController = Cast<AAIController>(AICharacter.GetController());
        if (!IsValid(AIController))
        {
            return nullptr;
        }

        return AIController.Blackboard;
    }
}
