namespace WeatherActorUtil
{
    /** 获取天气组件 */
    UWeatherActorComponent_AS GetWeatherActorComponent(ALyraPlayerState LPS)
    {
        if(IsValid(LPS))
        {
            UWeatherActorComponent_AS WeatherActorComponent = LPS.GetComponentByClass(UWeatherActorComponent_AS);
            if(IsValid(WeatherActorComponent))
            {
                return WeatherActorComponent;
            }
            else
            {
                Error("WeatherActorUtil::GetWeatherActorComponent: WeatherActorComponent not valid");
            }
        }
        else
        {
            Error("WeatherActorUtil::GetWeatherActorComponent: InCharacter is not valid");
        }

        return nullptr;
    }

    void ShowLocalWeatherUI(bool bShowUI)
    {
        AGameStateBase GS =  Gameplay::GetGameState();
        if(!IsValid(GS)) return;
        TArray<TObjectPtr<APlayerState>> PlayerStates =  GS.PlayerArray;
        for(auto ps : PlayerStates)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(ps.Get());
            //PlayerStates不准确，有服务器的假身，导致了假身的Client_RPC还是走的服务器环境
            if(IsValid(LPS) && !LPS.IsABot())
            {
                UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
                if(IsValid(WeatherActorComp))
                {
                    WeatherActorComp.ShowWeatherUI_Client(bShowUI);
                }
            }
        }
    }

    void HideLocalWeatherUI()
    {
        AGameStateBase GS =  Gameplay::GetGameState();
        if(!IsValid(GS)) return;
        TArray<TObjectPtr<APlayerState>> PlayerStates =  GS.PlayerArray;
        for(auto ps : PlayerStates)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(ps.Get());
            //PlayerStates不准确，有服务器的假身，导致了假身的Client_RPC还是走的服务器环境
            if(IsValid(LPS) && !LPS.IsABot())
            {
                UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
                if(IsValid(WeatherActorComp))
                {
                    WeatherActorComp.HideWeatherUI_Client();
                }
            }
        }
    }
}