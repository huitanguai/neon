UCLASS(meta = (DisplayName = "IsSquadLeader", Category = "NeonAI|Squad"))
class UNeonAIBTDecorator_IsSquadLeader : UNeonBTDecorator_BlueprintBase
{
    default FlowAbortMode = EBTFlowAbortMode::Both;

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

        return SquadManager.IsActorSquadLeader(ControlledPawn);
    }
} 