UCLASS(meta = (DisplayName = "Send State Tree Event", Category = "NeonAI"))
class UNeonAIBTTask_SendStateTreeEvent : UNeonBTTask_BlueprintBase
{
    UPROPERTY(Category = "Config")
    FGameplayTag SendEventTag;

    UFUNCTION(BlueprintOverride)
    void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
    {
        if (!SendEventTag.IsValid())
        {
            FinishExecute(false);
            return;
        }

        UNeonAIStateManageComponent IStateManageComponent = ControlledPawn.GetComponentByClass(UNeonAIStateManageComponent);

        if (!IsValid(IStateManageComponent))
        {
            FinishExecute(false);
            return;
        }

        FStateTreeEvent Event;
        Event.Tag = SendEventTag;
        IStateManageComponent.SendBehaviorStateTreeEvent(Event);
        FinishExecute(true);
    }
}