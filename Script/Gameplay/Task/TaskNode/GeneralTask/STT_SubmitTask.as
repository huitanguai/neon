UCLASS(Meta = (DisplayName = "提交任务", Category = "任务系统|通用任务"))
class USTT_SubmitTask : USTT_TaskBase
{

	UPROPERTY(DisplayName = "热区Tag")
	FGameplayTagContainer ChangeHeatAreasStateByTag;

	UPROPERTY(DisplayName = "是否任务完成后关闭热区")
	bool bCloseHeatArea = true;

	UFUNCTION(BlueprintOverride)
	void LatentEnterState(FStateTreeTransitionResult Transition)
	{
		Log(n"LogStateTree", "USTT_SubmitTask::LatentEnterState");
		Super::LatentEnterState(Transition);

		TaskContextActor.SubmitRes();

		if (!ChangeHeatAreasStateByTag.IsEmpty())
		{
			TArray<ANeonAIPoint_HeatArea> HeatAreaPoints = NeonAIScriptCommon::CollectHeatAreaPoints(TaskContextActor);
			for (auto& Ele : HeatAreaPoints)
			{
				if (ChangeHeatAreasStateByTag.HasTag(Ele.HeatAreaTag))
				{
					Ele.SetNewState(!bCloseHeatArea);
				}
			}
		}

		if (bAutoFinish)
		{
			FinishTask(true);
		}
	}

	UFUNCTION(BlueprintOverride)
	FText GetDescription(EStateTreeNodeFormatting Formatting) const
	{
		return FText::FromString("提交任务"); // NT
	}
}