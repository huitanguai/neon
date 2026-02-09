UCLASS(meta = (DisplayName = "Set Hatred Value", Category = "NeonAI | Hatred"))
class UNeonAIBTTask_SetHatredValue : UNeonBTTask_BlueprintBase
{
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector TargetActorKey;
    default TargetActorKey.AllowedTypes.AddUnique(UBlackboardKeyType_Object.GetDefaultObject());

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector TargetLocationKey;
    default TargetLocationKey.AllowedTypes.AddUnique(UBlackboardKeyType_Vector.GetDefaultObject());

    UFUNCTION(BlueprintOverride)
    void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
    {
        ANeonAIController AIController = Cast<ANeonAIController>(OwnerController);
        if (!IsValid(AIController))
        {
            FinishExecute(false);
            return;
        }

        const UNeonAIHatredComponent HatredComponent = AIController.GetAIHatredComponent();
        if (!IsValid(HatredComponent))
        {
            FinishExecute(false);
            return;
        }

        FNeonAIResultTargetInfo TargetInfo = HatredComponent.GetHighestHatredScoreTarget();
        if (!IsValid(TargetInfo.TargetActor))
        {
            BT::ClearBlackboardValue(this, TargetActorKey);
            BT::ClearBlackboardValue(this, TargetLocationKey);
            FinishExecute(false);
            return;
        }

        BT::SetBlackboardValueAsObject(this,  TargetActorKey, TargetInfo.TargetActor);
        BT::SetBlackboardValueAsVector(this, TargetLocationKey, TargetInfo.TargetLocation);

        UNeonAIBehaviorTreeComponent BehaviorTreeComponent = Cast<UNeonAIBehaviorTreeComponent>(AIController.BrainComponent);
        if (IsValid(BehaviorTreeComponent))
        {
            BehaviorTreeComponent.UpdateBlackboardTargetInfo();
        }
        FinishExecute(true);
    }
}