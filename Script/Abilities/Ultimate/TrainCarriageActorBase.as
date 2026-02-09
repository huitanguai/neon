class ANeonScriptTrainCarriageBase : ANeonTrainCarriageBase
{
	UFUNCTION(BlueprintEvent, BlueprintCallable)
	void OnEmitTriggered(const FTrigEmitEventData& EventData)
	{}

	UFUNCTION(BlueprintEvent, BlueprintCallable)
	void OnMissileLaunched(const FMissileLaunchEvent& EventData)
	{}
}