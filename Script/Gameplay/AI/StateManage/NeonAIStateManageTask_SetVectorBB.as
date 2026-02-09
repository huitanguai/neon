UCLASS(meta = (DisplayName = "Set Blackboard Vector", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_SetVectorBB : UNeonAIStateTreeTaskBlueprintBase
{
    default bShouldStateChangeOnReselect = false;
    default bShouldCopyBoundPropertiesOnTick = false;
    default bShouldCallTickOnlyOnEvents = false;
    default bShouldCopyBoundPropertiesOnExitState = false;

#if EDITOR
#if EDITORONLY_DATA
    default bConsideredForCompletion = false;
    default bCanEditConsideredForCompletion = true;
#endif
#endif

    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FName BlackboardKeyName;

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FVector TargetVector;

    // 是否在退出状态时清理黑板中的值
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    bool bClearOnExit = false;

    UPROPERTY(EditAnywhere, Category = "Validation", DisplayName = "是否校验时间戳")
    bool bCheckTimestamp = false;

    UPROPERTY(EditAnywhere, Category = "Validation", DisplayName = "目标向量产生时间戳", meta = (EditCondition = "bCheckTimestamp", EditConditionHides))
    double Timestamp = 0.f;

    UPROPERTY(EditAnywhere, Category = "Validation", DisplayName = "时间戳有效阈值", meta = (EditCondition = "bCheckTimestamp", EditConditionHides))
    float32 ValidTimeThreshold = 1.0f;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        UpdateBlackboardVector();
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        if (bClearOnExit)
        {
            ClearBlackboardVector();
        }
    }

    void UpdateBlackboardVector()
    {
        if (bCheckTimestamp)
        {
            UWorld World = AICharacter.GetWorld();
            if (IsValid(World))
            {
                double CurrentTime = World.GetTimeSeconds();
                if (CurrentTime - Timestamp > ValidTimeThreshold)
                {
                    return;
                }
            }
        }

        UBlackboardComponent BlackboardComponent = GetBlackboardComponent();
        if (!IsValid(BlackboardComponent) || BlackboardKeyName.IsNone())
        {
            return;
        }

        BlackboardComponent.SetValueAsVector(BlackboardKeyName, TargetVector);
    }

    void ClearBlackboardVector()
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
