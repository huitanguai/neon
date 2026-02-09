UCLASS(Abstract)
class USTC_TaskConditionBase : UStateTreeConditionBlueprintBase
{
    UPROPERTY(Category = "Context")
    AActor ContextActor;

    UPROPERTY()
    bool bInvert;

    AScriptStateTreeStartActor GetTaskContextActor() const
    {
        return Cast<AScriptStateTreeStartActor>(ContextActor);
    }
}