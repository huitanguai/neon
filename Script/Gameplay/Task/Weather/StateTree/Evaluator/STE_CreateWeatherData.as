UCLASS(Meta = (DisplayName = "创建并获取天气数据", Category = "天气|求值器"))
class USTE_CreateWeatherData : UStateTreeEvaluatorBlueprintBase
{
    UPROPERTY(Category = "Context")
    AWeatherActorBase_AS WeatherContextActor;
    UPROPERTY(Category = "Output", DisplayName = "状态转换触发器")
    FStateTreeDelegateDispatcher Dispatcher;
    UPROPERTY(Category = "Output")
    bool bAutoActive;
    UPROPERTY(Category = "Output")
    FThunderstormWeatherActorConfig OutTaskDesc;
    //TaskStateTreeType::FTaskDesc_ST OutTaskDesc;

    UFUNCTION(BlueprintOverride)
    void TreeStart()
    {
        UE_LOG(n"LogTemp", ELogVerbosity::Log, f"LogWeatherActorStateTree TreeStart() Net:{GetWorld().GetNetMode()}");

        WeatherContextActor.InitAreaData();
        WeatherContextActor.InitWeatherData();
        bAutoActive = WeatherContextActor.bWeatherAutoActive;
        WeatherContextActor.SetWeatherTimeDataRandom();
        OutTaskDesc = WeatherContextActor.WeatherCongif;
    }

    UFUNCTION(BlueprintOverride)
    FText GetDescription(EStateTreeNodeFormatting Formatting) const
    {
        return FText::FromString("创建并获取天气数据");
    }

    UFUNCTION(BlueprintOverride)
    void TreeStop()
    {

    }
}