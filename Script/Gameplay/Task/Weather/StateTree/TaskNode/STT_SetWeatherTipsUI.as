UCLASS(Meta = (DisplayName = "天气提示UI", Category = "天气|通用任务"))
class USTT_SetWeatherTipsUI : UStateTreeTaskBlueprintBase
{
    UPROPERTY(Category = "Context")
    AWeatherActorBase_AS WeatherContextActor;
    UPROPERTY(DisplayName = "进入显示UI")
    bool bShowUI = true;
    UPROPERTY(DisplayName = "退出隐藏UI")
    bool bHideUI = false;

    UTips_LightningStormWarning_AS WarningUI;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        UE_LOG(n"LogTemp", ELogVerbosity::Log, f"LogWeatherActorStateTree USTT_SetWeatherTipsUI  Show:{bShowUI} Net:{GetWorld().GetNetMode()}");
        if(Neon::IsClientOrStandalone(this)) return;
        WeatherActorUtil::ShowLocalWeatherUI(!bShowUI);
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        UE_LOG(n"LogTemp", ELogVerbosity::Log, f"LogWeatherActorStateTree USTT_SetWeatherTipsUI  Show:{bShowUI} Net:{GetWorld().GetNetMode()}");
        if(Neon::IsClient(this)) return;
        if(bHideUI || WeatherContextActor.WeatherStateData.WeatherState == WeatherActorType::EWeatherActorState::Close)
        {
            WeatherActorUtil::HideLocalWeatherUI();
        }
    }
}; 