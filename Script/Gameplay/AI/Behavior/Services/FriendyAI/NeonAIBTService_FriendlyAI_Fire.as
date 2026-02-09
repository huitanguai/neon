UCLASS()
class UNeonAIBTService_FriendlyAI_Fire : UNeonBTService_BlueprintBase
{
    UPROPERTY(Category = "Config")
    ENeonAIFiringStopType StopType;

    UFUNCTION(BlueprintOverride)
    void DeactivationAI(AAIController OwnerController, APawn ControlledPawn)
    {
        UNeonAIFiringManagementComponent AIFiringManagementComponent = ControlledPawn.GetComponentByClass(UNeonAIFiringManagementComponent);

        if (!IsValid(AIFiringManagementComponent))
        {
            return;
        }

        AIFiringManagementComponent.StopFire(StopType);
    }
}