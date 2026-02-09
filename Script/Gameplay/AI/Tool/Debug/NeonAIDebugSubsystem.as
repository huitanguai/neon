class UNeonAIScriptDebugSubsystem : UScriptWorldSubsystem
{
    UFUNCTION(BlueprintOverride)
    bool ShouldCreateSubsystem(UObject Outer) const
    {
        UWorld World = Cast<UWorld>(Outer);
        if (IsValid(World))
        {
            return World.GetNetMode() != ENetMode::NM_DedicatedServer;
        }
        return false;
    }

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        Log("NeonAIDebugSubsystem Initialize");
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        Log("NeonAIDebugSubsystem Deinitialize");
    }

    UFUNCTION(BlueprintOverride)
    void OnWorldBeginPlay()
    {
        // System::SetTimerByName(this, n"ShowInteractionDebugUI", 5.f, false);

        // UNeonAIManager AIManager = UNeonAIManager::Get();
        // if (IsValid(AIManager))
        // {
        //     AIManager.OnCharacterRegisterToManager.AddUFunction(this, n"OnCharacterRegisterToManager");
        //     AIManager.OnCharacterUnregisterFromManager.AddUFunction(this, n"OnCharacterUnregisterFromManager");
        //     AIManager.CharacterDeadDelegate.AddUFunction(this, n"OnCharacterDead");
        // }
    }

    UFUNCTION()
    void ShowInteractionDebugUI()
    {
        if (!ViewUtil::IsShowWnd(GameMainWndName::AIDebugInfo))
        {
            ViewUtil::ShowWnd(GameMainWndName::AIDebugInfo);
            //return true;
        }
        //return false;
    }

    UFUNCTION()
    void HideInteractionDebugUI()
    {
        if (ViewUtil::IsShowWnd(GameMainWndName::AIDebugInfo))
        {
            ViewUtil::HideWnd(GameMainWndName::AIDebugInfo);
            //return true;
        }
        //return false; 
    }

    UFUNCTION()
    void OnCharacterRegisterToManager(ANeonCharacterBase Character)
    {
        if (!IsValid(Character))
        {
            return;
        }
        Log(f"OnCharacterRegisterToManager: {Character.GetName()}");
    }

    UFUNCTION()
    void OnCharacterUnregisterFromManager(ANeonCharacterBase Character)
    {
        if (!IsValid(Character))
        {
            return;
        }
        Log(f"OnCharacterUnregisterFromManager: {Character.GetName()}");
    }

    UFUNCTION()
    void OnCharacterDead(ANeonCharacterBase Character, FGameplayTag TypeTag, int32 TypeId)
    {
        if (!IsValid(Character))
        {
            return;
        }
        Log(f"OnCharacterDead: {Character.GetName()}, TypeTag: {TypeTag.ToString()}, TypeId: {TypeId}");
    }
}