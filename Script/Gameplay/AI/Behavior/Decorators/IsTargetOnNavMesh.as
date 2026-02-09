UCLASS(meta = (DisplayName = "IsTargetOnNavMesh", Category = "NeonAI|Navigation"))
class UNeonAIBTDecorator_IsTargetOnNavMesh : UNeonBTDecorator_BlueprintBase
{
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector TargetActorKey;
    default TargetActorKey.AllowedTypes.AddUnique(UBlackboardKeyType_Object.GetDefaultObject());

    default NodeName = "IsTargetOnNavMesh";

    UFUNCTION(BlueprintOverride)
    bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
    {
        if (!IsValid(ControlledPawn))
        {
            return false;
        }

        const UBlackboardComponent BlackboardComponent = OwnerController.Blackboard;
        if (!IsValid(BlackboardComponent))
        {
            return false;
        }

        const UCharacterMovementComponent MyMovementComponent = Cast<UCharacterMovementComponent>(ControlledPawn.GetMovementComponent());
        if (!IsValid(MyMovementComponent))
        {
            return false;
        }

        AActor TargetActor = Cast<AActor>(BlackboardComponent.GetValueAsObject(TargetActorKey.SelectedKeyName));
        if (!IsValid(TargetActor))
        {
            return false;
        }

        auto _World = FAngelscriptGameThreadScopeWorldContext(ControlledPawn.GetWorld());
        UNavigationSystemV1 NavSys = UNavigationSystemV1::GetNavigationSystem();
        if (!IsValid(NavSys))
        {
            return false;
        }

        FVector TargetLocation = TargetActor.GetActorLocation();
        ACharacter TargetCharacter = Cast<ACharacter>(TargetActor);

        if (IsValid(TargetCharacter))
        {
            TargetLocation = TargetCharacter.GetNavAgentLocation();
        }
        
        ANavigationData NavData = NeonAI::GetNavDataForProps(NavSys, MyMovementComponent.NavAgentProps);

        if (!IsValid(NavData))
        {
            return false;
        }

        FVector ProjectedLocation = FVector::ZeroVector;
        
        bool bProjectSuccess = UNavigationSystemV1::ProjectPointToNavigation(TargetLocation, ProjectedLocation, NavData, nullptr);

        return bProjectSuccess;
    }
}
