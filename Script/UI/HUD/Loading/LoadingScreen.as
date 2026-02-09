class ULoadingScreenWidget : UUMGExtLoadingUIWidget
{
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/PV_Start.PV_Start"));
        AkGameplay::PostEvent(Event, nullptr, 0);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        if(!UVideoMgr::Get().bIsPlayVideo)
        {
            UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/PV_Stop.PV_Stop"));
            AkGameplay::PostEvent(Event, nullptr, 0);
        }
    }
}



class ULoadingScreen : UWndBase
{
    // UFUNCTION(BlueprintOverride)
    // void OnCreated()
    // {
    //     UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
    //     if(IsValid(GameplayMessageSubsystem))
    //     {
    //         FLoadingScreenParam P;
    //         P.InFlag = "Start";
    //         GameplayMessageSubsystem.BroadcastMessage(GameplayTags::Event_UI_LoadingScreen, P);
    //     }
    //     UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/PV_Start.PV_Start"));
    //     AkGameplay::PostEvent(Event, nullptr, 0);
    // }

    // UFUNCTION(BlueprintOverride)
    // void OnPreDestroy()
    // {
    //     if(!UVideoMgr::Get().bIsPlayVideo)
    //     {
    //         UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/PV_Stop.PV_Stop"));
    //         AkGameplay::PostEvent(Event, nullptr, 0);
    //     }

    //     UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
    //     if(IsValid(GameplayMessageSubsystem))
    //     {
    //         FLoadingScreenParam P;
    //         P.InFlag = "end";
    //         GameplayMessageSubsystem.BroadcastMessage(GameplayTags::Event_UI_LoadingScreen, P);
    //     }
    // }
}