UCLASS(Meta = (DisplayName = "随机天气数据[随机内容]", Category = "天气|通用任务"))
class USTT_RandomWeatherData : UStateTreeTaskBlueprintBase
{
    UPROPERTY(Category = "Context")
    AWeatherActorBase_AS WeatherContextActor;

    
    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if(WeatherContextActor.HasAuthority())
        {
            UE_LOG(n"LogTemp", ELogVerbosity::Log, f"{this.GetName()} ::Enter USTT_RandomWeatherData Success Net:{GetWorld().GetNetMode()}");
            WeatherContextActor.SetWeatherTimeDataRandom();
        }
    }
}