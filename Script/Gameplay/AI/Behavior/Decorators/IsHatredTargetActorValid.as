UCLASS(meta = (DisplayName = "IsHatredTargetActorValid", Category = "NeonAI|Hatred"))
class UNeonAIBTDecorator_IsHatredTargetActorValid : UNeonBTDecorator_BlueprintBase
{
    UPROPERTY(EditAnywhere)
    FBlackboardKeySelector ActorKeyToCheck;

    UPROPERTY(EditAnywhere)
	ENeonAIEnemyDetectionMode ModeToCheck = ENeonAIEnemyDetectionMode::Recognized;

    default NodeName = "IsHatredActorValid";

    UFUNCTION(BlueprintOverride)
    bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
    {
        ANeonAIController NeonAIController = Cast<ANeonAIController>(OwnerController);
		if (IsValid(NeonAIController))
		{
            const UBlackboardComponent BlackboardComponent = OwnerController.Blackboard;
			const UNeonAIHatredComponent HatredComponent = NeonAIController.GetAIHatredComponent();
			if (IsValid(HatredComponent) && IsValid(BlackboardComponent))
			{
                AActor ActorToCheck = Cast<AActor>(BlackboardComponent.GetValueAsObject(ActorKeyToCheck.SelectedKeyName));
                if (IsValid(ActorToCheck))
                {
                    return HatredComponent.IsActorValidHatredTarget(ActorToCheck, ModeToCheck, FGameplayTag());
                }
			}
		}
        return false;
    }
}