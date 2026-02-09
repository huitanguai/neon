UCLASS(Meta = (DisplayName = "监听局内任务", Category = "天气|全局任务"))
class USTT_StateChangeFromTask : UStateTreeTaskBlueprintBase
{
    UPROPERTY(Category = "Context")
    AWeatherActorBase_AS WeatherContextActor;
    UPROPERTY(Category = "Input", DisplayName = "状态转换触发器")
    FStateTreeDelegateDispatcher Dispatcher;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if(WeatherContextActor.HasAuthority())
        {
            UE_LOG(n"LogTemp", ELogVerbosity::Log, f"{this.GetName()} ::Enter USTT_StateChangeFromTask Success Net:{GetWorld().GetNetMode()}");
            WeatherContextActor.WeatherActorStateChangeDelegate.AddUFunction(this, n"OnWeatherActorStateChange");
        }
    }

    UFUNCTION()
    void OnWeatherActorStateChange()
    {
        if(WeatherContextActor.HasAuthority())
        {
            BroadcastDelegate(Dispatcher);
        }
    }
};