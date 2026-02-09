UCLASS()
class AWeatherInteractDevice_AS : AInteractStepDeviceBase_AS
{
//#region REGION Var
    private UEffectSequenceComponent_AS StartSequenceComp = nullptr;
    private UWidgetAnimSequenceComponent_AS WidgetAnimSequenceComp = nullptr;
    private UTokenConsumptionComponent_AS TokenCheckComp = nullptr;
    private UStaticMeshComponent Widget_back = nullptr;
    
    private UWeatherWeapons_Coding_Panel WeatherWeapons_Coding_Panel = nullptr;
    private UMissionCom_WeatherWeapons_TaskStart MissionCom_WeatherWeapons_TaskStart = nullptr;
    private UWeatherWeapons_Coordinate_Panel CoordinatePanel = nullptr;
    private UWeatherWeapons_DetectionMark DetectionMark = nullptr;
    private UWeatherWeapons_ProgressPrompt ProgressPrompt = nullptr;
    private UWeatherWeapons_Coding_Second CodingSecond = nullptr;
    private UMissionCom_ConfirmBtn MissionComConfirmBtn = nullptr;
    private UMissionCom_Tips MissionCom_Tips = nullptr;
    private UMissionCom_TokenProgress TokenProgressWidget = nullptr;
    private UWeatherWeapons_ClearFault ClearFault = nullptr; 
    
    private AWeatherWeapon_AS WeatherWeapon = nullptr;

    private UWeatherInteractDeviceConfig WeatherDACfg = nullptr;
    private TArray<TWeakObjectPtr<AWeatherActorBase_AS>> WeatherActors = TArray<TWeakObjectPtr<AWeatherActorBase_AS>>();
    private TArray<TWeakObjectPtr<AWeatherSocketInteractDevice_AS>> SocketActors = TArray<TWeakObjectPtr<AWeatherSocketInteractDevice_AS>>();

    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_ActiveWeatherCodes)
    TArray<uint64> ActiveWeatherCodes = TArray<uint64>();
//#endregion REGION Var

//#region REGION Other
    AWeatherInteractDevice_AS() {}

    void OnDataAssetCfgLoadedForInit(UObject LoadedObject) override
    {
        Super::OnDataAssetCfgLoadedForInit(LoadedObject);
        if(!IsValid(LoadedObject))
        {
            Error(f"AWeatherInteractDevice_AS::OnDataAssetCfgLoadedForInit: LoadedObject is null NetMode:{NetMode}");
            return;
        }
        WeatherDACfg = Cast<UWeatherInteractDeviceConfig>(LoadedObject);
        
        FindWidgetAndNiagara();
        FindActor();
        InitSocketPins();
        ResetWidgetAndNiagara();

        NetMode = GetWorld().GetNetMode();
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            //服务器监听可破坏物破坏事件
            OnKillSceneDestroyable_LH = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Task_KillFortressDestroyable, this, n"OnKillSceneDestroyable_Server", FTaskMessageStruct());
        }
    }

    UFUNCTION()
    void UpdateWidgetBlock()
    {
        if(IsValid(Widget_back))
        {
            Widget_back.SetVisibility(IsInInteract() && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()));
        }
    }

    /** 服务器上初始化所有插销 */
    private void InitSocketPins()
    {
        if(!Neon::IsDedicatedServerOrStandalone(this))
            return;

        if(!NormalCheck("InitSocketPins"))
            return;

        TArray<AActor> PinActors;
		Gameplay::GetAllActorsOfClass(AWeatherPin_PickItem, PinActors);
        for(auto& PinActor : PinActors)
        {
            AWeatherPin_PickItem Pin = Cast<AWeatherPin_PickItem>(PinActor);
            if(IsValid(Pin) && Pin.ActorId == WeatherDACfg.SocketPinActorID)
            {
                Pin.SetTaskItemState(ETaskItemState::State2);
            }
        }
    }

    /** 根据配置ActorID获取Actor */
    private void FindActor()
    {
        //天气对象
        WeatherActors.Empty();
        TArray<AActor> Actors;
        Gameplay::GetAllActorsOfClass(AWeatherActorBase_AS, Actors);
        for(auto& Actor : Actors)
        {
            AWeatherActorBase_AS WeatherActor = Cast<AWeatherActorBase_AS>(Actor);
            if(IsValid(WeatherActor) && WeatherActor.ActorId == WeatherDACfg.WeatherActorActorID)
            {
                WeatherActors.Add(WeatherActor);
            }
        }

        //插座对象(每个插座配置的SocketIndex独一无二)
        Actors.Empty();
        Gameplay::GetAllActorsOfClass(AWeatherSocketInteractDevice_AS, Actors);
        while(SocketActors.Num() < Actors.Num())
            SocketActors.Add(nullptr);
        for(auto& Actor : Actors)
        {
            AWeatherSocketInteractDevice_AS SocketActor = Cast<AWeatherSocketInteractDevice_AS>(Actor);
            if(IsValid(SocketActor) && SocketActors.IsValidIndex(SocketActor.SocketIndex) && WeatherDACfg.SocketActorID == SocketActor.ActorId)
            {
                //根据配置顺序放到数组
                SocketActors[SocketActor.SocketIndex] = SocketActor;
            }
        }

        //天气武器
        Actors.Empty();
        Gameplay::GetAllActorsOfClass(AWeatherWeapon_AS, Actors);
        for(auto& Actor : Actors)
        {
            AWeatherWeapon_AS WeaponActor = Cast<AWeatherWeapon_AS>(Actor);
            if(IsValid(WeaponActor) && WeaponActor.ActorId == WeatherDACfg.WeaponActorID)
            {
                WeatherWeapon = WeaponActor;
                break;
            }
        }
    }

    /** 获取UI/特效组件 */
    protected void FindWidgetAndNiagara()
    {
        Widget_back = GetComponent(UStaticMeshComponent, n"Widget_back");
        StartSequenceComp = GetComponent(UEffectSequenceComponent_AS, n"StartSequenceComp");
        WidgetAnimSequenceComp = GetComponent(UWidgetAnimSequenceComponent_AS, n"WidgetAnimSequenceComp");
        TokenCheckComp = GetComponent(UTokenConsumptionComponent_AS, n"TokenConsumptionComponent_AS");

        UWidgetComponent CodingPanelComp = GetComponent(UWidgetComponent, n"WeatherWeapons_Coding_Panel");
        if(IsValid(CodingPanelComp))
        {
            WeatherWeapons_Coding_Panel = Cast<UWeatherWeapons_Coding_Panel>(CodingPanelComp.GetWidget());
            if(IsValid(WeatherWeapons_Coding_Panel))
            {
                CoordinatePanel = WeatherWeapons_Coding_Panel.WBP_WeatherWeapons_Coordinate_Panel;
                DetectionMark = WeatherWeapons_Coding_Panel.WBP_WeatherWeapons_DetectionMark;
                ProgressPrompt = WeatherWeapons_Coding_Panel.WBP_WeatherWeapons_ProgressPrompt; 
                MissionComConfirmBtn = WeatherWeapons_Coding_Panel.WBP_MissionCom_ConfirmBtn;
                CodingSecond = WeatherWeapons_Coding_Panel.WBP_WeatherWeapons_Coding_Second;
                ClearFault = WeatherWeapons_Coding_Panel.WBP_WeatherWeapons_ClearFault;
            }
        } 

        UWidgetComponent TaskStartComp = GetComponent(UWidgetComponent, n"MissionCom_WeatherWeapons_TaskStart");
        if(IsValid(TaskStartComp))
            MissionCom_WeatherWeapons_TaskStart = Cast<UMissionCom_WeatherWeapons_TaskStart>(TaskStartComp.GetWidget());

        UWidgetComponent MissionComTipsComp = GetComponent(UWidgetComponent, n"MissionCom_Tips");
        if(IsValid(MissionComTipsComp))
            MissionCom_Tips = Cast<UMissionCom_Tips>(MissionComTipsComp.GetWidget());

        UWidgetComponent TokenProgressWidgetComp = GetComponent(UWidgetComponent, n"TokenProcess");
        if(IsValid(TokenProgressWidgetComp))
            TokenProgressWidget = Cast<UMissionCom_TokenProgress>(TokenProgressWidgetComp.GetWidget());
    }

    /** 重置UI/特效组件为默认表现 */
    protected void ResetWidgetAndNiagara()
    {
        if(!Neon::IsClientOrStandalone(this))
            return;

        if(!NormalCheck("ResetWidgetAndNiagara"))
            return;

        WeatherWeapons_Coding_Panel.SetVisibility(ESlateVisibility::Collapsed);
        MissionCom_WeatherWeapons_TaskStart.SetVisibility(ESlateVisibility::Collapsed);
        MissionCom_Tips.SetVisibility(ESlateVisibility::Collapsed);
    }

    protected void StartInteract() override
    {
        Super::StartInteract();
        
        FLoadData Data;
        Data.Object = this;
        Data.CallBackName = n"OnDataAssetCfgLoaded";
        FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        InteractDeviceUtil::LoadAssetBySoftPtr(Cfg.DeviceConfig, Data);

        UpdateWidgetBlock();
    }

    protected void EndInteract() override
    {
        Super::EndInteract();
        UpdateWidgetBlock();
    }

    /** 加载数据资产配置回调 */
    UFUNCTION()
    void OnDataAssetCfgLoaded(UObject LoadedObject)
    {
        if(!IsValid(LoadedObject))
        {
            Error(f"AWeatherInteractDevice_AS::OnDataAssetCfgLoaded: LoadedObject is null NetMode:{NetMode}");
            return;
        }
        WeatherDACfg = Cast<UWeatherInteractDeviceConfig>(LoadedObject);
        
        StartByStep();
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        Super::OnStateChanged();
        
        ETaskItemState CurState = GetTaskItemState();
        FName Name = GetName();

        switch(CurState)
        {
            case ETaskItemState::State15:
            {
                if(Neon::IsDedicatedServerOrStandalone(this))
                    SubmitCurrentDestroyedCount_Server();
                break;
            }
            default:
            break;
        }
    }
//#endregion REGION Other

//#region REGION Input
    protected void Input_Pressed_AllClient(FGameplayTag InputTag) override
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AWeatherInteractDevice_AS::Input_Pressed_AllClient NetMode:{NetMode} InputTag:{InputTag} Step:{Step}");
        if(NetMode != ENetMode::NM_Client)
            return;

        if(Step == 6)
            Input_Pressed_Socket(InputTag);
        else if(Step == 8)
            Input_Pressed_Aiming(InputTag);
    }

    protected void Input_Released_AllClient(FGameplayTag InputTag) override
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AWeatherInteractDevice_AS::Input_Released_AllClient NetMode:{NetMode} InputTag:{InputTag} Step:{Step}");
        if(NetMode != ENetMode::NM_Client)
            return;
    }
//#endregion REGION Input

//#region REGION Check
    /** 常规检查 */
    bool NormalCheck(FString FuncName) override
    {
        if(!Super::NormalCheck(FuncName))
            return false;
        
        NetMode = GetWorld().GetNetMode();
        if(!IsValid(WeatherDACfg))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: DACfg is null NetMode:{NetMode}");
            return false;
        }

        if(!IsValid(WeatherWeapon))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: WeatherWeapon is null NetMode:{NetMode}");
            return false;
        }

        if(!IsValid(TokenCheckComp))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: TokenCheckComp is null NetMode:{NetMode}");
            return false;
        }
        
        if(Neon::IsClientOrStandalone(this) && !IsValid(StartSequenceComp))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: StartSequenceComp is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(WidgetAnimSequenceComp))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: WidgetAnimSequenceComp is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(WeatherWeapons_Coding_Panel))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: WeatherWeapons_Coding_Panel is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(CoordinatePanel))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: CoordinatePanel is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(DetectionMark))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: DetectionMark is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(ProgressPrompt))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: ProgressPrompt is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(MissionComConfirmBtn))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: MissionComConfirmBtn is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(CodingSecond))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: CodingSecond is null NetMode:{NetMode}");
            return false;
        }
        
        if(Neon::IsClientOrStandalone(this) && !IsValid(ClearFault))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: ClearFault is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(MissionCom_WeatherWeapons_TaskStart))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: MissionCom_WeatherWeapons_TaskStart is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(MissionCom_Tips))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: MissionCom_Tips is null NetMode:{NetMode}");
            return false;
        }

        if(Neon::IsClientOrStandalone(this) && !IsValid(TokenProgressWidget))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AAWeatherInteractDevice_AS::NormalCheck: TokenProgressWidget is null NetMode:{NetMode}");
            return false;
        }

        return true;
    }
//#endregion REGION Check

//#region REGION Step
    void StartByStep() override
    {
        Super::StartByStep();
        
        if(Step == 1)
            Start_StartNSSequence();
        else if(Step == 2)
            Start_PermissionCheck();
        else if(Step == 3)
            Start_PreCheckBreakdown();
        else if(Step == 4)
            Start_CheckBreakdown();
        else if(Step == 5)
            Start_CheckPerformance();
        else if(Step == 6)
            Start_Socket();
        else if(Step == 7)
            Start_Install();
        else if(Step == 8)
            Start_Aiming();
    }
//#endregion REGION Step

//#region REGION Net
    UFUNCTION()
    void OnRep_ActiveWeatherCodes()
    {
        WeatherWeaponUtil::PrintWeatherCodes(f"AWeatherInteractDevice_AS::OnRep_ActiveWeatherCodes NetMode:{NetMode}", ActiveWeatherCodes);
    }

    void OnRep_TaskActive() override
    {
        Super::OnRep_TaskActive();
        InteractDeviceUtil::SetBuoyActorUI(this, bTaskActive);
    }

    void ReceiveData(FInteractDeviceData InData) override
    {
        Super::ReceiveData(InData);

        if(!NormalCheck("ReceiveData"))
            return;

        NetMode = GetWorld().GetNetMode();
        if(InData.IntArr[0] == 1)   //1:输入按下/松开
        {
            if(Neon::IsDedicatedServerOrStandalone(this) && Step == 8 && AimingUpdateStep == 1)
            {
                if(InData.IntArr[1] == 0)
                    PressedTags_Aiming.AddTag(InData.TagArr[0]);
                else
                    PressedTags_Aiming.RemoveTag(InData.TagArr[0]);
            }
        }
        else if(InData.IntArr[0] == 3) //3:所有祟障清除完成
        {
            AllDestroyableCleared_Client();
        }
        else if(InData.IntArr[0] == 4)   //4.无故障演出
        {
            PerformanceStep = InData.IntArr[1];
        }
        else if(InData.IntArr[0] == 5)
        {
            bIsFirstUpdate_Socket = false;
            OnRep_Socket();
        }
        else if(InData.IntArr[0] == 6)
        {
            bKeyPress_Socket = true;
            OnRep_bKeyPress_Socket();
        }
        else if(InData.IntArr[0] == 7)  //7.更新瞄准表现进度
        {
            AimingUpdateStep = InData.IntArr[1];
            OnRep_Aiming();
        }
        else if(InData.IntArr[0] == 8)  //8.更新瞄准坐标
        {
            CoordPosition = FVector2D(InData.FloatArr[0], InData.FloatArr[1]);
            OnRep_Aiming();
        }
        else if(InData.IntArr[0] == 9) //9.插销检测步骤结束
        {
            End_Socket();
        }
        else if(InData.IntArr[0] == 10) //10.瞄准点状态改变
        {
            SelectCoordState = EWW_SelectCoordinatesState(InData.IntArr[1]);
            OnRep_SelectCoordState();
        }
        else if(InData.IntArr[0] == 11) //11.设置天气武器状态
        {
            WeatherWeapon.WeaponState = EWeatherWeaponState(InData.IntArr[1]);
            if(InData.FloatArr.Num() >= 2 && InData.FloatArr[0] >= 0 && InData.FloatArr[1] >= 0)
            {
                WeatherWeapon.AimingPosition.X = InData.FloatArr[0];
                WeatherWeapon.AimingPosition.Y = InData.FloatArr[1];
            }
        }
        else if(InData.IntArr[0] == 13) //13.Token
        {
            if(InData.IntArr[1] == 0)
                Server_TryConsumeToken();
            else
                Client_NotifyConsumeResult(InData.IntArr[2] == 0 ? false : true);
        }
        else if(InData.IntArr[0] == 14) //14:天气武器开火
        {
            //服务器和模拟段开火
            if(Neon::IsDedicatedServerByObject(this) || !InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            {
                FWeatherWeaponContext Context(this);
                WeatherWeapon.StartFire(Context);
            }
        }
    }
//#endregion REGION Net

//#region REGION Getter
    UWeatherInteractDeviceConfig GetWeatherConfig() { return WeatherDACfg; }
    uint64 GetCurrentWeatherCode() { return CurrentWeatherCode; }
    const TArray<TWeakObjectPtr<AWeatherActorBase_AS>>& GetWeatherActors() { return WeatherActors; }
    const TArray<uint64>& GetActiveWeatherCodes() { return ActiveWeatherCodes; }
//#endregion REGION Getter

//#region REGION 交互步骤-开始特效序列
    private void Start_StartNSSequence()
    {
        if(NormalCheck("Start_AwaitComfirm") && Neon::IsClientOrStandalone(this))
        {
            StartSequenceComp.OnEffectSequenceFinishEvent.AddUFunction(this, n"OnEffectSequenceFinishHandle");
            StartSequenceComp.StartPlay();
        }
    }

    private void End_StartNSSequence()
    {
        StartSequenceComp.HideAllNSComp();
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            DeactiveDevice(true, false, false);
    }

    UFUNCTION()
    private void OnEffectSequenceFinishHandle()
    {
        StartSequenceComp.OnEffectSequenceFinishEvent.Clear();
        End_StartNSSequence();
    }
//#endregion REGION 交互步骤

//#region REGION 交互步骤-权限检测
    private void Start_PermissionCheck()
    {
        if(!NormalCheck("Start_PermissionCheck") || !Neon::IsClientOrStandalone(this))
            return;

        if (TokenCheckComp.GetIsLocked())
        {
            // 清理旧绑定（防止多次交互导致委托爆炸）
            TokenProgressWidget.OnCheckPermissionRequired.Clear();
            TokenProgressWidget.OnConsumeTokenRequired.Clear();
            TokenProgressWidget.OnProcessFinished.Clear();

            // 绑定 UI 事件到本类的处理函数
            TokenProgressWidget.OnCheckPermissionRequired.BindUFunction(this, n"HandleUI_CheckToken"); // 检查是否有票
            TokenProgressWidget.OnConsumeTokenRequired.BindUFunction(this, n"HandleUI_ConsumeToken");  // 确认消耗
            TokenProgressWidget.OnProcessFinished.BindUFunction(this, n"OnTokenUIFinished");         // 流程结束（成功/失败）
            
            // 开始 UI 上的进度条流程
            TokenProgressWidget.StartUnlockProcess();
        }
        else
        {
            End_PermissionCheck();
            return;
        }
    }

    private void End_PermissionCheck()
    {
        if(Neon::IsClientOrStandalone(this))
        {
            TokenProgressWidget.SetVisibility(ESlateVisibility::Collapsed);
            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
                DeactiveDevice(true, false, false);
        }
    }

    /** UI请求检查权限：判断背包里有没有 Token */
    UFUNCTION()
    private void HandleUI_CheckToken() 
    {   
        // 获取当前交互玩家的角色对象
        ALyraCharacter TryInrPlayer = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
        // 只读检查 (Peek)，不消耗
        bool bHasToken = TokenCheckComp.AttemptUnlock(TryInrPlayer);
        // 告诉 UI 结果，UI 根据结果决定是显示“通过”还是“拒绝”
        TokenProgressWidget.ReceivePermissionResult(bHasToken);
    }

    /** UI请求消耗：玩家在 UI 上确认使用，或自动流程走到消耗步骤 */
    UFUNCTION()
    private void HandleUI_ConsumeToken()
    {
        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(13);
            SendData.IntArr.Add(0);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
        }
    }

    UFUNCTION()
    private void OnTokenUIFinished(bool bWasSuccessful)
    {
        if (bWasSuccessful)
            End_PermissionCheck();
    }

    /** [Server] 服务端执行扣除逻辑 */
    UFUNCTION()
    void Server_TryConsumeToken()
    {
        if(!Neon::IsDedicatedServerOrStandalone(this)) 
            return;

        ALyraCharacter TryInrPlayer = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
        bool bSuccess = TokenCheckComp.AttemptUnlockToConsume(TryInrPlayer);
        FInteractDeviceData SendData;
        SendData.IntArr.Add(13);
        SendData.IntArr.Add(1);
        SendData.IntArr.Add(bSuccess ? 1 : 0);
        InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
    }

    /** [Client] 客户端接收消耗结果 */
    private void Client_NotifyConsumeResult(bool bSuccess)
    {
        if(!Neon::IsClientOrStandalone(this) || !NormalCheck("Client_NotifyConsumeResult"))
            return;

        TokenProgressWidget.ReceiveConsumeResult(bSuccess);
    }
//#endregion REGION 交互步骤

//#region REGION 交互步骤-检测预表演
    private void Start_PreCheckBreakdown()
    {
        if(Neon::IsClientOrStandalone(this))
            UpdateWidget_PreCheckBreakdown();
    }

    private void End_PreCheckBreakdown()
    {
        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            DeactiveDevice(true, false, false);
    }

    /** 更新UI */
    private void UpdateWidget_PreCheckBreakdown()
    {
        if(!NormalCheck("UpdateWidget_PreCheckBreakdown") || Step != 3 || !WeatherDACfg.TaskStartData.IsValidIndex(0))
            return;

        //设置标题文本
        FMO_TaskStartData TaskStartData = FMO_TaskStartData();
        TaskStartData = WeatherDACfg.TaskStartData[0];
        TaskStartData.TotalNum = 0;
        MissionCom_WeatherWeapons_TaskStart.SetData(TaskStartData);
        //循环动画参数
        InteractWidgetAnimSequence::FWidgetPlayAnimParams LoopAnimParams;
        LoopAnimParams.NumLoopsToPlay = 0;
        //进度条、测试动画参数
        float ProgressBarAimLength = WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar).GetEndTime();
        float TestAimLength = WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Test).GetEndTime();
        InteractWidgetAnimSequence::FWidgetPlayAnimParams ProgressBarAnimParams;
        InteractWidgetAnimSequence::FWidgetPlayAnimParams TestAnimParams;
        ProgressBarAnimParams.PlaybackSpeed = ProgressBarAimLength / WeatherDACfg.ProgressBarAimTime_PreCheck;    //设置进度条动画播放速度
        TestAnimParams.PlaybackSpeed = (TestAimLength * ProgressBarAnimParams.PlaybackSpeed) / ProgressBarAimLength;    //设置测试动画播放速度

        InteractWidgetAnimSequence::FWidgetAnimPackage AnimPackage;
        AnimPackage.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Start));
        AnimPackage.AddElem(ProgressPrompt, ProgressPrompt.GetAnimationBy(EWW_AnimType::Start));
        AnimPackage.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Loop), LoopAnimParams);
        AnimPackage.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar), ProgressBarAnimParams);
        AnimPackage.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Test), TestAnimParams);

        WidgetAnimSequenceComp.ResetWidgetAnimSequence();
        WidgetAnimSequenceComp.Enqueue(MissionCom_WeatherWeapons_TaskStart, MissionCom_WeatherWeapons_TaskStart.GetAnimationBy(EWW_AnimType::Start));   //显示标题UI
        WidgetAnimSequenceComp.Enqueue(MissionCom_WeatherWeapons_TaskStart, MissionCom_WeatherWeapons_TaskStart.GetAnimationBy(EWW_AnimType::Out));     //退出标题UI
        WidgetAnimSequenceComp.Enqueue(AnimPackage); //开始检测表现
        WidgetAnimSequenceComp.OnWidgetAnimEvent.AddUFunction(this, n"OnWidgetAnimEventHandle_PreCheckBreakdown");
        WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnCodingPanelStartFinishHandle");
        WidgetAnimSequenceComp.StartPlay();
    }

    UFUNCTION()
    void OnWidgetAnimEventHandle_PreCheckBreakdown(UUserWidget InWidget, UWidgetAnimation InAnim, InteractWidgetAnimSequence::FWidgetPlayAnimParams InParams)
    {
        if(InAnim == WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar))
        {
            FWW_CodingPanelData UIData;
            UIData.bShowProgressBar = true;
            WeatherWeapons_Coding_Panel.SetData(UIData);
        }
        else if(InAnim == ProgressPrompt.GetAnimationBy(EWW_AnimType::Start))
            ProgressPrompt.SetData(WeatherDACfg.PromptData_PreCheck);
        else if(InAnim == WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Test))
        {
            FWW_CodingPanelData UIData;
            UIData.bShowProgressBar = true;
            UIData.bShowFrameProgress = true;
            WeatherWeapons_Coding_Panel.SetData(UIData);
        }
    }

    /** 动画序列结束 */
    UFUNCTION()
    private void OnCodingPanelStartFinishHandle()
    {
        System::SetTimer(this, "OnCheckProgressStopHandle", WeatherDACfg.StopCheckTime_PreCheck, false);
    }

    /** 读条中断处理 */
    UFUNCTION()
    private void OnCheckProgressStopHandle()
    {
        if(!NormalCheck("OnCheckProgressStopHandle"))
            return;

        //中断读条
        WeatherWeapons_Coding_Panel.StopAnimBy(EWW_AnimType::Loop);
        WeatherWeapons_Coding_Panel.StopAnimBy(EWW_AnimType::ProgressBar);
        WeatherWeapons_Coding_Panel.StopAnimBy(EWW_AnimType::Test);

        End_PreCheckBreakdown();
    }
//#endregion REGION 交互步骤

//#region REGION 交互步骤-清除菌丝
    private bool bSubmited_Server = false;
    private FGameplayMessageListenerHandle OnKillSceneDestroyable_LH;

    // [UpLeft:0, DownLeft:1, UpRight:2, DownRight:3]
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_HasDestroyFlags)
    TMap<int32, bool> HasDestroyFlags;

    private void Start_CheckBreakdown()
    {
        if(Neon::IsDedicatedServerOrStandalone(this))
            CheckEnd_Server_CheckBreakdown();
        if(!IsAllDestroyableCleared() && Neon::IsClientOrStandalone(this))
            UpdateWidget_CheckBreakdown();
    }

    private void End_CheckBreakdown()
    {
        if(Neon::IsDedicatedServerOrStandalone(this))
            UGameplayMessageSubsystem::Get().UnregisterListener(OnKillSceneDestroyable_LH);

        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            DeactiveDevice(true, false, false);
    }

    /** 任务可破坏物体被破坏 */
    UFUNCTION()
    void OnKillSceneDestroyable_Server(FGameplayTag GameTag, FTaskMessageStruct TaskInfo)
    {
        //判断是不是任务对应的可破坏物
        if(NormalCheck("OnKillSceneDestroyable_Server") && WeatherDACfg.DestroyableActorID == TaskInfo.ItemActorId)
        {
            //标记被清除
            int32 DestroyIndex = TaskInfo.IntParams.IsValidIndex(0) ? TaskInfo.IntParams[0] : 0;
            if(HasDestroyFlags.Contains(DestroyIndex))
                HasDestroyFlags[DestroyIndex] = false;
            else
                HasDestroyFlags.Add(DestroyIndex, false);

            //
            if(bSubmited_Server)
            {
                //检测是否全部销毁
                CheckEnd_Server_CheckBreakdown();

                FTaskMessageStruct TaskMsgParamData;
                TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
                TaskMsgParamData.ItemActorId = WeatherDACfg.DestroyableActorID;
                //ZYY TODO: 换被破坏事件Tag
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_KillSceneDestroyable, TaskMsgParamData);
            }
        }
    }

    /** 上报当前已经被破坏的数量 */
    private void SubmitCurrentDestroyedCount_Server()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AWeatherInteractDevice_AS::SubmitCurrentDestroyedCount_Server NetMode:{NetMode}");
        
        FTaskMessageStruct TaskMsgParamData;
        TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
        TaskMsgParamData.ItemActorId = WeatherDACfg.DestroyableActorID;
        TaskMsgParamData.IntParams.Add(GetDestrotedCount()); 
        //ZYY TODO: 换提交Tag
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_SubmitFortressDestroyedCount, TaskMsgParamData);

        bSubmited_Server = true;
    }

    /** 检测是否清除完所有可破坏物 */
    private void CheckEnd_Server_CheckBreakdown()
    {
        int32 DestroyedCount = GetDestrotedCount();
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AWeatherInteractDevice_AS::CheckEnd_Server_Step5: DestroyedCount/TotalDestroyCount {DestroyedCount}/{WeatherDACfg.DestroyableNum} NetMode:{NetMode}");
        if(IsAllDestroyableCleared())    //清除完成
        {
            //通知所有客户端所有任务可破坏物完成
            FInteractDeviceData SendData;
            SendData.IntArr.Add(3);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
        }
    }

    /** 是否所有可破坏物都清除 */
    private bool IsAllDestroyableCleared()
    {
        return NormalCheck("CheckEnd_Server_CheckBreakdown") && GetDestrotedCount() >= WeatherDACfg.DestroyableNum;
    }

    /** 获取已被清除数量 */
    private int32 GetDestrotedCount()
    {
        int32 DestroyedCount = 0;  
        for(auto& Ele : HasDestroyFlags)
        {
            if(!Ele.GetValue())
                DestroyedCount++;
        }
        return DestroyedCount;
    }

    /** 已经破坏完所有破坏物 */
    private void AllDestroyableCleared_Client()
    {
        End_CheckBreakdown();    
    }

    /** 更新UI */
    private void UpdateWidget_CheckBreakdown()
    {
        if(!NormalCheck("UpdateWidget_CheckBreakdown") || Step != 4)
            return;

        FWW_ClearFaultData ClearFaultData;
        ClearFaultData.HasDestroyFlags = HasDestroyFlags;
        ClearFault.SetData(ClearFaultData);
    }

    UFUNCTION()
    void OnRep_HasDestroyFlags()
    {
        UpdateWidget_CheckBreakdown();
    }
//#endregion REGION 交互步骤

//#region REGION 交互步骤-非故障测试表演
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_PerformanceStep)
    private int32 PerformanceStep = 0;

    private void Start_CheckPerformance()
    {
        if(Neon::IsClientOrStandalone(this))
            UpdateWidget_CheckPerformance();
    }

    private void End_CheckPerformance()
    {
        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            DeactiveDevice(true, false, false);
    }

    private void SetPerformanceStep_Client(int32 NewStep)
    {
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(4);
            SendData.IntArr.Add(NewStep);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);      
        }
    }

    /** 设置天气武器状态 */
    private void TrySetWeatherWeapon(EWeatherWeaponState InState, FVector2D InAimingPosition = FVector2D(-1.f, -1.f))
    {
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(11);
            SendData.IntArr.Add(int32(InState));
            if(InAimingPosition.X >= 0 && InAimingPosition.Y >= 0)
            {
                SendData.FloatArr.Add(InAimingPosition.X);
                SendData.FloatArr.Add(InAimingPosition.Y);
            }
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);      
        }
    }

    /** 更新UI */
    private void UpdateWidget_CheckPerformance()
    {
        if(!NormalCheck("UpdateWidget_CheckPerformance"))
            return;

        if(PerformanceStep == 0)
        {
            //循环动画参数
            InteractWidgetAnimSequence::FWidgetPlayAnimParams LoopAnimParams;
            LoopAnimParams.StartAtTime = WeatherWeapons_Coding_Panel.GetAnimCurrentTimeBy(EWW_AnimType::Loop);
            LoopAnimParams.NumLoopsToPlay = 0;
            //进度条、测试动画参数
            float ProgressBarAimLength = WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar).GetEndTime();
            float TestAimLength = WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Test).GetEndTime();
            InteractWidgetAnimSequence::FWidgetPlayAnimParams ProgressBarAnimParams;
            InteractWidgetAnimSequence::FWidgetPlayAnimParams TestAnimParams;
            ProgressBarAnimParams.StartAtTime = WeatherWeapons_Coding_Panel.GetAnimCurrentTimeBy(EWW_AnimType::ProgressBar);
            ProgressBarAnimParams.PlaybackSpeed = ProgressBarAimLength / WeatherDACfg.ProgressBarAimTime_PreCheck;  //设置进度条动画播放速度
            TestAnimParams.PlaybackSpeed = (TestAimLength * ProgressBarAnimParams.PlaybackSpeed) / ProgressBarAimLength;    //设置测试动画播放速度

            InteractWidgetAnimSequence::FWidgetAnimPackage AnimPackage;
            AnimPackage.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar), ProgressBarAnimParams);
            AnimPackage.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Test), TestAnimParams);
            AnimPackage.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Loop), LoopAnimParams);
            
            WidgetAnimSequenceComp.ResetWidgetAnimSequence();
            WidgetAnimSequenceComp.Enqueue(AnimPackage);
            WidgetAnimSequenceComp.Enqueue(ProgressPrompt, ProgressPrompt.GetAnimationBy(EWW_AnimType::Out));
            WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnProgressOutFinishHandle");
            WidgetAnimSequenceComp.StartPlay();
        }
        else if(PerformanceStep == 1)
        {
            //显示检测标记 和 提示
            DetectionMark.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

            //标记出现
            InteractWidgetAnimSequence::FWidgetAnimPackage MarkItemStartAP;
            MarkItemStartAP.AddElem(DetectionMark.DetectionMark_UpLeft, DetectionMark.DetectionMark_UpLeft.GetAnimationBy(EWW_AnimType::Start));
            MarkItemStartAP.AddElem(DetectionMark.DetectionMark_DownLeft, DetectionMark.DetectionMark_DownLeft.GetAnimationBy(EWW_AnimType::Start));
            MarkItemStartAP.AddElem(DetectionMark.DetectionMark_UpRight, DetectionMark.DetectionMark_UpRight.GetAnimationBy(EWW_AnimType::Start));
            MarkItemStartAP.AddElem(DetectionMark.DetectionMark_DownRight, DetectionMark.DetectionMark_DownRight.GetAnimationBy(EWW_AnimType::Start));
            MarkItemStartAP.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::CodeCorrect));
            //标记消失
            InteractWidgetAnimSequence::FWidgetAnimPackage MarkItemOutAP;
            MarkItemOutAP.AddElem(DetectionMark.DetectionMark_UpLeft, DetectionMark.DetectionMark_UpLeft.GetAnimationBy(EWW_AnimType::Out));
            MarkItemOutAP.AddElem(DetectionMark.DetectionMark_DownLeft, DetectionMark.DetectionMark_DownLeft.GetAnimationBy(EWW_AnimType::Out));
            MarkItemOutAP.AddElem(DetectionMark.DetectionMark_UpRight, DetectionMark.DetectionMark_UpRight.GetAnimationBy(EWW_AnimType::Out));
            MarkItemOutAP.AddElem(DetectionMark.DetectionMark_DownRight, DetectionMark.DetectionMark_DownRight.GetAnimationBy(EWW_AnimType::Out));
            InteractWidgetAnimSequence::FWidgetPlayAnimParams CodeCorrectOutParams;
            CodeCorrectOutParams.PlayMode = EUMGSequencePlayMode::Reverse;
            MarkItemOutAP.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::CodeCorrect), CodeCorrectOutParams);
            //Tip出现
            InteractWidgetAnimSequence::FWidgetAnimPackage TipStartAP;
            TipStartAP.AddElem(MissionCom_Tips, MissionCom_Tips.GetAnimationBy(EMO_ProgressAnimType::Start));
            TipStartAP.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBarDim));
            //Tip消失
            InteractWidgetAnimSequence::FWidgetAnimPackage TipOutAP;
            TipOutAP.AddElem(MissionCom_Tips, MissionCom_Tips.GetAnimationBy(EMO_ProgressAnimType::Press));
            TipOutAP.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBarDimOut));

            WidgetAnimSequenceComp.ResetWidgetAnimSequence();
            WidgetAnimSequenceComp.Enqueue(MarkItemStartAP);
            WidgetAnimSequenceComp.Enqueue(TipStartAP);
            WidgetAnimSequenceComp.Enqueue(MarkItemOutAP);
            WidgetAnimSequenceComp.Enqueue(TipOutAP);
            WidgetAnimSequenceComp.OnWidgetAnimEvent.AddUFunction(this, n"OnWidgetAnimEventHandle_CheckPerformance");
            WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnMissionComTipsOutFinishHandle_CheckPerformance");
            WidgetAnimSequenceComp.StartPlay();

            TrySetWeatherWeapon(EWeatherWeaponState::Start);
        }
        else if(PerformanceStep == 2)
        {
            MissionCom_Tips.SetVisibility(ESlateVisibility::Collapsed);
            DetectionMark.SetVisibility(ESlateVisibility::Collapsed);

            //演出结束表现
            WidgetAnimSequenceComp.ResetWidgetAnimSequence();
            WidgetAnimSequenceComp.Enqueue(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Dim));
            WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnCodingPanelDimFinishHandle");
            WidgetAnimSequenceComp.StartPlay();
        }
    }

    /** 读条走完 */
    UFUNCTION()
    private void OnProgressOutFinishHandle()
    {
        if(!NormalCheck("OnProgressOutFinishHandle"))
            return;
        ProgressPrompt.SetVisibility(ESlateVisibility::Collapsed);
        SetPerformanceStep_Client(1);
    }

    UFUNCTION()
    private void OnMissionComTipsOutFinishHandle_CheckPerformance()
    {
        SetPerformanceStep_Client(2);
    }

    UFUNCTION()
    private void OnWidgetAnimEventHandle_CheckPerformance(UUserWidget InWidget, UWidgetAnimation InAnim, InteractWidgetAnimSequence::FWidgetPlayAnimParams InParams)
    {
        if(!NormalCheck("OnWidgetAnimEventHandle_CheckPerformance"))
            return;
        if(InAnim == MissionCom_Tips.GetAnimationBy(EMO_ProgressAnimType::Start))
            MissionCom_Tips.SetTipsText(WeatherDACfg.CheckCompleteTipText_PreCheck);
        else if(InAnim == WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::CodeCorrect) && InParams.PlayMode == EUMGSequencePlayMode::Forward)
            WeatherWeapons_Coding_Panel.ChangeProgressBarState(EWW_ProgressBarState::Correct);
        else if(InAnim == WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBarDim))
            WeatherWeapons_Coding_Panel.ChangeProgressBarState(EWW_ProgressBarState::Normal);
    }

    UFUNCTION()
    private void OnCodingPanelDimFinishHandle()
    {
        End_CheckPerformance();
    }

    UFUNCTION()
    void OnRep_PerformanceStep()
    {
        UpdateWidget_CheckPerformance();
    }
//#endregion REGION 交互步骤

//#region REGION 交互步骤-插销检测
    private FGameplayMessageListenerHandle OnSocketChange_LH;

    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_Socket)
    private uint64 CurrentWeatherCode;
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_Socket)
    private bool bIsFirstUpdate_Socket = true;
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_Socket)
    private bool bHasError = false;
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_Socket)
    private bool bHasEmpty = true;
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_bKeyPress_Socket)
    private bool bKeyPress_Socket = false;

    private void Start_Socket()
    {
        OnSocketChange_LH = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Task_Weather_SocketStateChange, this, n"OnSocketChange_Server", FTaskMessageStruct());

        if(Neon::IsDedicatedServerOrStandalone(this))
            GenerateWeatherCodes_Server();

        if(Neon::IsClientOrStandalone(this))
            UpdateWidget_Socket();
    }

    private void End_Socket()
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(OnSocketChange_LH);
        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            DeactiveDevice(true, false, false);
    }

    private void Input_Pressed_Socket(FGameplayTag InputTag)
    {
        if(!bHasEmpty && !bHasError && WeatherDACfg.ConfirmBtnData.HasInputTag(InputTag) && !bKeyPress_Socket)
        {
            FWidgetAnimationDynamicEvent Delegate;
            Delegate.BindUFunction(this, n"OnConfirmBtnOutFinishHandle");
            MissionComConfirmBtn.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, Delegate);
            MissionComConfirmBtn.KeyPress(InputTag, true);
            bKeyPress_Socket = true;

            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            {
                FInteractDeviceData SendData;
                SendData.IntArr.Add(6);
                InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
            }
        }
    }

    /** 插销状态变动 */
    UFUNCTION()
    void OnSocketChange_Server(FGameplayTag GameTag, FTaskMessageStruct TaskInfo)
    {
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            CurrentWeatherCode = WeatherWeaponUtil::GetWeatherBySocketActors(SocketActors);
            OnRep_Socket();

            bHasError = false;
            bHasEmpty = false;
            TArray<bool> CheckRes = WeatherWeaponUtil::CheckResultByWeatherCode(ActiveWeatherCodes[0], CurrentWeatherCode);
            for(int32 i = 0; i < SocketActors.Num(); i++)
            {
                if(!CheckRes.IsValidIndex(i) || !SocketActors[i].IsValid())
                    continue;
                
                //不判断空插座
                if(SocketActors[i].Get().SocketData.State == EWeatherSocketState::Empty)
                {
                    bHasEmpty = true;
                    continue;
                }

                if(!CheckRes[i])
                    bHasError = true;
            }
        }
        
        if(Neon::IsClientOrStandalone(this))
            UpdateWidget_Socket();
    }

    /** 服务器上生成天气码 */
    private void GenerateWeatherCodes_Server()
    {
        // 生成指定数量天气码
        if(NormalCheck("Start_Socket") && Neon::IsDedicatedServerOrStandalone(this) && ActiveWeatherCodes.IsEmpty())
            ActiveWeatherCodes = WeatherWeaponUtil::GenerateUniqueWeatherCodes(f"AWeatherInteractDevice_AS::GenerateWeatherCodes_Server NetMode:{NetMode}", WeatherDACfg.WeatherCodeCount);
    }

    /** 天气码是否有效 */
    private bool IsValidWeatherCode(uint64 InCode)
    {
        return WeatherWeaponUtil::IsHasWeatherCode(ActiveWeatherCodes, InCode);
    }

    private void UpdateWidget_Socket()
    {
        if(!NormalCheck("UpdateWidget_Socket") || !Neon::IsClientOrStandalone(this))
            return;

        if(bIsFirstUpdate_Socket)
        {
            if(WeatherDACfg.TaskStartData.IsValidIndex(1) && ActiveWeatherCodes.IsValidIndex(0))
            {
                //显示标题文本 
                FMO_TaskStartData TaskStartData = FMO_TaskStartData();
                TaskStartData = WeatherDACfg.TaskStartData[1];
                TaskStartData.TotalNum = 0;
                FText TextKey = NeonL10N::GetCodeText(TaskStartData.DetailsTextKeyDesc.TextKey);
                FText WeatherCodeText = WeatherWeaponUtil::GetWeatherCodeText(ActiveWeatherCodes[0], WeatherDACfg.TypeToDescDic);
                TaskStartData.DetailsTextKeyDesc.TextKey = Text::Conv_TextToString(FText::Format(TextKey, WeatherCodeText));                
                MissionCom_WeatherWeapons_TaskStart.SetData(TaskStartData);
            }
            
            WidgetAnimSequenceComp.ResetWidgetAnimSequence();
            WidgetAnimSequenceComp.Enqueue(MissionCom_WeatherWeapons_TaskStart, MissionCom_WeatherWeapons_TaskStart.GetAnimationBy(EWW_AnimType::Start));
            WidgetAnimSequenceComp.Enqueue(MissionCom_WeatherWeapons_TaskStart, MissionCom_WeatherWeapons_TaskStart.GetAnimationBy(EWW_AnimType::Out));
            WidgetAnimSequenceComp.Enqueue(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::Undim));
            WidgetAnimSequenceComp.Enqueue(CodingSecond, CodingSecond.GetAnimationBy(EWW_AnimType::Start));
            WidgetAnimSequenceComp.OnWidgetAnimEvent.AddUFunction(this, n"OnFirstUpdateSocketAnimSequenceHandle");
            WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnCodingSecondStartFinishHandle");
            WidgetAnimSequenceComp.StartPlay();
        }
        else
        {
            SetCodingSecondData();

            if(bHasError)   //有插错插销
            {
                WeatherWeapons_Coding_Panel.ChangeProgressBarState(EWW_ProgressBarState::InCorrect);
                InteractWidgetAnimSequence::FWidgetAnimPackage AnimPackage;
                AnimPackage.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::CodeIncorrect));
                AnimPackage.AddElem(CodingSecond, CodingSecond.GetAnimationBy(EWW_AnimType::Incorrect));

                WidgetAnimSequenceComp.ResetWidgetAnimSequence();
                WidgetAnimSequenceComp.Enqueue(AnimPackage);
                WidgetAnimSequenceComp.Enqueue(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::CodeRestart));
                WidgetAnimSequenceComp.Enqueue(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBarDim));
                WidgetAnimSequenceComp.Enqueue(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBarDimOut));
                WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnSocketPinErrorSequenceFinishHandle");
                WidgetAnimSequenceComp.StartPlay();
            }
            else if(!bHasEmpty && !bHasError)   //所有插座都插上插销 & 插销都是对的 
            {
                WidgetAnimSequenceComp.ResetWidgetAnimSequence();
                WidgetAnimSequenceComp.Enqueue(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::CodeCorrect));
                WidgetAnimSequenceComp.Enqueue(MissionComConfirmBtn, MissionComConfirmBtn.GetAnimationBy(EMO_ProgressAnimType::Start));
                WidgetAnimSequenceComp.StartPlay();

                //显示输入
                MissionComConfirmBtn.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                FMO_ConfirmBtnData ConfirmBtnData = FMO_ConfirmBtnData();
                ConfirmBtnData = WeatherDACfg.ConfirmBtnData;
                MissionComConfirmBtn.SetData(ConfirmBtnData);
            }
        }
    }

    private void SetCodingSecondData(bool InCodingItemOnly = false)
    {
        FWW_CodingSecondData CodingSecondData;
        for(auto& SocketDevice : SocketActors)
        {
            if(SocketDevice.IsValid())
                CodingSecondData.SocketDatas.Add(SocketDevice.Get().SocketData);
            else
                CodingSecondData.SocketDatas.Add(FWeatherSocketData());
        }
        CodingSecondData.CurrentWeatherCode = CurrentWeatherCode;
        CodingSecondData.ActiveWeatherCodes = ActiveWeatherCodes;
        CodingSecondData.TypeToDescDic = WeatherDACfg.TypeToDescDic;
        CodingSecondData.bCodingItemOnly = InCodingItemOnly;
        CodingSecond.SetData(CodingSecondData);
    }

    UFUNCTION()
    private void OnCodingSecondStartFinishHandle()
    {
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(5);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
        }
    }

    UFUNCTION()
    private void OnFirstUpdateSocketAnimSequenceHandle(UUserWidget InWidget, UWidgetAnimation InAnim, InteractWidgetAnimSequence::FWidgetPlayAnimParams InParams)
    {
        if(InAnim == CodingSecond.GetAnimationBy(EWW_AnimType::Start))
            SetCodingSecondData(true);
    }

    UFUNCTION()
    private void OnConfirmBtnOutFinishHandle()
    {
        MissionComConfirmBtn.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);

        InteractWidgetAnimSequence::FWidgetAnimPackage AnimPackage;
        AnimPackage.AddElem(CodingSecond, CodingSecond.GetAnimationBy(EWW_AnimType::Out));
        AnimPackage.AddElem(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::WeaponOut));

        WidgetAnimSequenceComp.ResetWidgetAnimSequence();
        WidgetAnimSequenceComp.Enqueue(AnimPackage);
        WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnCodingPanelWeaponOutFinishHandle");
        WidgetAnimSequenceComp.StartPlay();
    }

    UFUNCTION()
    private void OnCodingPanelWeaponOutFinishHandle()
    {
        FWW_CodingPanelData CodingPanelData;
        CodingPanelData.bShowFrameBg = false;
        WeatherWeapons_Coding_Panel.SetData(CodingPanelData);

        CodingSecond.SetVisibility(ESlateVisibility::Collapsed);
        
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(9);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
        }
    }

    UFUNCTION()
    private void OnSocketPinErrorSequenceFinishHandle()
    {
        WeatherWeapons_Coding_Panel.ChangeProgressBarState(EWW_ProgressBarState::Normal);
    }

    UFUNCTION()
    void OnRep_Socket()
    {
        if(Neon::IsClientOrStandalone(this))
            UpdateWidget_Socket();
    }

    UFUNCTION()
    void OnRep_bKeyPress_Socket() {}
//#endregion REGION 交互步骤

//#region REGION 交互步骤-装填表演
    private void Start_Install()
    {
        if(Neon::IsClientOrStandalone(this))
            UpdateWidget_Install();
    }

    private void End_Install()
    {
        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            DeactiveDevice(true, false, false);
    }

    private void UpdateWidget_Install()
    {
        if(!NormalCheck("UpdateWidget_Install"))
            return;

        //进度条参数
        float ProgressBarAimLength = WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar).GetEndTime();
        InteractWidgetAnimSequence::FWidgetPlayAnimParams ProgressBarAnimParams;
        ProgressBarAnimParams.PlaybackSpeed = ProgressBarAimLength / WeatherDACfg.ProgressBarAimTime_Aim;  //设置进度条动画播放速度

        WidgetAnimSequenceComp.ResetWidgetAnimSequence();
        WidgetAnimSequenceComp.Enqueue(ProgressPrompt, ProgressPrompt.GetAnimationBy(EWW_AnimType::Start));
        WidgetAnimSequenceComp.Enqueue(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar), ProgressBarAnimParams);
        WidgetAnimSequenceComp.Enqueue(ProgressPrompt, ProgressPrompt.GetAnimationBy(EWW_AnimType::Out));
        WidgetAnimSequenceComp.Enqueue(MissionCom_Tips, MissionCom_Tips.GetAnimationBy(EMO_ProgressAnimType::Start));
        WidgetAnimSequenceComp.Enqueue(MissionCom_Tips, MissionCom_Tips.GetAnimationBy(EMO_ProgressAnimType::Press));
        WidgetAnimSequenceComp.OnWidgetAnimEvent.AddUFunction(this, n"OnWidgetAnimEventHandle_Install");
        WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnMissionComTipsOutFinishHandle_Install");
        WidgetAnimSequenceComp.StartPlay();

        TrySetWeatherWeapon(EWeatherWeaponState::Loading);
    }

    UFUNCTION()
    void OnWidgetAnimEventHandle_Install(UUserWidget InWidget, UWidgetAnimation InAnim, InteractWidgetAnimSequence::FWidgetPlayAnimParams InParams)
    {
        if(InAnim == WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar))
        {
            FWW_CodingPanelData UIData;
            UIData.bShowProgressBar = true;
            WeatherWeapons_Coding_Panel.SetData(UIData);
        }
        else if(InAnim == ProgressPrompt.GetAnimationBy(EWW_AnimType::Start))
            ProgressPrompt.SetData(WeatherDACfg.PromptData_Install);
        if(InAnim == MissionCom_Tips.GetAnimationBy(EMO_ProgressAnimType::Start))
            MissionCom_Tips.SetTipsText(WeatherDACfg.CheckCompleteTipText_Install);
    }

    UFUNCTION()
    private void OnMissionComTipsOutFinishHandle_Install()
    {
        End_Install();
    }
//#endregion REGION 交互步骤

//#region REGION 交互步骤-天气武器瞄准
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_Aiming)
    private int32 AimingUpdateStep = 0;     //0:瞄准前 1:瞄准中 2:瞄准后 3:发射  
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_Aiming)
    private FGameplayTagContainer PressedTags_Aiming;
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_Aiming)
    private FVector2D CoordPosition = FVector2D::ZeroVector;    //瞄准点当前位置
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_Aiming)
    private FVector2D AimFinalPos = FVector2D(397.0, -279.0);   //正确位置
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_SelectCoordState)
    private EWW_SelectCoordinatesState SelectCoordState = EWW_SelectCoordinatesState::Normal;    //瞄准点当前状态

    private FGameplayMessageListenerHandle BulletExplodeLH;
    private FGameplayMessageListenerHandle BulletFireLH;

    private void Start_Aiming()
    {
        if(Neon::IsDedicatedServerOrStandalone(this))
            GenerateAimFinalPos_Server();
        if(Neon::IsClientOrStandalone(this))
        {
            UpdateWidget_Aiming();
            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
                System::SetTimer(this, "OnUpdateCoordHandle", 0.3, true);
        }
    }

    private void End_Aiming()
    {
        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            System::ClearTimer(this, "OnUpdateCoordHandle");
            DeactiveDevice(true);
        }
    }

    private void Input_Pressed_Aiming(FGameplayTag InputTag)
    {
        if(AimingUpdateStep == 2 && WeatherDACfg.ConfirmBtnData_Aim.IsValidIndex(1) && WeatherDACfg.ConfirmBtnData_Aim[1].HasInputTag(InputTag))
            TrySetAimingUpdateStep(3);
    }

    /** 交互玩家本地瞄准点位置更新回调 */
    UFUNCTION()
    private void OnUpdateCoordHandle()
    {
        if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FVector2D CoordPos = CoordinatePanel.GetCoordinatesPosition();
            FInteractDeviceData SendData;
            SendData.IntArr.Add(8);
            SendData.FloatArr.Add(CoordPos.X);
            SendData.FloatArr.Add(CoordPos.Y);  //同步最新给所有模拟端
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
        }
    }

    /** 生成瞄准点坐标 */
    private void GenerateAimFinalPos_Server()
    { 
        if(!NormalCheck("GenerateAimFinalPos_Server"))
            return;
        
        if(WeatherDACfg.bIsUseRandom_Aim)
        {
            FVector4f Range = WeatherDACfg.CoordRandomRange_Aim;
            FVector2D RandPos;
            bool bSuccess = false;
            for(int32 i = 0; i < 20; i++)
            {
                RandPos = FVector2D(
                    Math::RandRange(Range.X, Range.Y),
                    Math::RandRange(Range.Z, Range.W));
                if(RandPos.Distance(FVector2D::ZeroVector) < WeatherDACfg.MoveRidus_Aim)
                {
                    bSuccess = true;
                    break;
                }
            }
            
            if(bSuccess)
                AimFinalPos = RandPos;
        }
        else
        {
            AimFinalPos = WeatherDACfg.FinalCoord_Aim;
        }
    }

    private void UpdateWidget_Aiming()
    {
        if(Neon::IsDedicatedServerByObject(this) || !NormalCheck("UpdateWidget_Aiming"))
            return;

        UMissionCom_Position MissionComPosition = CoordinatePanel.WBP_MissionCom_Position;
        UWeatherWeapons_SelectCoordinates SelectCoordinates = CoordinatePanel.WBP_WeatherWeapons_SelectCoordinates;
        
        if(AimingUpdateStep == 0)   //瞄准前表现
        {
            FWW_CodingPanelData CodingPanelData;
            CodingPanelData.bShowFrameBg = false;
            WeatherWeapons_Coding_Panel.SetData(CodingPanelData);
            WeatherWeapons_Coding_Panel.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

            //更新瞄准点
            SelectCoordinates.SetState(SelectCoordState);
            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            {
                //初始化瞄准点状态改变回调
                SelectCoordinates.OnSelectCoordinatesStateChangeEvent.Clear();
                SelectCoordinates.OnSelectCoordinatesStateChangeEvent.AddUFunction(this, n"OnSelectCoordinatesCorrectHandle_Aiming");
            }

            //更新标题文本
            if(WeatherDACfg.TaskStartData.IsValidIndex(2))
            {
                FMO_TaskStartData TaskStartData = FMO_TaskStartData();
                TaskStartData = WeatherDACfg.TaskStartData[2];
                TaskStartData.CurrentNum = 0;
                TaskStartData.TotalNum = 1;
                MissionCom_WeatherWeapons_TaskStart.SetData(TaskStartData);
            }

            //更新左上角信息
            FMO_PositionData PositionData = FMO_PositionData();
            PositionData = WeatherDACfg.PositionData_Aim;
            PositionData.CurProgressNum = 0;
            PositionData.TotalProgressNum = 1;
            MissionComPosition.SetData(PositionData);
            MissionComPosition.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

            //更新右下角按钮
            if(WeatherDACfg.ConfirmBtnData_Aim.IsValidIndex(0))
                MissionComConfirmBtn.SetData(WeatherDACfg.ConfirmBtnData_Aim[0]);
            
            WidgetAnimSequenceComp.ResetWidgetAnimSequence();
            WidgetAnimSequenceComp.Enqueue(MissionCom_WeatherWeapons_TaskStart, MissionCom_WeatherWeapons_TaskStart.GetAnimationBy(EWW_AnimType::Start));
            WidgetAnimSequenceComp.Enqueue(MissionCom_WeatherWeapons_TaskStart, MissionCom_WeatherWeapons_TaskStart.GetAnimationBy(EWW_AnimType::Out));
            WidgetAnimSequenceComp.Enqueue(CoordinatePanel, CoordinatePanel.GetAnimationBy(EWW_AnimType::Start));
            WidgetAnimSequenceComp.Enqueue(MissionComPosition, MissionComPosition.GetAnimationBy(EMO_ProgressAnimType::Start));
            WidgetAnimSequenceComp.Enqueue(MissionComConfirmBtn, MissionComConfirmBtn.GetAnimationBy(EMO_ProgressAnimType::Start));
            WidgetAnimSequenceComp.Enqueue(SelectCoordinates, SelectCoordinates.GetAnimationBy(EWW_AnimType::Start));
            WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnPreAimingAnimSequenceFinishHandle_Aiming");
            WidgetAnimSequenceComp.StartPlay();
        }
        else if(AimingUpdateStep == 1) //瞄准中
        {
            FWW_CoordinatePanelData UIData;
            UIData.bIsActive = true;
            UIData.PressedTags = PressedTags_Aiming;
            UIData.bIsUpdateCoordPos = !InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld());
            UIData.NewCoorPos = CoordPosition;
            UIData.FinalPos = AimFinalPos;
            UIData.MoveRidus = WeatherDACfg.MoveRidus_Aim;
            CoordinatePanel.SetData(UIData);
        }
        else if(AimingUpdateStep == 2)  //瞄准后表现
        {
            //更新瞄准面板信息
            FWW_CoordinatePanelData UIData;
            UIData.bIsActive = false;
            CoordinatePanel.SetData(UIData);

            //更新右下角信息
            if(WeatherDACfg.ConfirmBtnData_Aim.IsValidIndex(1))
                MissionComConfirmBtn.SetData(WeatherDACfg.ConfirmBtnData_Aim[1]);
        }
        else if(AimingUpdateStep == 3)  //发射确认后
        {
            InteractWidgetAnimSequence::FWidgetAnimPackage AnimPackage;
            AnimPackage.AddElem(MissionComPosition, MissionComPosition.GetAnimationBy(EMO_ProgressAnimType::Out));
            AnimPackage.AddElem(MissionComConfirmBtn, MissionComConfirmBtn.GetAnimationBy(EMO_ProgressAnimType::Out));

            WidgetAnimSequenceComp.ResetWidgetAnimSequence();
            WidgetAnimSequenceComp.Enqueue(AnimPackage);
            WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnConfirmSequenceFinishHandle_Aiming");
            WidgetAnimSequenceComp.StartPlay();
        }
        else if(AimingUpdateStep == 4)  //发射表演
        {
            //更新左上角信息
            FMO_PositionData PositionData = FMO_PositionData();
            PositionData = WeatherDACfg.PositionData_Aim;
            PositionData.CurProgressNum = 1;
            PositionData.TotalProgressNum = 1;
            MissionComPosition.SetData(PositionData);
            //进度条参数
            float ProgressBarAimLength = WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar).GetEndTime();
            InteractWidgetAnimSequence::FWidgetPlayAnimParams ProgressBarAnimParams;
            ProgressBarAnimParams.PlaybackSpeed = ProgressBarAimLength / WeatherDACfg.ProgressBarAimTime_Install;  //设置进度条动画播放速度

            WidgetAnimSequenceComp.ResetWidgetAnimSequence();
            WidgetAnimSequenceComp.Enqueue(ProgressPrompt, ProgressPrompt.GetAnimationBy(EWW_AnimType::Start));
            WidgetAnimSequenceComp.Enqueue(WeatherWeapons_Coding_Panel, WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar), ProgressBarAnimParams);
            WidgetAnimSequenceComp.Enqueue(ProgressPrompt, ProgressPrompt.GetAnimationBy(EWW_AnimType::Out));
            WidgetAnimSequenceComp.Enqueue(MissionCom_Tips, MissionCom_Tips.GetAnimationBy(EMO_ProgressAnimType::Start));
            WidgetAnimSequenceComp.OnWidgetAnimEvent.AddUFunction(this, n"OnWidgetAnimEventHandleForFire_Aiming");
            WidgetAnimSequenceComp.OnWidgetAnimSequenceFinishEvent.AddUFunction(this, n"OnFireAnimSequenceFinishHandle_Aiming");
            WidgetAnimSequenceComp.StartPlay();
        }
    }

    UFUNCTION()
    void OnWidgetAnimEventHandleForFire_Aiming(UUserWidget InWidget, UWidgetAnimation InAnim, InteractWidgetAnimSequence::FWidgetPlayAnimParams InParams)
    {
        if(!NormalCheck("OnWidgetAnimEventHandleForFire_Aiming"))
            return;

        if(InAnim == WeatherWeapons_Coding_Panel.GetAnimationBy(EWW_AnimType::ProgressBar))
        {
            FWW_CodingPanelData CodingPanelData;
            CodingPanelData.bShowFrameBg = false;
            CodingPanelData.bShowProgressBar = true;
            WeatherWeapons_Coding_Panel.SetData(CodingPanelData);
            CoordinatePanel.SetFrameCoordinateVisibility(ESlateVisibility::Collapsed);  //隐藏云图
            WeatherWeapons_Coding_Panel.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            TrySetWeatherWeapon(EWeatherWeaponState::Aimimg, CoordinatePanel.GetCoordinatesPositionNormalization());

            if(Neon::IsClientOrStandalone(this) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
                System::SetTimer(this, "OnStartFireHandle_Client", WeatherDACfg.FireDelayTime_Aim, false);
        }
        else if(InAnim == ProgressPrompt.GetAnimationBy(EWW_AnimType::Start))
            ProgressPrompt.SetData(WeatherDACfg.PromptData_Aim);
        else if(InAnim == MissionCom_Tips.GetAnimationBy(EMO_ProgressAnimType::Start))
            MissionCom_Tips.SetTipsText(WeatherDACfg.CheckCompleteTipText_Aim);
    }

    UFUNCTION()
    private void OnStartFireHandle_Client()
    {
        if(!NormalCheck("OnStartFireHandle_Client") && !InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            return;
        
        //通知其他端开火
        FInteractDeviceData SendData;
        SendData.IntArr.Add(14);
        SendData.IntArr.Add(int32(CurrentWeatherCode >> 32));
        SendData.IntArr.Add(int32(CurrentWeatherCode));
        InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Multicast);

        //本地先跑
        FWeatherWeaponContext Context(this);
        WeatherWeapon.StartFire(Context);
    }

    UFUNCTION()
    private void OnPreAimingAnimSequenceFinishHandle_Aiming()
    {   
        InteractWidgetAnimSequence::FWidgetPlayAnimParams Params;
        Params.AnimType = EWW_AnimType::Loop;
        Params.NumLoopsToPlay = 0;
        CoordinatePanel.PlayAnimBy(Params);

        TrySetAimingUpdateStep(1);
    }

    UFUNCTION()
    private void OnConfirmSequenceFinishHandle_Aiming()
    {
        TrySetAimingUpdateStep(4);
    }

    UFUNCTION()
    private void OnFireAnimSequenceFinishHandle_Aiming()
    {
        End_Aiming();
    }

    /** 瞄准点状态改变回调 */
    UFUNCTION()
    private void OnSelectCoordinatesCorrectHandle_Aiming(EWW_SelectCoordinatesState NewState)
    {
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(10);
            SendData.IntArr.Add(int32(NewState));
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
        }
    }

    void TrySetAimingUpdateStep(int32 InStep)
    {
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(7);
            SendData.IntArr.Add(InStep);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
        }
    }

    UFUNCTION()
    void OnRep_Aiming() 
    {
        if(Neon::IsClientOrStandalone(this) && Step == 8)
            UpdateWidget_Aiming();
    }

    UFUNCTION()
    void OnRep_SelectCoordState() 
    {
        if(Neon::IsClientOrStandalone(this) 
        && SelectCoordState == EWW_SelectCoordinatesState::Correct
        && Step == 8)
        {
            UWeatherWeapons_SelectCoordinates SelectCoordinates = CoordinatePanel.WBP_WeatherWeapons_SelectCoordinates;
            UMissionCom_Position MissionComPosition = CoordinatePanel.WBP_MissionCom_Position;
            SelectCoordinates.SetState(SelectCoordState);
            TrySetAimingUpdateStep(2);
        }
    }
//#endregion REGION 交互步骤
}