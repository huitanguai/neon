

UCLASS(meta = (DisplayName = "CheckHp", Category = "NeonAI"))
class UNeonAIBTDecorator_CheckHp : UNeonBTDecorator_BlueprintBase
{

	UPROPERTY(EditAnywhere)
	Contrast::EContrastOperator Contrast = Contrast::EContrastOperator::MoreThan;

	UPROPERTY(EditAnywhere, DisplayName = "百分比 例: 配置 20 为百分之20")
	int32 PercentValue = 20;

	default NodeName = "CheckHp";

	UFUNCTION(BlueprintOverride)
	bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
	{
		ANeonAICharacter OwnerCharacter = Cast<ANeonAICharacter>(ControlledPawn);
		if (!IsValid(OwnerCharacter))
		{
			return false;
		}

		float Percent = OwnerCharacter.GetHealth() / OwnerCharacter.GetMaxHealth();
		float PercentFloat = PercentValue * 0.01;
		
		return Contrast::GetContrastInfo(Percent, PercentFloat, Contrast);
	}
}