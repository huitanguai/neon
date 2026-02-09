UCLASS(Meta = (DisplayName = "切换天气状态并随机", Category = "天气|通用任务"))
class USTT_SetWeatherState : UStateTreeTaskBlueprintBase
{
    UPROPERTY(Category = "Context")
    AWeatherActorBase_AS WeatherContextActor;
    UPROPERTY(Category = "Input", DisplayName = "状态转换触发器")
    FStateTreeDelegateDispatcher Dispatcher;
    UPROPERTY(DisplayName = "是否随机时间数据")
    bool bRandomData = false;
    UPROPERTY()
    WeatherActorType::EWeatherActorState WeatherState;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if(WeatherContextActor.HasAuthority())
        {
            UE_LOG(n"LogTemp", ELogVerbosity::Log, f"{this.GetName()} ::Enter USTT_SetWeatherState Success Net:{GetWorld().GetNetMode()}");
            WeatherContextActor.SetWeatherState(WeatherState, bRandomData);
            BroadcastDelegate(Dispatcher);
        }
    }
};