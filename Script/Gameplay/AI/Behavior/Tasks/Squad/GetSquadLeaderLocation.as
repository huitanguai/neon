UCLASS(meta = (DisplayName = "GetSquadLeaderLocation", Category = "NeonAI|Squad"))
class UNeonAIBTDecorator_GetSquadLeaderLocation : UNeonBTTask_BlueprintBase
{
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector OutLocationKey;
    default OutLocationKey.AllowedTypes.AddUnique(UBlackboardKeyType_Vector.GetDefaultObject());

    default NodeName = "GetSquadLeaderLocation";

    UFUNCTION(BlueprintOverride)
    void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
    {
        if (ControlledPawn == nullptr)
        {
            FinishExecute(false);
        }

        auto _World = FAngelscriptGameThreadScopeWorldContext(ControlledPawn.GetWorld());
        UNeonSquadManagerSubsystem SquadManager = UNeonSquadManagerSubsystem::Get();
        if (SquadManager == nullptr)
        {
            FinishExecute(false);
        }

        int32 SquadId = SquadManager.GetSquadIDForActor(ControlledPawn);
        UNeonSquadController SquadController = SquadManager.GetSquadController(SquadId);
        if (SquadController == nullptr)
        {
            FinishExecute(false);
        }

        AActor SquadLeader = SquadController.GetLeader();
        if (SquadLeader == nullptr)
        {
            FinishExecute(false);
        } 

        BT::SetBlackboardValueAsVector(this, OutLocationKey, SquadLeader.GetActorLocation());
        FinishExecute(true);
    }
}