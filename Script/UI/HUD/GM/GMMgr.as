USTRUCT()
struct FLoadingScreenParam
{
    UPROPERTY()
    FString InFlag;
}

USTRUCT()
struct FPreJoinSessionParam
{

}

UCLASS()
class UGMMgr : UScriptWorldSubsystem
{  
    UPROPERTY()
    bool bIsActive = false;

    /** 主UI显示/隐藏状态 */
    UPROPERTY()
    bool bIsMainUIVisible = true;

    ESlateVisibility GameLayerVisibility = ESlateVisibility::SelfHitTestInvisible;

    FGameplayMessageListenerHandle OnPreJoinSessionHandle;

    float GapTime = 0.2f;
    float CurGap = 0.f;

    TArray<TaskStateTreeType::UTaskData_ST> TaskList;

    TArray<UTaskData> HallTaskList;
    TArray<UTaskData> HallTaskAwardList;

    // 是否开启NeonAI生成
    bool bIsNeonAIEnableSpawn = true;

    private int32 _LayerFlipInstID = 0;

    //GM命令bool值的状态字典
    TMap<EFuncEnum, bool> GMOnOffStateDic;

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        System::SetTimerForNextTick(this, "Init");
    }

    UFUNCTION(BlueprintOverride)
    private void OnWorldBeginPlay()
    {
        _OnEnetrMap();
    }

    UFUNCTION()
    void Init()
    {
        ENetMode NetMode = GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_Client || NetMode == ENetMode::NM_Standalone)
        {
            BindDelegate();
        }
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            GPMSubSystem.UnregisterListener(OnPreJoinSessionHandle);
        }
        
        ACharacter Pawn = HUDUtil::GetLocalPlayerCharacterByWorld(GetWorld());
        //ULyraHeroComponent HeroComp = IsValid(Pawn) ? Cast<ULyraHeroComponent>(Pawn.GetComponentByClass(ULyraHeroComponent.GetDefaultObject().GetClass())) : nullptr;
        ALyraPlayerController LPC = Cast<ALyraPlayerController>(HUDUtil::GetLocalPCByWorld(GetWorld()));
        UCheatManager CheatManager = IsValid(LPC) ? LPC.CheatManager : nullptr;
        ULyraCheatManager LyraCheatManager = Cast<ULyraCheatManager>(CheatManager);

        if(IsValid(LPC) && IsValid(LyraCheatManager))
        {
            LyraCheatManager.OnAutoSkipStartVideoDelegate.Unbind(this, n"SetAutoSkipCGLog");
            LyraCheatManager.OnOpenGMPanelDelegate.Unbind(this, n"OpenGMPanel");
            LyraCheatManager.OnLocalDSDelegate.Unbind(this, n"LocalDS");
            LyraCheatManager.OnSetPIERunDSDeleagte.Unbind(this, n"SetPIERunDS");
            LyraCheatManager.OnQuitMatchDeleagte.Unbind(this, n"QuitMatch");
        }
    }

    UFUNCTION()
    void BindDelegate()
    {
        ACharacter Pawn = HUDUtil::GetLocalPlayerCharacterByWorld(GetWorld());
        ALyraPlayerController LPC = Cast<ALyraPlayerController>(HUDUtil::GetLocalPCByWorld(GetWorld()));
        UCheatManager CheatManager = IsValid(LPC) ? LPC.CheatManager : nullptr;
        ULyraCheatManager LyraCheatManager = Cast<ULyraCheatManager>(CheatManager);

        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();

        if(IsValid(LPC) && IsValid(LyraCheatManager) && IsValid(GPMSubSystem))
        {
            LyraCheatManager.OnAutoSkipStartVideoDelegate.AddUFunction(this, n"SetAutoSkipCGLog");
            LyraCheatManager.OnOpenGMPanelDelegate.AddUFunction(this, n"OpenGMPanel");
            LyraCheatManager.OnLocalDSDelegate.AddUFunction(this, n"LocalDS");
            LyraCheatManager.OnSetPIERunDSDeleagte.AddUFunction(this, n"SetPIERunDS");
            LyraCheatManager.OnQuitMatchDeleagte.AddUFunction(this, n"QuitMatch");
            Log("UGMMgr::BindDelegate Bind LPC.OnInputGMPanelDelegate");
            Log("UGMMgr::BindDelegate Bind LyraCheatManager.OnAutoSkipStartVideoDelegate");

            OnPreJoinSessionHandle = GPMSubSystem.RegisterListener(GameplayTags::Event_Session_PreJoinSession, this, n"OnPreJoinSession", FPreJoinSessionParam());
            Log("UGMMgr::BindDelegate RegisterListener GameplayTags::Event_GM_GMPanel To OnGMPanel");
        }
        else
        {
            Log("UGMMgr::BindDelegate " + (!IsValid(LPC) ? "LPC Is Null   " : "   ") + (IsValid(LyraCheatManager) ? "LyraCheatManager Is Null" : "") + (IsValid(GPMSubSystem) ? "GPMSubSystem Is Null" : ""));
            System::SetTimerByName(this, n"BindDelegate", 0.2, false);
        }
    }

    UFUNCTION()
    void OnInputGMPanel()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            Log("UGMMgr::OnInputGMPanel");
            GPMSubSystem.BroadcastMessage(GameplayTags::Event_GM_GMPanel, FGMPanelMessage());
        }
        
    }

    
    UFUNCTION()
    void AddInputkeyEvent()
    {
        TaskUtil::UnBindKey(this,n"InputkeyFuc");
        TaskUtil::BindKey(this,n"InputkeyFuc");
    }

    UFUNCTION()
    void InputkeyFuc(FKey InKey, EInputEvent InInputEvent)
    {
        if(InKey == EKeys::F3 && InInputEvent == EInputEvent::IE_Released)
        {
            OnGMPanel(GameplayTags::Event_GM_GMPanel,FGMPanelMessage());
        }
    }


    UFUNCTION()
    void OnGMPanel(FGameplayTag ActualTag, FGMPanelMessage InParam)
    {
        if(CurGap < GapTime)
            return;
        CurGap = 0.f;

        Log("UGMMgrGMGMgg::OnGMPanel");

        auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(MainWndMgr.IsWndCreateAndShow(GameMainWndName::GMPanel, true))
        {
            MainWndMgr.HideWnd(GameMainWndName::GMPanel);
        }
        else
        {
            MainWndMgr.ShowWndAsync(GameMainWndName::GMPanel);
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        CurGap += DeltaTime;
    }

    private void _OnEnetrMap()
    {
        //初始化时执行默认设置
        //local view = ViewMgr:GetFromActiveView(ViewDef.UI_GM)

        //武器收枪动画默认状态
        if(GetGMState_Bool(EFuncEnum::GMMgr_GetWeaponHolsterAnim))
            System::ExecuteConsoleCommand("Weapon.PlayHolsterAnim 1");
        else
            System::ExecuteConsoleCommand("Weapon.PlayHolsterAnim 0");

        //武器生成特效默认状态
        if(GetGMState_Bool(EFuncEnum::GMMgr_GetWeaponSpawnEffect))
            System::ExecuteConsoleCommand("Weapon.PlaySpawnEffect 1");
        else
            System::ExecuteConsoleCommand("Weapon.PlaySpawnEffect 0");

        //滑铲功能默认状态
        if(GetGMState_Bool(EFuncEnum::GMMgr_GetSlideEnabled))
            System::ExecuteConsoleCommand("Character.EnableSlide 1");
        else
            System::ExecuteConsoleCommand("Character.EnableSlide 0");
            
    }

    UFUNCTION()
    void OpenGM()
    {
        auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        MainWndMgr.ShowWndAsync(GameMainWndName::GMPanel);
    }

    UFUNCTION()
    void OnPreJoinSession(FGameplayTag ActualTag, FPreJoinSessionParam InParam)
    {
        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(!IsValid(UIMgr))
        {
            PrintError("UGMMgr::OnPreJoinSession UIMgr Is InValid");
            return;
        }
    }

    UFUNCTION()
    void ReportCharacterInfo()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand("ReportCharacterInfo", PC);

    }

    UFUNCTION()
    bool GetGMState_Bool(EFuncEnum InEnum, bool DefaultVal=false)
    {
        // 设置默认参数
        if(!GMOnOffStateDic.Contains(InEnum))
        {
            GMOnOffStateDic.Add(InEnum, DefaultVal);
        }
        return GMOnOffStateDic[InEnum];
    }

    UFUNCTION()
    void SetGMState_Bool(EFuncEnum InEnum, bool InVal)
    {
        if(!GMOnOffStateDic.Contains(InEnum))
        {
            GMOnOffStateDic.Add(InEnum, false);
        }  
        GMOnOffStateDic[InEnum] = InVal;
    }

    UFUNCTION()
    void GetCharacterInvincibility(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetCharacterInvincibility);
    }

    UFUNCTION()
    void SetCharacterInvincibility(bool& InValue)
    {
        if(InValue)
        {
            System::ExecuteConsoleCommand("god", Gameplay::GetPlayerController(0));
            SetGMState_Bool(EFuncEnum::GMMgr_GetCharacterInvincibility, true);
        }
        else
        {

        }
    }

    UFUNCTION()
    void OpenFriends()
    {
        //Print("Open Friends");
        ViewUtil::ShowWnd(GameMainWndName::FriendTest);
    }

    UFUNCTION()
    void GetAllUltimateSkills()
    {
        UNeonClientSysMgr::Get().GameServerCheatSys.SendGameServerCheat("StrategicSkill", "add_all");
    }

    UFUNCTION()
    void LostAllUltimateSkills()
    {
        UNeonClientSysMgr::Get().GameServerCheatSys.SendGameServerCheat("StrategicSkill", "del_all");
    }

    UFUNCTION()
    void GetUltimateSkill(FString& InSkillID)
    {
        UNeonClientSysMgr::Get().GameServerCheatSys.SendGameServerCheat("StrategicSkill", f"add {InSkillID}");
    }

    UFUNCTION()
    void LostUltimateSkill(FString& InSkillID)
    {
        UNeonClientSysMgr::Get().GameServerCheatSys.SendGameServerCheat("StrategicSkill", f"del {InSkillID}");
    }

    UFUNCTION()
    void GetGlobalShootWeaponUnlimitBullet(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetGlobalShootWeaponUnlimitBullet);
    }

    UFUNCTION()
    void GetPersonalShootWeaponUnlimitBullet(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetPersonalShootWeaponUnlimitBullet);
    }

    UFUNCTION()
    void GMGlobalShootWeaponUnlimitBullet(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            if(InValue)
                System::ExecuteConsoleCommand("ToggleGlobalUnlimitedAmmo true", PC);
            else
                System::ExecuteConsoleCommand("ToggleGlobalUnlimitedAmmo false", PC);
            
            SetGMState_Bool(EFuncEnum::GMMgr_GetGlobalShootWeaponUnlimitBullet, InValue); 
        }  
    }

    UFUNCTION()
    void GMPersonalShootWeaponUnlimitBullet(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            if(InValue)
                System::ExecuteConsoleCommand("TogglePersonalUnlimitedAmmo true", PC);
            else
                System::ExecuteConsoleCommand("TogglePersonalUnlimitedAmmo false", PC);
            
            SetGMState_Bool(EFuncEnum::GMMgr_GetPersonalShootWeaponUnlimitBullet, InValue); 
        }  
    }

    UFUNCTION()
    void GMKillPlayerSelf()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            System::ExecuteConsoleCommand("ApplyDamageToSelf 99999 1", PC);
        }  
    }

    UFUNCTION()
    void GetUnstuckDistanceList(TArray<FString>& OutData)
    {
        OutData.Empty();
        OutData.Add("300");
        OutData.Add("3000");
        OutData.Add("30000");
    }


    UFUNCTION()
    void TeleportPlayerToNavigableLocation(int32& Index)
    {
        float Distance = 3000.f;
        switch(Index)
        {
            case 0:
                Distance = 300.f;
                break;
            case 1:
                Distance = 3000.f;
                break;
            case 2:
                Distance = 30000.f;
                break;
            default:
                Distance = 3000.f;
        }
        APlayerController PC = HUDUtil::GetLocalPCByWorld(GetWorld());
        if(!IsValid(PC))
        {
            Warning("TeleportPlayerToNavigableLocation : PC is null");
            return;
        }
        UCheatManager CheatManager = PC.CheatManager;
        ULyraCheatManager LyraCheatManager = Cast<ULyraCheatManager>(CheatManager);
        if(!IsValid(LyraCheatManager))
        {
            Warning("TeleportPlayerToNavigableLocation : LyraCheatManager is null");
            return;
        }
        APawn ControlledPawn = PC.GetControlledPawn();
        if(IsValid(ControlledPawn))
        {
            FVector TeleportLocation = ControlledPawn.GetActorLocation();
            LyraCheatManager.TeleportToNavigableLocation(TeleportLocation.X, TeleportLocation.Y,TeleportLocation.Z, Distance, true);
        }
        else
        {
            Warning("TeleportPlayerToNavigableLocation : ControlledPawn is null");
        }
    }

    UFUNCTION()
    void GMStreamingAndTeleportPlayerToLocation(FString& InValue)
    {
        Print("GMStreamingAndTeleportPlayerToLocation : "+InValue);
        if(InValue == "" || InValue.IsEmpty())
            return;
        TArray<FString> PramList;
        InValue.ParseIntoArray(PramList, ",");
        APlayerController PC = HUDUtil::GetLocalPCByWorld(GetWorld());
        if(!IsValid(PC))
        {
            Warning("GMStreamingAndTeleportPlayerToLocation : PC is null");
            return;
        }
        UCheatManager CheatManager = PC.CheatManager;
        ULyraCheatManager LyraCheatManager = Cast<ULyraCheatManager>(CheatManager);
        if(!IsValid(LyraCheatManager))
        {
            Warning("GMStreamingAndTeleportPlayerToLocation : LyraCheatManager is null");
            return;
        }
        LyraCheatManager.TeleportToNavigableLocation(String::Conv_StringToInt(PramList[0]), String::Conv_StringToInt(PramList[1]), String::Conv_StringToInt(PramList[2]));
    }

    UFUNCTION()
    void GMDrawRespawnLocationDebugSphere()
    {
        float SphereRadius = 3000.f;

        APlayerController PC = HUDUtil::GetLocalPCByWorld(GetWorld());
        if(!IsValid(PC))
        {
            Warning("GMDrawRespawnLocationDebugSphere : PC is null");
            return;
        }
        UCheatManager CheatManager = PC.CheatManager;
        ULyraCheatManager LyraCheatManager = Cast<ULyraCheatManager>(CheatManager);
        if(!IsValid(LyraCheatManager))
        {
            Warning("GMDrawRespawnLocationDebugSphere : LyraCheatManager is null");
            return;
        }
        LyraCheatManager.DebugDrawFromServer(1);
        System::ExecuteConsoleCommand("NeonCharacter.DestroyCharacter false", PC);
        LyraCheatManager.DrawRespawnLocationDebugSphere(SphereRadius);
    }


    UFUNCTION()
    void GMOpenWeaponDebugPanel()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
             System::ExecuteConsoleCommand("OpenWeaponDebugPanel", PC);
        }
    }

    UFUNCTION()
    void GetGlobalShootWeaponUnlimitSpareBullet(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetGlobalShootWeaponUnlimitSpareBullet);
    }

    UFUNCTION()
    void GetPersonalShootWeaponUnlimitSpareBullet(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetPersonalShootWeaponUnlimitSpareBullet);
    }

    UFUNCTION() 
    void GMGlobalShootWeaponUnlimitSpareBullet(bool& OutVal)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(OutVal)
            System::ExecuteConsoleCommand("ToggleGlobalUnlimitedSpareAmmo true", PC);
        else
            System::ExecuteConsoleCommand("ToggleGlobalUnlimitedSpareAmmo false", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetGlobalShootWeaponUnlimitSpareBullet, OutVal);
    }

    UFUNCTION() 
    void GMPersonalShootWeaponUnlimitSpareBullet(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("TogglePersonalUnlimitedSpareAmmo true", PC);
        else
            System::ExecuteConsoleCommand("TogglePersonalUnlimitedSpareAmmo false", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetPersonalShootWeaponUnlimitSpareBullet, InValue);
    }

    UFUNCTION()
    void GMToggleCrossHairPredictLogic(bool InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("ToggleCrossHairPredictLogic true", PC);
        else
            System::ExecuteConsoleCommand("ToggleCrossHairPredictLogic false", PC);
    }

    UFUNCTION()
    void GMToggleCrossHairNoAimSpecialLogic(bool InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("ToggleCrossHairNoAimSpecialLogic true", PC);
        else
            System::ExecuteConsoleCommand("ToggleCrossHairNoAimSpecialLogic false", PC);
    }

    UFUNCTION()
    void GMUnlimitSkillItemCost(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("ToggleUnlimitSkillItemCost true", PC);
        else
            System::ExecuteConsoleCommand("ToggleUnlimitSkillItemCost false", PC);
            
        SetGMState_Bool(EFuncEnum::GMMgr_GetUnlimitSkillItemCost, InValue);
    }

    UFUNCTION()
    void GetUnlimitSkillItemCost(bool& OutVal)
    {
        //System::ExecuteConsoleCommand("Item.UnlimitSkillItemCost", Gameplay::GetPlayerController(0));
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetUnlimitSkillItemCost);
    }

    UFUNCTION()
    void GMUnlimitEnergy(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("ToggleUnlimitEnergy true", PC);
        else
            System::ExecuteConsoleCommand("ToggleUnlimitEnergy false", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetUnlimitEnergy, InValue); 
    }

    UFUNCTION()
    void GetUnlimitEnergy(bool& OutVal)
    {
        //System::ExecuteConsoleCommand("Player.UnlimitEnergy", Gameplay::GetPlayerController(0));
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetUnlimitEnergy);
    }

    UFUNCTION()
    void SetRepeatChatMsgNum(FString& InValue)
    {
        if(InValue == "" || InValue.IsEmpty())
            return;

        Log(f"GMMgr:SetRepeatChatMsgNum RepeatNum = {InValue}");
        auto NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
        NeonChatSys.SetSendRepeatNum(String::Conv_StringToInt(InValue));
    }

    UFUNCTION()
    void GetaddBagItemInput(FString& OutVal)
    {
        OutVal = "";
    }
    
    UFUNCTION()
    void GMaddBagItem(FString& InValue)
    {
        if(InValue == "" || InValue.IsEmpty())
            return;
        TArray<FString> PramList;
        InValue.ParseIntoArray(PramList, ",");
        APlayerController PC = Gameplay::GetPlayerController(0);
         UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr)
        {
            if(PramList.Num() == 1)
               BackpackComponent.Server_AddItemEntryByID(String::Conv_StringToInt(PramList[0]), 1, EInventoryChangeReason::GM, EItemSourceType::Type_Bag);
            else if(PramList.Num() == 2)
                BackpackComponent.Server_AddItemEntryByID(String::Conv_StringToInt(PramList[0]), String::Conv_StringToInt(PramList[1]), EInventoryChangeReason::GM, EItemSourceType::Type_Bag);
        }
    }

    UFUNCTION()
    void AddTaskBag()
    {
        // TODO: 
        // UTaskMgr TaskMgr = UTaskMgr::Get();
        // if(TaskMgr != nullptr)
        //     TaskMgr.AddTaskBag();
    }

    UFUNCTION()
    void GetWeaponHolsterAnim(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetWeaponHolsterAnim);
    }

    UFUNCTION()
    void SetWeaponHolsterAnim(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("Weapon.PlayHolsterAnim 1", PC);
        else
            System::ExecuteConsoleCommand("Weapon.PlayHolsterAnim 0", PC);
        
        SetGMState_Bool(EFuncEnum::GMMgr_GetWeaponHolsterAnim, InValue);
    }

    UFUNCTION()
    void GetWeaponSpawnEffect(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetWeaponSpawnEffect);
    }

    UFUNCTION()
    void SetWeaponSpawnEffect(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("Weapon.PlaySpawnEffect 1", PC);
        else
            System::ExecuteConsoleCommand("Weapon.PlaySpawnEffect 0", PC);
        
        SetGMState_Bool(EFuncEnum::GMMgr_GetWeaponSpawnEffect, InValue);
    }

    UFUNCTION()
    void GetSlideEnabled(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetSlideEnabled);
    }

    UFUNCTION()
    void SetSlideEnabled(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("Character.EnableSlide 1", PC);
        else
            System::ExecuteConsoleCommand("Character.EnableSlide 0", PC);
        
        SetGMState_Bool(EFuncEnum::GMMgr_GetSlideEnabled, InValue);
    }

    /** 获取TopDown模式状态 */
    UFUNCTION()
    void GetTopDownMode(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetTopDownMode);
    }

    /** 设置TopDown模式状态（已优化为直接调用CheatManager函数） */
    UFUNCTION()
    void SetTopDownMode(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("ToggleTopDownMode 1", PC);
        else
            System::ExecuteConsoleCommand("ToggleTopDownMode 0", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetTopDownMode, InValue);
            
    }

    UFUNCTION()
    void RegisterPlayerInputKey()
    {
        UWorld World = GetWorld();
        if(IsValid(World))
        {
            APlayerController PC = World.GetGameInstance().GetFirstLocalPlayerController(World);
            ANeonPlayerController NPC = IsValid(PC) ? Cast<ANeonPlayerController>(PC) : nullptr;
            if(IsValid(NPC))
            {
                NPC.OnInputKeyDelegate.Unbind(this, n"InputActionFuc");
            }
        }
        
    }

    UFUNCTION()
    void UnRegisterPlayerInputKey()
    {
        UWorld World = GetWorld();
        if(IsValid(World))
        {
            APlayerController PC = World.GetGameInstance().GetFirstLocalPlayerController(World);
            ANeonPlayerController NPC = IsValid(PC) ? Cast<ANeonPlayerController>(PC) : nullptr;
            if(IsValid(NPC))
            {
                NPC.OnInputKeyDelegate.Unbind(this, n"InputActionFuc");
            }
        }
    }

    UFUNCTION()
    void ResetSkillCooldown()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand("ResetAllSkillCoolDowns", PC);
    }

    UFUNCTION()
    void ChangeHeroID(FString& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand("ChangeHeroID " + InValue, PC);
    }

    UFUNCTION()
    void SwitchReplaceSkill(FString& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand("SwitchReplaceSkill " + InValue, PC);
    }

    UFUNCTION()
    void AddUltimateCharges()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand("AddUltimateCharges", PC);
    }

    UFUNCTION()
    void TogglePassiveSkill(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if (IsValid(PC))
        {
            if (InValue)
            {
                System::ExecuteConsoleCommand("TogglePassiveSkill true", PC);
            }
            else
            {
                System::ExecuteConsoleCommand("TogglePassiveSkill false", PC);
            }
            SetGMState_Bool(EFuncEnum::GMMgr_GetPassiveSkillStatus, InValue); 
        }
    }

    UFUNCTION()
    void GetPassiveSkillStatus(bool& OutVal)
    {
        // 设置默认值为true
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetPassiveSkillStatus, true);
    }

    UFUNCTION()
    bool GMMgr_GetCooldownState()
    {
        return GetGMState_Bool(EFuncEnum::GMMgr_GetCooldownState);
    }

    UFUNCTION()
    void EnableInfiniteCooldownAndCharges(bool& InVal1)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);

        System::ExecuteConsoleCommand("EnableInfiniteCooldownAndCharges " + InVal1, PC);
        SetGMState_Bool(EFuncEnum::GMMgr_GetCooldownState, InVal1);
    }

    UFUNCTION()
    void InputActionFuc(FKey InKey, EInputEvent InInputEvent)
    {
        Log("GMMgr:InputActionFuc");
    }

    UFUNCTION()
    void CallMonster()
    {
        bIsActive = !bIsActive;
        UTaskComponent TaskComp = Neon::GetTaskComponent(Gameplay::GetPlayerController(0));
        if(TaskComp != nullptr)
        {
            TaskComp.SetActorActive(1, bIsActive);
        }
    }

    UFUNCTION()
    void SwitchQuality(int32 InValue)
    {
        UGameUserSettings GameUserSettings = UGameUserSettings::GetGameUserSettings();
        if(GameUserSettings != nullptr)
        {
            GameUserSettings.SetPostProcessingQuality(InValue);
            GameUserSettings.SetViewDistanceQuality(InValue);
            GameUserSettings.SetShadowQuality(InValue);
            GameUserSettings.SetGlobalIlluminationQuality(InValue);
            GameUserSettings.SetAntiAliasingQuality(InValue);
            GameUserSettings.SetTextureQuality(InValue);
            GameUserSettings.SetVisualEffectQuality(InValue);
            GameUserSettings.SetFoliageQuality(InValue);
            GameUserSettings.SetShadingQuality(InValue);
            GameUserSettings.ApplySettings(true);
        }
    }

    UFUNCTION()
    void SwitchNeonQuality()
    {
        UGameUserSettings GameUserSettings = UGameUserSettings::GetGameUserSettings();
        if(GameUserSettings != nullptr)
        {
            GameUserSettings.SetShadowQuality(2);
            GameUserSettings.SetAntiAliasingQuality(1);
            GameUserSettings.SetShadingQuality(1);
            GameUserSettings.SetVisualEffectQuality(2);
            GameUserSettings.ApplySettings(true);
        }
    }

    UFUNCTION()
    void SwitchDefaultQuality()
    {
        UGameUserSettings GameUserSettings = UGameUserSettings::GetGameUserSettings();
        if(GameUserSettings != nullptr)
        {
            SwitchQuality(3);
            SwitchNeonQuality();
        }
    }

    UFUNCTION()
    void GetDLSS(bool& OutVal)
    {
        //System::ExecuteConsoleCommand("r.NGX.DLSS.Enable", Gameplay::GetPlayerController(0));
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetDLSS);
    }

    UFUNCTION()
    void GetDLSSG(bool& OutVal)
    {
        //System::ExecuteConsoleCommand("r.Streamline.DLSSG.Enable", Gameplay::GetPlayerController(0));
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetDLSSG);
    }

    UFUNCTION()
    void SetDLSS(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("r.NGX.DLSS.Enable 1", PC);
        else
            System::ExecuteConsoleCommand("r.NGX.DLSS.Enable 0", PC);
        
        SetGMState_Bool(EFuncEnum::GMMgr_GetDLSS, InValue);
    }

    UFUNCTION()
    void SetDLSSG(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("r.Streamline.DLSSG.Enable 1", PC);
        else
            System::ExecuteConsoleCommand("r.Streamline.DLSSG.Enable 0", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetDLSSG, InValue);
    }

    UFUNCTION()
    void GetFSR(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetFSR);
    }

    UFUNCTION()
    void SetFSR(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("r.FidelityFX.FSR4.Enabled 1", PC);
        else
            System::ExecuteConsoleCommand("r.FidelityFX.FSR4.Enabled 0", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetFSR, InValue);
    }

    UFUNCTION()
    void GetFSRG(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetFSRG);
    }

    UFUNCTION()
    void SetFSRG(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("r.FidelityFX.FI.Enabled 1", PC);
        else
            System::ExecuteConsoleCommand("r.FidelityFX.FI.Enabled 0", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetFSRG, InValue);
    }

    UFUNCTION()
    void GetXeSS(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetXeSS);
    }

    UFUNCTION()
    void SetXeSS(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("r.XeSS.Enabled 1", PC);
        else
            System::ExecuteConsoleCommand("r.XeSS.Enabled 0", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetXeSS, InValue);
    }

    UFUNCTION()
    void GetXeFG(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetXeFG);
    }

    UFUNCTION()
    void SetXeFG(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("r.XeSS.FidelityFX.Enabled 1", PC);
        else
            System::ExecuteConsoleCommand("r.XeSS.FidelityFX.Enabled 0", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetXeFG, InValue);
    }

    UFUNCTION()
    void SetAutoSkipCGLog(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(InValue)
            System::ExecuteConsoleCommand("AutoSkipStartVideoLog true", PC);
        else
            System::ExecuteConsoleCommand("AutoSkipStartVideoLog false", PC);

        SetGMState_Bool(EFuncEnum::GMMgr_GetAutoSkipCG, InValue);
    }

    UFUNCTION()
    void GetAutoSkipCG(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetAutoSkipCG);
    }

    UFUNCTION()
    void ShowWeatherController(bool& InValue)
    {
        if (InValue)
            ViewUtil::ShowWnd(GameMainWndName::WBP_GMUDS);
        else
            ViewUtil::HideWnd(GameMainWndName::WBP_GMUDS);
    }

    UFUNCTION()
    void GetNeonAIDebugUIPanelVisibility(bool& OutVal)
    {
        OutVal = ViewUtil::IsShow("AIDebugInfo");
    }

    /** 切换NeonAIDebugUIPanel的可见性 */
    UFUNCTION()
    void SetNeonAIDebugUIPanelVisibility(bool& InValue)
    {
        if (InValue)
        {
            ViewUtil::ShowWnd(GameMainWndName::AIDebugInfo);
        }
        else
        {
            ViewUtil::HideWnd(GameMainWndName::AIDebugInfo);
        }
    }

    UFUNCTION()
    void GetNeonAIEnableSpawn(bool& OutVal)
    {
        // 默认为true
        if(!GMOnOffStateDic.Contains(EFuncEnum::GMMgr_GetNeonAIEnableSpawn))
            GMOnOffStateDic.Add(EFuncEnum::GMMgr_GetNeonAIEnableSpawn, true);
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetNeonAIEnableSpawn);
    }

    UFUNCTION()
    void SetNeonAIEnableSpawn(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand(f"EnableNeonAISpawn {InValue}", PC);
        SetGMState_Bool(EFuncEnum::GMMgr_GetNeonAIEnableSpawn, InValue);
    }

    UFUNCTION()
    void SetNeonAISpawnMaxNum(FString& MaxNum)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand(f"SetNeonAISpawnMaxNum {MaxNum}", PC);
    }

     UFUNCTION()                                                                                                                                                                                                                             
     void StopAllInvasion()                                                                                                                                                                                                                  
     {                                                                                                                                                                                                                                       
        APlayerController PC = Gameplay::GetPlayerController(0);                                                                                                                                                                            
        if(PC == nullptr)                                                                                                                                                                                                                   
        return;                                                                                                                                                                                                                         
        System::ExecuteConsoleCommand("StopAllInvasion", PC);                                                                                                                                                                               
     }

    UFUNCTION()
    void GMKillAllEnemies()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(PC == nullptr)
            return;
        System::ExecuteConsoleCommand("KillAllEnemies", PC);
    }

    UFUNCTION()
    void GetNeonAIEnableHatredSelection(bool& OutVal)
    {
        // 默认为true
        if(!GMOnOffStateDic.Contains(EFuncEnum::GMMgr_GetNeonAIEnableHatredSelection))
            GMOnOffStateDic.Add(EFuncEnum::GMMgr_GetNeonAIEnableHatredSelection, true);
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetNeonAIEnableHatredSelection);
    }

    UFUNCTION()
    void SetNeonAIEnableHatredSelection(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand(f"SetEnableAIHatredTargetSelection {InValue}", PC);
        SetGMState_Bool(EFuncEnum::GMMgr_GetNeonAIEnableHatredSelection, InValue);
    }

    UFUNCTION()
    void GetNeonAIEnableLogic(bool& OutVal)
    {
        // 默认为true
        if(!GMOnOffStateDic.Contains(EFuncEnum::GMMgr_GetNeonAIEnableLogic))
            GMOnOffStateDic.Add(EFuncEnum::GMMgr_GetNeonAIEnableLogic, true);
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetNeonAIEnableLogic);
    }
    
    UFUNCTION()
    void SetNeonAIEnableLogic(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand(f"SetEnableAILogic {InValue}", PC);
        SetGMState_Bool(EFuncEnum::GMMgr_GetNeonAIEnableLogic, InValue);
    }


    UFUNCTION()
    void GetSprintMode(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_GetSprintMode);
    }

    UFUNCTION()
    void SetSprintMode(bool& InValue)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if (nullptr != PC)
        {
            if (InValue)
            {
                System::ExecuteConsoleCommand(f"SetSprintMode 1", PC);
            }
            else
            {
                System::ExecuteConsoleCommand(f"SetSprintMode 0", PC);
            }

            SetGMState_Bool(EFuncEnum::GMMgr_SetSprintMode, InValue);
        }
        
    }

    UFUNCTION()
    void ChangeGMButtonVisible()
    {
        // auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        // if(MainWndMgr.IsWndCreateAndShow(GameMainWndName::GMEntryBtn, true))
        // {
        //     MainWndMgr.HideWnd(GameMainWndName::GMEntryBtn);
        // }
        // else
        // {
        //     MainWndMgr.ShowWndAsync(GameMainWndName::GMEntryBtn);
        // }
    }

    UFUNCTION()
    void ChangeMainUIVisible()
    {
        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(IsValid(UIMgr))
        {
            UCommonActivatableWidget UIGameLayer = UIMgr.GetActivatableWidgetFormLayer(GameplayTags::UI_Layer_Game);
            if(IsValid(UIGameLayer))
            {
                if(bIsMainUIVisible)
                {
                    GameLayerVisibility = UIGameLayer.GetVisibility();
                    UIGameLayer.SetVisibility(ESlateVisibility::Collapsed);
                    bIsMainUIVisible = false;
                }
                else
                {
                    UIGameLayer.SetVisibility(GameLayerVisibility);
                    bIsMainUIVisible = true;
                }       
            }
        }


        auto LayerFlipMgr = UNeonUIMgr::Get().GetLayerFlipMgr();
        if(LayerFlipMgr != nullptr)
        {
            if(_LayerFlipInstID != 0)
            {
                LayerFlipMgr.CancelFlipAction(_LayerFlipInstID);
                _LayerFlipInstID = 0;   

                //LayerFlipMgr.DebugShowAllLayerFlipActionInfo(); // 调试用  
                //UNeonUIMgr::Get().GetLayerMgr().DebugShowAllLayerShowState();  // 调试用          
            }
            else
            {
                TSet<FGameplayTag> AllShowTags;
                AllShowTags.Add(GameplayTags::UMGExt_Layer_GM);
                _LayerFlipInstID = LayerFlipMgr.RequestFlipVisibilityForAllLayers("GMCmd#HideAllLayerExceptGM", false, AllShowTags, TSet<FGameplayTag>());

                //LayerFlipMgr.DebugShowAllLayerFlipActionInfo(); // 调试用
                //UNeonUIMgr::Get().GetLayerMgr().DebugShowAllLayerShowState(); // 调试用
            }

        }

    }
	
	UFUNCTION()
    void SetScreenPercentage20()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
		System::ExecuteConsoleCommand("r.ScreenPercentage 20", PC);
    }
	
	UFUNCTION()
    void SetScreenPercentage60()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
		System::ExecuteConsoleCommand("r.ScreenPercentage 60", PC);
	}
	
	UFUNCTION()
    void SetScreenPercentage75()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
		System::ExecuteConsoleCommand("r.ScreenPercentage 75", PC);
    }
	
	UFUNCTION()
    void SetScreenPercentage100()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
		System::ExecuteConsoleCommand("r.ScreenPercentage 100", PC);
    }
	
	UFUNCTION()
    void SetTranslucencyScreenPercentage60()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
		System::ExecuteConsoleCommand("r.SeparateTranslucencyScreenPercentage 60", PC);
    }
	
	UFUNCTION()
    void SetTranslucencyScreenPercentage70()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
		System::ExecuteConsoleCommand("r.SeparateTranslucencyScreenPercentage 70", PC);
    }
	
	UFUNCTION()
    void SetTranslucencyScreenPercentage80()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
		System::ExecuteConsoleCommand("r.SeparateTranslucencyScreenPercentage 80", PC);
    }
	
	UFUNCTION()
    void SetTranslucencyScreenPercentage100()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
		System::ExecuteConsoleCommand("r.SeparateTranslucencyScreenPercentage 100", PC);
    }
	
    UFUNCTION()
    void OpenGMPanel(bool& bIsEnable)
    {
        if(bIsEnable)
        {
            AddInputkeyEvent();
        }
        else
        {
            TaskUtil::UnBindKey(this,n"InputkeyFuc");
        }
        Log(f"[GMMgr] OpenGMPanel {bIsEnable}");
    }

    UFUNCTION()
    void LocalDS(bool& bIsEnable)
    {
        SetGMState_Bool(EFuncEnum::GMMgr_LocalDS, bIsEnable);
        Log(f"[GMMgr] LocalDS {bIsEnable}");
    }

    UFUNCTION()
    void SetPIERunDS(bool& bIsEnable)
    {
        SetGMState_Bool(EFuncEnum::GMMgr_SetPIERunDS, bIsEnable);
        Log(f"[GMMgr] SetPIERunDS {bIsEnable}");
    }

    UFUNCTION()
    void QuitMatch(bool& bIsEnable)
    {
        Log("UGMMgr QuitMatch");

        //退出房间请求
        if(UNeonClientSysMgr::Get() !=nullptr && UNeonClientSysMgr::Get().NeonRoomMgrSys != nullptr)
        {
            UC2SLeaveRoomMsgObject Data = Cast<UC2SLeaveRoomMsgObject>(NewObject(this, UC2SLeaveRoomMsgObject));
            UNeonClientSysMgr::Get().NeonRoomMgrSys.RequestC2SLeaveRoomMsg(Data);
            Log("UGMMgr QuitMatch RequestC2SLeaveRoomMsg");
        }

        TSoftObjectPtr<UWorld> Level = DTConfigUtil::GetLevelByName(n"L_SplashScreen");
        Gameplay::OpenLevelBySoftObjectPtr(Level);
    }

    UFUNCTION()
    void ImproveMonsterLogPriority(bool& bIsEnable)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand(f"ImproveMonsterLogPriority {bIsEnable}", PC);
    }

    // UFUNCTION()
    // TArray<FString> GetTaskList()
    // {
    //     TArray<FString> BackData;
    //     TaskList.Empty();
    //     for(auto KeyVaue : UTaskDataProvider::Get().TaskList)
    //     {
    //         TaskStateTreeType::UTaskData_ST TaskData = KeyVaue.GetValue();
    //         if(TaskData.TaskState == TaskStateTreeType::ETaskState::Active)
    //         {
    //             BackData.Add(TaskData.TaskConfig.Name.ToString());
    //             TaskList.Add(TaskData);
    //         }
    //     }
    //     for(auto KeyVaue : UTaskDataProvider::Get().TaskList)
    //     {
    //         TaskStateTreeType::UTaskData_ST TaskData = KeyVaue.GetValue();
    //         if(TaskData.TaskState == TaskStateTreeType::ETaskState::Accept)
    //         {
    //             BackData.Add(TaskData.TaskConfig.Name.ToString());
    //             TaskList.Add(TaskData);
    //         }
    //     }
    //     return BackData;
    // }

    UFUNCTION()
    void GetTaskList(TArray<FString>& OutData)
    {
        OutData.Empty();
        TaskList.Empty();
        for(auto KeyVaue : UTaskDataProvider::Get().TaskList)
        {
            TaskStateTreeType::UTaskData_ST TaskData = KeyVaue.GetValue();
            if(TaskData.TaskState == TaskStateTreeType::ETaskState::Active)
            {
                OutData.Add(TaskData.TaskConfig.Name.ToString());
                TaskList.Add(TaskData);
            }
        }
        for(auto KeyVaue : UTaskDataProvider::Get().TaskList)
        {
            TaskStateTreeType::UTaskData_ST TaskData = KeyVaue.GetValue();
            if(TaskData.TaskState == TaskStateTreeType::ETaskState::Accept)
            {
                OutData.Add(TaskData.TaskConfig.Name.ToString());
                TaskList.Add(TaskData);
            }
        }
    }

    UFUNCTION()
    void ST_SetTaskDone(int32& Index)
    {
        if(Index < TaskList.Num())
        {
            TaskStateTreeType::UTaskData_ST TaskData =  TaskList[Index];
            UGameTaskComponent_ST TaskGameStateCP = TaskUtil_ST::GetTaskComponent();
            if(TaskGameStateCP != nullptr)
            {
                TaskGameStateCP.SetTaskDone(TaskData.OwnerTaskContextActor);
            }
        }
    }


    UFUNCTION()
    void ST_SetTaskTargetDone(int32& Index)
    {
        if(Index < TaskList.Num())
        {
            TaskStateTreeType::UTaskData_ST TaskData =  TaskList[Index];
            UGameTaskComponent_ST TaskGameStateCP = TaskUtil_ST::GetTaskComponent();
            if(TaskGameStateCP != nullptr)
            {
                TaskGameStateCP.SetTaskTargetDone(TaskData.OwnerTaskContextActor);
            }
        }
    }


    UFUNCTION()
    void ST_ResetCurTask(int32& Index)
    {
        if(Index < TaskList.Num())
        {
            TaskStateTreeType::UTaskData_ST TaskData =  TaskList[Index];
            UGameTaskComponent_ST TaskGameStateCP = TaskUtil_ST::GetTaskComponent();
            if(TaskGameStateCP != nullptr)
            {
                TaskGameStateCP.ResetCurTask(TaskData.OwnerTaskContextActor);
            }
        }
    }


    UFUNCTION()
    void ST_TPTaskPOI(int32& Index)
    {
        if(Index < TaskList.Num())
        {
            TaskStateTreeType::UTaskData_ST TaskData =  TaskList[Index];

            FVector OutLoc;
            GetRandomPointXY(TaskData.TaskActorServerLocation, 7000, 10000, OutLoc);
            auto LocStr = String::Conv_VectorToString(OutLoc);

            Log(n"LogStateTree", f"GM_TPTaskPOI : Try to TP to {LocStr}");
            APlayerController PC = HUDUtil::GetLocalPCByWorld(GetWorld());
            if(!IsValid(PC))
            {
                Warning("GM_TPTaskPOI : PC is null");
                return;
            }

            UCheatManager CheatManager = PC.CheatManager;
            ULyraCheatManager LyraCheatManager = Cast<ULyraCheatManager>(CheatManager);
            if(!IsValid(LyraCheatManager))
            {
                Warning("GM_TPTaskPOI : LyraCheatManager is null");
                return;
            }

            LyraCheatManager.StreamingAndSetHeroLocation("" + OutLoc.X + " " + OutLoc.Y + " " + OutLoc.Z + " true false");
        }
    }

    bool GetRandomPointXY(const FVector& Origin, float MinDist, float MaxDist, FVector& Out)
    {
        float Angle = Math::FRand() * 2.f * PI;
        float Dist  = Math::RandRange(MinDist, MaxDist);

        float X = Math::Cos(Angle) * Dist;
        float Y = Math::Sin(Angle) * Dist;

        Out = Origin + FVector(X, Y, 0.f);
        return true;
    }

    UFUNCTION()
    void  AddExcavatorProgress()
    {
        UGameTaskComponent_ST TaskComponent = TaskUtil_ST::GetTaskComponent();
        if(TaskComponent != nullptr)
        {
            TaskComponent.AddExcavatorProgress(); 
        }
    }

    UFUNCTION()
    void ST_DoneAllTask()
    {
        UGameTaskComponent_ST TaskGameStateCP = TaskUtil_ST::GetTaskComponent();
        if(TaskGameStateCP != nullptr)
        {
            TaskGameStateCP.DoneAllTask();
        }
    }

    UFUNCTION()
    void GetHallTaskList(TArray<FString>& OutData)
    {
        OutData.Empty();
        HallTaskList.Empty();
        for(auto KeyVaue : UTaskMgr::Get().TaskList)
        {
            UTaskData& TaskData = KeyVaue.GetValue();
            if(TaskData.ServerData.TaskStatus <= UProtoETaskStatus::InProgress())
            {
                OutData.Add(TaskData.TaskConfig.TaskDetail.TaskName.ToString());
                HallTaskList.Add(TaskData);
                Log(f"TaskData.ServerData.TaskStatus:{TaskData.ServerData.TaskStatus}");
            }
        }
        
    }


    UFUNCTION()
    void SetHallTaskDone(int32& Index)
    {
        if(Index < HallTaskList.Num())
        {
            UTaskData TaskData =  HallTaskList[Index];
            Log(f"gm SetHallTaskDone TaskId:{TaskData.TaskId}");
            UTaskMgr::Get().Client_SendTaskFinishMsg(TaskData.TaskId,TaskUtil::GetMyPlayerUID());
        }
    }

    UFUNCTION()
    void SetHallTaskTargetDone(int32& Index)
    {
        if(Index < HallTaskList.Num())
        {
            UTaskData TaskData =  HallTaskList[Index];
            Log(f"gm SetHallTaskTargetDone TaskId:{TaskData.TaskId}");
            UTaskMgr::Get().Client_SendTaskProgressUpdateMsg(TaskData.TaskId,1,TaskUtil::GetMyPlayerUID());
        }
    }


    UFUNCTION()
    void ResetCurHallTask(int32& Index)
    {
         if(Index < HallTaskList.Num())
        {
            UTaskData TaskData =  HallTaskList[Index];
            APlayerController PC = Gameplay::GetPlayerController(0);
            System::ExecuteConsoleCommand(f"GameServerCheat.Task reset {TaskData.TaskId}", PC);
            
            Log(f"gm ResetCurHallTask TaskId:{TaskData.TaskId}");
        }
    }

    UFUNCTION()
    void ResetAllHallTask()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        System::ExecuteConsoleCommand(f"GameServerCheat.Task reset all", PC);
        UTaskMgr::Get().bHasGetHallTask = false;
        UTaskMgr::Get().SendTaskInfoReq();
        Log(f"gm ResetAllHallTask");
    }

    UFUNCTION()
    void GetHallTaskAwardList(TArray<FString>& OutData)
    {
        OutData.Empty();
        HallTaskAwardList.Empty();
        for(auto KeyVaue : UTaskMgr::Get().TaskList)
        {
            UTaskData& TaskData = KeyVaue.GetValue();
            if(TaskData.ServerData.TaskStatus == UProtoETaskStatus::Completed())
            {
                OutData.Add(TaskData.TaskConfig.TaskDetail.TaskName.ToString());
                HallTaskAwardList.Add(TaskData);
            }
        }
    }

    UFUNCTION()
    void GetAwardHallTask(int32& Index)
    {
         if(Index < HallTaskAwardList.Num())
        {
            UTaskData TaskData =  HallTaskAwardList[Index];
            UTaskMgr::Get().SendTaskRewardReq(TaskData.TaskId);
            Log(f"gm GetAwardHallTask TaskId:{TaskData.TaskId}");
        }
    }

    UFUNCTION()
    void  HallTaskWeapon()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr)
        {
            BackpackComponent.Server_AddItemEntryByID(3007, 1, EInventoryChangeReason::GM, EItemSourceType::Type_Bag);
            EItemSourceType CorrType = BackpackComponent.GetCorrectionItemSourceType(50300203, EItemSourceType::Type_Bag );
            BackpackComponent.Server_AddItemEntryByID(50300203, 100, EInventoryChangeReason::GM, CorrType);
        }
    }

    UFUNCTION()
    void SetWeatherToClose()
    {
       APlayerController PC =  Neon::GetLocalPlayerController(this);
        if(!IsValid(PC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(PC.PlayerState);
        if(IsValid(LPS))
        {
            UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
            if(IsValid(WeatherActorComp))
            {
                WeatherActorComp.CloseWeather_Server();
            }
        }
    }

    UFUNCTION()
    void SetWeatherToOpen()
    {
        APlayerController PC =  Neon::GetLocalPlayerController(this);
        if(!IsValid(PC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(PC.PlayerState);
        if(IsValid(LPS))
        {
            UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
            if(IsValid(WeatherActorComp))
            {
                WeatherActorComp.OpenWeather_Server();
            }
        }
    }

    UFUNCTION()
    void GetWeatherEffectState(bool& OutVal)
    {
        OutVal = GetGMState_Bool(EFuncEnum::GMMgr_Weather_EffectSpawn);
    }

    UFUNCTION()
    void SetWeatherEffectState(bool& bOpen)
    {
        APlayerController PC =  Neon::GetLocalPlayerController(this);
        if(!IsValid(PC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(PC.PlayerState);
        if(IsValid(LPS))
        {
            UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
            if(IsValid(WeatherActorComp))
            {
                if(!bOpen)
                {
                    WeatherActorComp.OpenLightningSpawn_Server();
                }
                else
                {
                    WeatherActorComp.StopLightningSpawn_Server();
                }
                SetGMState_Bool(EFuncEnum::GMMgr_Weather_EffectSpawn, bOpen); 
            }
        }
    }

    UFUNCTION()
    void SpawnWeatherEffect()
    {
        APlayerController PC =  Neon::GetLocalPlayerController(this);
        if(!IsValid(PC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(PC.PlayerState);
        if(!IsValid(LPS)) return;
        APawn player = LPS.GetPawn();
        if(IsValid(player))
        {
            UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
            if(IsValid(WeatherActorComp))
            {
                WeatherActorComp.SpawnWeatherEffect_Server(player.GetActorLocation() + LPS.GetPlayerController().GetActorForwardVector()*1000);
            }
        }
    }

    UFUNCTION()
    void GetNeonAIEnableAnomalyDetection(bool &bEnable)
    {
        bEnable = UNeonAIAnomalyDetectionComponent::GetEnableAnomalyDetection();
    }

    UFUNCTION()
    void SetNeonAIEnableAnomalyDetection(bool &bEnable)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);

        if (bEnable)
        {
            System::ExecuteConsoleCommand("NeonAIEnableAnomalyDetection 1", PC);
        }
        else
        {
            System::ExecuteConsoleCommand("NeonAIEnableAnomalyDetection 0", PC);
        }
    }

    
    UFUNCTION()
    void GetNeonAIEnableAnomalyDetectionUI(bool &bEnable)
    {
        bEnable = UNeonAIAnomalyDetectionComponent::GetEnableAnomalyDetectionUI();
    }

    UFUNCTION()
    void SetNeonAIEnableAnomalyDetectionUI(bool &bEnable)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);

        if (bEnable)
        {
            System::ExecuteConsoleCommand("NeonAIEnableAnomalyDetectionUI 1", PC);
        }
        else
        {
            System::ExecuteConsoleCommand("NeonAIEnableAnomalyDetectionUI 0", PC);
        }
    }

    UFUNCTION()
    void HighlightAllPOI()
    {
        UNeonMapSubsystem Subsystem = UNeonMapSubsystem::Get();
        if(Subsystem != nullptr)
        {
            auto MapComponent = Subsystem.GetMapComponent();
            if(MapComponent != nullptr)
            {
                MapComponent.HighlightPOIWithinTheRange(FVector(0,0,0),1000); //点亮(0,0,0)点周围半径一千米的范围
            }
        }
    }
}