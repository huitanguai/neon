UCLASS(Meta = (DisplayName = "触发天气效果", Category = "天气|通用任务"))
class USTT_WeatherEffect : UStateTreeTaskBlueprintBase
{
    UPROPERTY(Category = "Context")
    AWeatherActorBase_AS WeatherContextActor;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if(WeatherContextActor.HasAuthority())
        {
            UE_LOG(n"LogTemp", ELogVerbosity::Log, f"{this.GetName()} ::Enter USTT_WeatherEffect Success Net:{GetWorld().GetNetMode()}");
            WeatherContextActor.WeatherEffect();
        }
        FinishTask();
    }

};