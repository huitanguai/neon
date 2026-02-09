
UCLASS(meta = (DisplayName = "IsPartValid", Category = "NeonAI"))
class UNeonAIBTDecorator_IsPartValid : UNeonBTDecorator_BlueprintBase
{

    UPROPERTY(EditAnywhere, DisplayName = "检测的部位, 任何一个部位有效 为True")
    TSet<FName> PartNames;

	default NodeName = "检测部位是否有效 专属于MBBoss001";

	UFUNCTION(BlueprintOverride)
	bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
	{
		ANeonAIController NeonAIController = Cast<ANeonAIController>(OwnerController);
		if (IsValid(NeonAIController))
		{
			if (IsValid(NeonAIController.GetControlledPawn()))
            {
                UNeonAIMBBoss001Component BossComponent = NeonAIController.GetControlledPawn().GetComponentByClass(UNeonAIMBBoss001Component);
                if (IsValid(BossComponent))
                {
                    for (auto& PartName : PartNames)
                    {
                        if (BossComponent.GetPartIsValid(PartName))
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