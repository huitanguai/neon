
UCLASS(meta = (DisplayName = "IsTargetInSight", Category = "NeonAI"))
class UNeonAIBTDecorator_IsTargetInSight : UNeonBTDecorator_BlueprintBase
{
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector TargetActorKey;

    UPROPERTY(EditAnywhere, DisplayName = "目标在前方多少2D角度内, 任一满足为True")
    float FowardAngle = .0f;

    UPROPERTY(EditAnywhere, DisplayName = "目标在后方多少2D角度内, 任一满足为True")
    float BackAngle = .0f;

    UPROPERTY(EditAnywhere, DisplayName = "目标在左方多少2D角度内, 任一满足为True")
    float LeftAngle = .0f;

    UPROPERTY(EditAnywhere, DisplayName = "目标在右方多少2D角度内, 任一满足为True")
    float RightAngle = .0f;

	default NodeName = "IsTargetInSight";

	UFUNCTION(BlueprintOverride)
	bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
	{
		ANeonAIController NeonAIController = Cast<ANeonAIController>(OwnerController);
		if (IsValid(NeonAIController))
		{
			const UBlackboardComponent BlackboardComponent = OwnerController.Blackboard;
			if (IsValid(BlackboardComponent))
			{
				AActor ActorToCheck = Cast<AActor>(BlackboardComponent.GetValueAsObject(TargetActorKey.SelectedKeyName));
				if (IsValid(ActorToCheck))
				{
                    APawn OwnerPawn = NeonAIController.GetControlledPawn();
                    if (IsValid(OwnerPawn))
                    {
                        FVector ForwardDir = OwnerPawn.GetActorForwardVector();
                        FVector TargetLocation = ActorToCheck.GetActorLocation();
                        TargetLocation.Z = OwnerPawn.GetActorLocation().Z;
                        FVector Dir = (TargetLocation - OwnerPawn.GetActorLocation()).GetSafeNormal();

                        float CrossValue = ForwardDir.DotProduct(Dir);
                        float Radians = Math::Acos(CrossValue);
                        float Angle = Math::RadiansToDegrees(Radians);

                        if (Angle <= FowardAngle * 0.5f)
                        {
                            return true;
                        }

                        if (180.0f - Angle <= BackAngle * 0.5f)
                        {
                            return true;
                        }

                        FVector RightDir = OwnerPawn.GetActorRightVector();
                        CrossValue = RightDir.DotProduct(Dir);
                        Radians = Math::Acos(CrossValue);
                        Angle = Math::RadiansToDegrees(Radians);

                        if (Angle <= RightAngle * 0.5f)
                        {
                            return true;
                        }

                        if (180.0f - Angle <= LeftAngle * 0.5f)
                        {
                            return true;
                        }
                    }
				}
			}
		}
		return false;
	}
}