UCLASS(meta = (DisplayName = "Set Target Info Blackboard", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_SetTargetInfoBB : UNeonAIStateTreeTaskBlueprintBase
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

    // 目标Actor指针
    UPROPERTY(EditAnywhere, Category = "Target")
    TObjectPtr<AActor> TargetActor;

    // 目标位置
    UPROPERTY(EditAnywhere, Category = "Target")
    FVector TargetLocation;
    default TargetLocation = NeonAI::GetInvalidLocation();

    // 黑板中的目标Actor键名
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FName TargetActorKeyName = n"TargetActor";

    // 黑板中的目标位置键名
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FName TargetLocationKeyName = n"TargetLocation";

    // 退出状态时是否清理黑板值
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    bool bClearOnExit = false;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        UpdateBlackboardTargetInfo();
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        if (bClearOnExit)
        {
            ClearBlackboardTargetInfo();
        }
    }

    void UpdateBlackboardTargetInfo()
    {
        UBlackboardComponent BlackboardComponent = GetBlackboardComponent();
        if (!IsValid(BlackboardComponent))
        {
            return;
        }

        if (!TargetActorKeyName.IsNone())
        {
            AActor TargetActorPtr = TargetActor.Get();
            if (IsValid(TargetActorPtr))
            {
                BlackboardComponent.SetValueAsObject(TargetActorKeyName, TargetActorPtr);
            }
            else
            {
                BlackboardComponent.ClearValue(TargetActorKeyName);
            }
        }

        if (!TargetLocationKeyName.IsNone())
        {
            if (AIHelper::IsValidAILocation(TargetLocation))
            {
                BlackboardComponent.SetValueAsVector(TargetLocationKeyName, TargetLocation);
            }
            else
            {
                BlackboardComponent.ClearValue(TargetLocationKeyName);
            }
        }
    }

    void ClearBlackboardTargetInfo()
    {
        UBlackboardComponent BlackboardComponent = GetBlackboardComponent();
        if (!IsValid(BlackboardComponent))
        {
            return;
        }

        if (!TargetActorKeyName.IsNone())
        {
            BlackboardComponent.ClearValue(TargetActorKeyName);
        }

        if (!TargetLocationKeyName.IsNone())
        {
            BlackboardComponent.ClearValue(TargetLocationKeyName);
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
