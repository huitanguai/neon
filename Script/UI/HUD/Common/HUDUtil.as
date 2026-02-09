namespace HUDUtil
{
    UFUNCTION()
    APlayerController GetLocalPC(UWidget InWidget)
    {
        UWorld World = InWidget.GetWorld();
        UGameInstance GI = IsValid(World) ? World.GetGameInstance() : nullptr;
        APlayerController PC = IsValid(GI) ? GI.GetFirstLocalPlayerController(World) : nullptr;
        return PC;
    }

    UFUNCTION()
    APlayerController GetPlayerController(UObject WorldContext)
    {
        auto GameInst = Gameplay::GetGameInstance();
        return GameInst.GetFirstLocalPlayerController();
    }

    UFUNCTION()
    int64 GetLocalPlayerUID(UWidget InWidget)
    {
        int64 Res = 0;
        ALyraPlayerController LPC = Cast<ALyraPlayerController>(GetLocalPC(InWidget));
        if(IsValid(LPC))
        {
            ALyraPlayerState PlayerState = LPC.GetLyraPlayerState();
            if(IsValid(PlayerState))
            {
                Res = PlayerState.GetPlayerUID();
            }
        }
        return Res;
    }

    UFUNCTION()
    ACharacter GetLocalPlayerCharacter(UWidget InWidget)
    {
        ACharacter Res = nullptr;
        ALyraPlayerController LPC = Cast<ALyraPlayerController>(GetLocalPC(InWidget));
        if(IsValid(LPC))
        {
            Res = Cast<ACharacter>(LPC.GetControlledPawn());
        }
        return Res;
    }

    UFUNCTION()
    APlayerController GetLocalPCByWorld(UWorld World)
    {
        UGameInstance GI = IsValid(World) ? World.GetGameInstance() : nullptr;
        APlayerController PC = IsValid(GI) ? GI.GetFirstLocalPlayerController(World) : nullptr;
        return PC;
    }

    UFUNCTION()
    int64 GetLocalPlayerUIDByWorld(UWorld World)
    {
        int64 Res = 0;
        ALyraPlayerController LPC = Cast<ALyraPlayerController>(GetLocalPCByWorld(World));
        if(IsValid(LPC))
        {
            ALyraPlayerState PlayerState = LPC.GetLyraPlayerState();
            if(IsValid(PlayerState))
            {
                Res = PlayerState.GetPlayerUID();
            }
        }
        return Res;
    }

    UFUNCTION()
    ACharacter GetLocalPlayerCharacterByWorld(UWorld World)
    {
        ACharacter Res = nullptr;
        ALyraPlayerController LPC = Cast<ALyraPlayerController>(GetLocalPCByWorld(World));
        if(IsValid(LPC))
        {
            Res = Cast<ACharacter>(LPC.GetControlledPawn());
        }
        return Res;
    }

    FString SecondsToHMS(float InSeconds)
    {
        int32 H = Math::FloorToInt(InSeconds / 3600);
        int32 M = Math::FloorToInt((InSeconds % 3600) / 60);
        int32 S = Math::FloorToInt(InSeconds % 60);
        return (H < 10 ? "0" : "") + String::Conv_IntToString(H) + ":" + 
        (M < 10 ? "0" : "") + String::Conv_IntToString(M) + ":" +
        (S < 10 ? "0" : "") + String::Conv_IntToString(S);
    }

    void PlayOpenSound(UWidget InWidget)
    {
        Log("PlayOpenSound");
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(InWidget, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Gec/ui_gec_panelopen.ui_gec_panelopen"));
        AkGameplay::PostEvent(Event, nullptr, 0);
    }

    void PlayCloseSound(UWidget InWidget)
    {
        // Log("PlayCloseSound");
        // UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(InWidget, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Gec/ui_gec_panelclose.ui_gec_panelclose"));
        // AkGameplay::PostEvent(Event, nullptr, 0);
    }
}