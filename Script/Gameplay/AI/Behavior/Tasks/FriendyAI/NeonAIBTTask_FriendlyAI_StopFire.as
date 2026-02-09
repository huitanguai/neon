UCLASS()
class UNeonAIBTTask_FriendlyAI_StopFire : UNeonBTTask_BlueprintBase
{
    // 停止开火的方式
    UPROPERTY(Category = "Config")
    ENeonAIFiringStopType StopType;

    UFUNCTION(BlueprintOverride)
    void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
    {
        UNeonAIFiringManagementComponent AIFiringManagementComponent = ControlledPawn.GetComponentByClass(UNeonAIFiringManagementComponent);

        if (!IsValid(AIFiringManagementComponent))
        {
            FinishExecute(false);
            return;
        }

        AIFiringManagementComponent.StopFire(StopType);
        FinishExecute(true);
    }
};