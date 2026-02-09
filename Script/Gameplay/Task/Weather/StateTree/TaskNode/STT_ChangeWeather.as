UCLASS(Meta = (DisplayName = "改变天气", Category = "天气|通用任务"))
class USTT_ChangeWeather : UStateTreeTaskBlueprintBase
{
    UPROPERTY(Category = "Context")
    AWeatherActorBase_AS WeatherContextActor;
    UPROPERTY()
    UDataAsset WeatherConfig;
    UPROPERTY()
    float ChangeTime;
    
    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if(WeatherContextActor.HasAuthority())
        {
            UE_LOG(n"LogTemp", ELogVerbosity::Log, f"{this.GetName()} ::Enter USTT_ChangeWeather Success Net:{GetWorld().GetNetMode()}");
            WeatherContextActor.ChangeWeather(WeatherConfig, ChangeTime);
        }
    }
}