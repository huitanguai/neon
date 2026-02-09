UCLASS(meta = (DisplayName = "AreMembersInFormation", Category = "NeonAI|Squad"))
class UNeonAIBTDecorator_AreMembersInFormation : UNeonBTDecorator_BlueprintBase
{
    UPROPERTY(EditAnywhere)
    float DistanceTolerance = 30.f;

    UPROPERTY(EditAnywhere)
    float SpeedTolerance = 50.f;

    UFUNCTION(BlueprintOverride)
	bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
    {
        if (ControlledPawn == nullptr)
        {
            return false;
        }

        auto _World = FAngelscriptGameThreadScopeWorldContext(ControlledPawn.GetWorld());
        UNeonSquadManagerSubsystem SquadManager = UNeonSquadManagerSubsystem::Get();
        if (SquadManager == nullptr)
        {
            return false;
        }

        int32 SquadId = SquadManager.GetSquadIDForActor(ControlledPawn);
        return SquadManager.AreSquadMembersInFormation(SquadId, DistanceTolerance, SpeedTolerance);
    }
}