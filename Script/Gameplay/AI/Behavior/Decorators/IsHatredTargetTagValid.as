UCLASS(meta = (DisplayName = "IsHatredTagValid", Category = "NeonAI|Hatred"))
class UNeonAIBTDecorator_IsHatredTargetTagValid : UNeonBTDecorator_BlueprintBase
{
	UPROPERTY(EditAnywhere)
	FGameplayTagContainer HatredTargetTags;

	UPROPERTY(EditAnywhere)
	ENeonAIEnemyDetectionMode ModeToCheck = ENeonAIEnemyDetectionMode::Recognized;

	default NodeName = "IsHatredTagValid";

	UFUNCTION(BlueprintOverride)
	bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
	{
		ANeonAIController NeonAIController = Cast<ANeonAIController>(OwnerController);
		if (IsValid(NeonAIController))
		{
			const UNeonAIHatredComponent HatredComponent = NeonAIController.GetAIHatredComponent();
			if (IsValid(HatredComponent))
			{
				for (const FGameplayTag& HatredTag : HatredTargetTags.GameplayTags)
				{
					if (HatredComponent.IsHatredTagHasValidTarget(HatredTag, ModeToCheck))
					{
						return true;
					}
				}
			}
		}
		return false;
	}
};
