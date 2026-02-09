class UWeatherActorComponent_AS : UActorComponent
{

    TWeakObjectPtr<AWeatherActorBase_AS> WeatherActor;
    private bool bIsSpawnTag = false;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetIsReplicated(true);
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"-----------------UWeatherActorComponent_AS Begin O=Owner:{GetOwner().GetName()} NetMode:{GetWorld().GetNetMode()}-----------------");
    }

//#region REGION TipsUI

    UFUNCTION(Client)
    void ShowWeatherUI_Client(bool bIsSpawn)
    {
        bIsSpawnTag = bIsSpawn;
        
        bool bIsClient = Neon::IsClientOrStandalone(GetWorld());
        Log(f"UWeatherActorComponent_AS ShowWeatherUI_Client:{bIsClient}");
    
        FHudUIConfig UIConfig;
        UIConfig.ListenerObject = this;
        UIConfig.ShowFuncName = n"ShowWeatherUI";
        UIConfig.HideFuncName = n"HideWeatherUI";
        ViewUtil::ShowHudTipWnd(GameMainWndName::LightingStormWarning, UIConfig);
    }

    UFUNCTION(Client)
    void HideWeatherUI_Client()
    {
        ViewUtil::HideHudTipWnd(GameMainWndName::LightingStormWarning);
    }

    UFUNCTION()
    void ShowWeatherUI()
    {
        UTips_LightningStormWarning_AS WarningUI = Cast<UTips_LightningStormWarning_AS>(ViewUtil::GetWndBaseByWndName(GameMainWndName::LightingStormWarning));
        if(IsValid(WarningUI))
        {
            WarningUI.ShowWeatherUI(bIsSpawnTag);
        }
        else
        {
            ViewUtil::ShowWnd(GameMainWndName::LightingStormWarning);
        }
    }

    UFUNCTION()
    void HideWeatherUI()
    {
        UTips_LightningStormWarning_AS WarningUI = Cast<UTips_LightningStormWarning_AS>(ViewUtil::GetWndBaseByWndName(GameMainWndName::LightingStormWarning));
        if(IsValid(WarningUI))
        {
            WarningUI.PlayOutAnim();
        }
    }
//#endregion REGION TipsUI

//#region REGION GMOrder

    UFUNCTION(Server)
    void CloseWeather_Server()
    {
        if(!IsValid(GetWaetherActor())) return;
        GetWaetherActor().ForceCloseWeather(false);
    }
    UFUNCTION(Server)
    void OpenWeather_Server()
    {
        if(!IsValid(GetWaetherActor())) return;
        GetWaetherActor().ForceOpenWeather();
    }
    UFUNCTION(Server)
    void StopLightningSpawn_Server()
    {
        if(!IsValid(GetWaetherActor())) return;
        GetWaetherActor().bSpawnEffect = false;
    }
    UFUNCTION(Server)
    void OpenLightningSpawn_Server()
    {
        if(!IsValid(GetWaetherActor())) return;
        GetWaetherActor().bSpawnEffect = true;
    }

    UFUNCTION(Server)
    void SpawnWeatherEffect_Server(FVector PlayerLoc)
    {
        if(!IsValid(GetWaetherActor())) return;
        GetWaetherActor().SpawnSingleEffect(PlayerLoc);
    }

//#endregion REGION GMOrder

    AWeatherActorBase_AS GetWaetherActor()
    {
        if(WeatherActor.IsValid())
        {
            return WeatherActor.Get();
        }
        else
        {
            AWeatherActorBase_AS WA = Gameplay::GetActorOfClass(AWeatherActorBase_AS);
            WeatherActor = WA;
            return WA;
        }
    }
};