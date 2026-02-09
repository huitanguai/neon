struct FIndexGroup
{
    TWeakObjectPtr<ACannonCable> CannonCable = nullptr;
    TWeakObjectPtr<ACannonPedestal> CannonPedestal = nullptr;
}

UCLASS()
class AFortressInteractDevice_AS : AInteractStepDeviceBase_AS
{
//#region REGION Var
    private UStaticMeshComponent Widget_back = nullptr;
    private UMissionCom_ConfirmBtn ConfirmBtnWidget = nullptr;
    private UMissionCom_Position PositionWidget = nullptr;
    private UMissionCom_Loading LoadingWidget = nullptr;
    private UMissionCom_Countdown CountDownWidget = nullptr;
    private UFortressInteractDeviceConfig FortDACfg = nullptr;
    UPROPERTY(DefaultComponent, Attach = SceneRoot)
    UNiagaraComponent NS_Cannon_UIComnponent;
    private TArray<UNiagaraComponent> StartNSArr;
    private TArray<UNiagaraComponent> LoadingNSArr;
    private UNiagaraComponent TurretBarrelNS;
    private UNiagaraComponent TurretNS;
    private UNiagaraComponent TurretDoorNS;

    private TMap<int32, FIndexGroup> IndexToGroupDic;   //索引 到 电缆/底座/特效参数名 映射
    private TMap<int32, int32> IndexToStateDic;    //索引 到 当前状态 映射 （1:正常 2:缺弹药 3.断电缆）

    private ANeonAITurretBase HugeTurret = nullptr;
    private AHugeTurretDoor HugeTurretDoor = nullptr;

    private int32 StartNsStep = 0;
    private int32 LoadingNsStep = 0;

    private const int32 NormalState = 1;
    private const int32 LackOfAmmoState = 2;
    private const int32 BrokenCableState = 3;

    private const int32 TotalSmallPatteyCount = 5;

    private UWidgetComponent ConfirmBtnWidgetCP;
    private UWidgetComponent PositionWidgetCP;

    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_DestroyedCount)
    int32 DestroyedCount = 0;
//#endregion REGION Var

//#region REGION Other
    AFortressInteractDevice_AS()
    {
    }

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
        Super::ConstructionScript();
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {   
        FindWidgetAndNiagara();

        Super::BeginPlay();

        System::SetTimer(this, "UpdateWidgetBlock", 0.5f, true);
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        Super::EndPlay(EndPlayReason);
        ConfirmBtnWidgetCP.SetDrawSize(FVector2D(0,0));
        PositionWidgetCP.SetDrawSize(FVector2D(0,0));
    }

    UFUNCTION()
    void UpdateWidgetBlock()
    {
        if(IsValid(Widget_back))
        {
            Widget_back.SetVisibility(IsInInteract() && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()));
        }
    }

    private void FindWidgetAndNiagara()
    {
        UWidgetComponent WidgetComp = GetComponent(UWidgetComponent, n"Widget");
        WidgetComp = GetComponent(UWidgetComponent, n"ConfirmBtnWidget");
        ConfirmBtnWidgetCP = WidgetComp;
        if(IsValid(WidgetComp))
            ConfirmBtnWidget = Cast<UMissionCom_ConfirmBtn>(WidgetComp.GetWidget());

        WidgetComp = GetComponent(UWidgetComponent, n"PositionWidget");
        PositionWidgetCP = WidgetComp;
        if(IsValid(WidgetComp))
            PositionWidget = Cast<UMissionCom_Position>(WidgetComp.GetWidget());
            

        UWidgetComponent LoadingWidgetComp = GetComponent(UWidgetComponent, n"LoadingWidget");
        LoadingWidget = Cast<UMissionCom_Loading>(LoadingWidgetComp.GetWidget());
        
        UWidgetComponent Widget1Comp = GetComponent(UWidgetComponent, n"Widget1");
        if(IsValid(Widget1Comp))
            CountDownWidget = Cast<UMissionCom_Countdown>(Widget1Comp.GetWidget());

        Widget_back = GetComponent(UStaticMeshComponent, n"Widget_back");

        StartNSArr.Add(GetComponent(UNiagaraComponent, n"StartNiagara1"));
        StartNSArr.Add(GetComponent(UNiagaraComponent, n"StartNiagara2"));
        StartNSArr.Add(GetComponent(UNiagaraComponent, n"StartNiagara3"));
        StartNSArr.Add(GetComponent(UNiagaraComponent, n"StartNiagara4"));
        LoadingNSArr.Add(GetComponent(UNiagaraComponent, n"LoadingNiagara1"));
        LoadingNSArr.Add(GetComponent(UNiagaraComponent, n"LoadingNiagara2"));
        LoadingNSArr.Add(GetComponent(UNiagaraComponent, n"LoadingNiagara3"));
        LoadingNSArr.Add(GetComponent(UNiagaraComponent, n"LoadingNiagara4"));

        TurretBarrelNS = GetComponent(UNiagaraComponent, n"Niagara2");
        TurretNS = GetComponent(UNiagaraComponent, n"Niagara1");
        TurretDoorNS = GetComponent(UNiagaraComponent, n"BigDoor");
    }

    private void ResetWidgetAndNiagara()
    {
        if(Neon::IsDedicatedServerByObject(this))
            return;

        SetUIVisible(ESlateVisibility::Collapsed);

        CountDownWidget.SetVisibility(ESlateVisibility::Collapsed);
        LoadingWidget.SetVisibility(ESlateVisibility::Collapsed);
        NS_Cannon_UIComnponent.SetVisibility(false);
        
        //TurretDoorNS.SetNiagaraVariableLinearColor("Color", FortDACfg.BrokenColor);
        TurretDoorNS.SetNiagaraVariableFloat("Door_Animation", 0);
        TurretDoorNS.SetPaused(true);
        TurretDoorNS.SetVisibility(false);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[TurretDoorNS] AFortressInteractDevice_AS::ResetWidgetAndNiagara Set TurretDoorNS Visible(false) Paused(true) Door_Animation(0) NetMode:{NetMode}");
    
        TurretNS.SetNiagaraVariableFloat("Gun_Anim", 0);
        TurretNS.SetVisibility(false);

        TurretBarrelNS.SetNiagaraVariableLinearColor("Color", FortDACfg.BrokenColor);
        TurretBarrelNS.SetNiagaraVariableFloat("Gun_Growth", 0);
        TurretBarrelNS.SetVisibility(false);

        for(UNiagaraComponent NS : StartNSArr)
        {
            NS.SetVisibility(false);
        }
        for(UNiagaraComponent NS : LoadingNSArr)
        {
            NS.SetVisibility(false);
        }   
    }

    /** 开始播放启动特效序列 */
    void StartPlayStart()
    {
        StartNsStep = 0;
        HideAllStartNS();
        PlayStartNS();
    }
    
    /** 启动特效步进 */
    UFUNCTION()
    private void PlayStartNS()
    {
        if(!NormalCheck("PlayStartNS"))
            return;

        int32 StartNSArrLen = StartNSArr.Num();
        int32 StartNSTimeLen = FortDACfg.StartNSTime.Num();
        if(StartNsStep < StartNSArrLen && StartNsStep < StartNSTimeLen)
        {
            //隐藏上一个特效
            if(StartNsStep > 0 && StartNsStep - 1 < StartNSArrLen && StartNsStep - 1 < StartNSTimeLen)  
                StartNSArr[StartNsStep].SetVisibility(false);

            //激活当前特效
            StartNSArr[StartNsStep].SetVisibility(true);
            StartNSArr[StartNsStep].Activate(true);

            //下一个计时
            System::SetTimer(this, "PlayStartNS", FortDACfg.StartNSTime[StartNsStep], false);

            //标记累加
            StartNsStep++;
        }
        else
        {
            //标志超出，结束
            FinishStartNS();
        }
    }

    /** 隐藏启动特效序列 */
    private void FinishStartNS()
    {
        int32 Len = StartNSArr.Num();
        for(int32 i = 0; i < Len; i++)
        {
            if(StartNSArr.IsValidIndex(i))
            {
                if(i != 2)
                    StartNSArr[i].SetVisibility(false);
                else
                {
                    StartNSArr[i].SetDesiredAge(1.1f);
                    StartNSArr[i].SetPaused(true);
                } 
            }
                
        }

        SetUIVisible(ESlateVisibility::Visible);

        OnStartNSFinish_Step1();
    }

    /** 隐藏开始特效序列 */
    private void HideAllStartNS()
    {
        int32 Len = StartNSArr.Num();
        for(int32 i = 0; i < Len; i++)
        {
            if(StartNSArr.IsValidIndex(i))
                StartNSArr[i].SetVisibility(false);
        }
    }

    /** 开始播放加载特效序列 */
    private void StartPlayLoading()
    {
        LoadingNsStep = 1;
        PlayLoadingNS();
    }

    /** 加载特效步进 */
    UFUNCTION()
    private void PlayLoadingNS()
    {
        if(!NormalCheck("PlayLoadingNS"))
            return;
        
        int32 LoadingNSArrLen = LoadingNSArr.Num();
        int32 LoadingNSTimeLen = FortDACfg.LoadingNSTime.Num();
        if(LoadingNsStep < LoadingNSArrLen && LoadingNsStep < LoadingNSTimeLen)
        {
            //激活当前特效
            LoadingNSArr[LoadingNsStep].SetVisibility(true);
            LoadingNSArr[LoadingNsStep].Activate(true);

            //下一个计时
            System::SetTimer(this, "PlayLoadingNS", FortDACfg.LoadingNSTime[LoadingNsStep], false);

            //标记累加
            LoadingNsStep++;
        }
        else
        {
            //标志超出，结束
            FinishLoadingNS();
        }
    }
    
    /** 加载特效序列结束播放 */
    private void FinishLoadingNS()
    {
        
    }

    /** 隐藏加载特效序列的2~4号特效 */
    private void HideLoadingNSPartal()
    {
        //隐藏特效2~4
        int32 Len = LoadingNSArr.Num();
        for(int32 i = 1; i < Len; i++)
        {
            if(LoadingNSArr.IsValidIndex(i))
                LoadingNSArr[i].SetVisibility(false);
        }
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
            Error(f"AFortressInteractDevice_AS::OnDataAssetCfgLoaded: LoadedObject is null NetMode:{NetMode}");
            return;
        }
        FortDACfg = Cast<UFortressInteractDeviceConfig>(LoadedObject);
        
        StartByStep();
    }

    void OnDataAssetCfgLoadedForInit(UObject LoadedObject) override
    {
        Super::OnDataAssetCfgLoadedForInit(LoadedObject);
        if(!IsValid(LoadedObject))
        {
            Error(f"AFortressInteractDevice_AS::OnDataAssetCfgLoadedForInit: LoadedObject is null NetMode:{NetMode}");
            return;
        }
        FortDACfg = Cast<UFortressInteractDeviceConfig>(LoadedObject);

        //获取所有需要的炮
        InitTurret();

        NetMode = GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer || NetMode == ENetMode::NM_Standalone)
        {
            SpawnDestroyActor_Step5();
            //服务器监听可破坏物破坏事件
            OnKillSceneDestroyable_LH = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Task_KillFortressDestroyable, this, n"OnKillSceneDestroyable_Server", FTaskMessageStruct());
        }
        
        ResetWidgetAndNiagara();
    }

    /** 初始化所有底座和电缆对象 */
    private void InitIndexToGroupDic()
    {
        if(!NormalCheck("InitIndexToGroupDic"))
            return;

        IndexToGroupDic.Empty();
        TArray<AActor> PedestalList = TaskUtil_ST::GetNearLocationActorList(GetActorLocation(), FortDACfg.CannonPedestalActorID, FortDACfg.SearchDistance);
        for(AActor Actor : PedestalList)
        {
            ACannonPedestal CannonPedestal = Cast<ACannonPedestal>(Actor);
            if(IsValid(CannonPedestal))
            {
                int32 Index = CannonPedestal.Index;
                if(!IndexToGroupDic.Contains(Index))
                {
                    FIndexGroup NewGroup = FIndexGroup();
                    NewGroup.CannonPedestal = CannonPedestal;
                    IndexToGroupDic.Add(Index, NewGroup);
                }
                else
                {
                    IndexToGroupDic[Index].CannonPedestal = CannonPedestal;
                }
            }
            else
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "AFortressInteractDevice_AS::InitIndexToGroupDic: CannonPedestal is invalid");
            }
        }

        TArray<AActor> CableList = TaskUtil_ST::GetNearLocationActorList(GetActorLocation(), FortDACfg.CannonCableActorID, FortDACfg.SearchDistance);
        for(AActor Actor : CableList)
        {
            ACannonCable CannonCable = Cast<ACannonCable>(Actor);
            if(IsValid(CannonCable))
            {
                int32 Index = CannonCable.Index;
                if(!IndexToGroupDic.Contains(Index))
                {
                    //走到这里说明对应的底座没找到，有问题
                    FIndexGroup NewGroup = FIndexGroup();
                    NewGroup.CannonCable = CannonCable;
                    IndexToGroupDic.Add(Index, NewGroup);
                }
                else
                {
                    IndexToGroupDic[Index].CannonCable = CannonCable;
                }
            }
            else
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "AFortressInteractDevice_AS::InitIndexToGroupDic: CannonCable is invalid");
            }
        }
    } 

    /** 初始化炮 */
    private void InitTurret()
    {
        if(!NormalCheck("InitTurret"))
            return;

        TArray<AActor> Turrets;
        Gameplay::GetAllActorsOfClass(ANeonAITurretBase, Turrets);
        for(AActor& Tmp : Turrets)
        {
            ANeonAITurretBase Turret = Cast<ANeonAITurretBase>(Tmp);
            if(IsValid(Turret))
            {
                int32 TurretID = Turret.GetTurretID();
                if(TurretID == FortDACfg.HugeTurretID)
                {
                    HugeTurret = Turret;
                }
                else if(TurretID == FortDACfg.SmallTurretID)
                {
                }
            }
        }

        //巨炮一开始不能打
        if(NetMode == ENetMode::NM_DedicatedServer && IsValid(HugeTurret))
        {
            HugeTurret.SetCanFire(false);
        }

        TArray<AActor> Door;
        Gameplay::GetAllActorsOfClass(AHugeTurretDoor, Door);
        for(AActor& Tmp : Door)
        {
            AHugeTurretDoor TDoor = Cast<AHugeTurretDoor>(Tmp);
            if(IsValid(TDoor) && TDoor.ActorId == FortDACfg.HugeTurretDoorActorID)
            {
                HugeTurretDoor = TDoor;
            }
        }
        
        // TArray<AActor> DoorList = TaskUtil_ST::GetNearLocationActorList(GetActorLocation(), FortDACfg.HugeTurretDoorActorID, FortDACfg.SearchDistance);
        // HugeTurretDoor = DoorList.Num() > 0 ? Cast<AHugeTurretDoor>(DoorList[0]) : nullptr;
        // if(!IsValid(HugeTurretDoor))
        //     UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f" AFortressInteractDevice_AS::InitTurret: HugeTurretDoor is null NetMode:{NetMode}");
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        Super::OnStateChanged();
        
        ETaskItemState CurState = GetTaskItemState();
        switch(CurState)
        {
            case ETaskItemState::State4:
            {
                if(NetMode == ENetMode::NM_DedicatedServer)
                    InitAllSmallPatteryState_Server();
                break;
            }
            case ETaskItemState::State12:
            {
                if(Neon::IsDedicatedServerOrStandalone(this))
                    SubmitCurrentDestroyedCount_Server();
                break;
            }
            default:
            break;
        }
    }

    /** 设置交互UI 数据/可见性 */
    private void SetUIData(FMO_ProgressData InUIData, ESlateVisibility InVisible = ESlateVisibility::Visible)
    {
        if(!IsValid(ConfirmBtnWidget) || !IsValid(PositionWidget))
            return;

        PositionWidget.SetProgressData(InUIData);
        ConfirmBtnWidget.SetProgressData(InUIData);
        SetUIVisible(InVisible);
    }

    private void SetUIVisible(ESlateVisibility InVisible)
    {
        if(!IsValid(ConfirmBtnWidget) || !IsValid(PositionWidget))
            return;

        ConfirmBtnWidget.SetVisibility(InVisible);
        PositionWidget.SetVisibility(InVisible);
    }
//#endregion REGION Other

//#region REGION Input
    private void Input_Pressed_AllClient(FGameplayTag InputTag) override
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"FortressInteractDevice_AS::Input_Pressed_AllClient NetMode:{NetMode} InputTag:{InputTag} Step:{Step}");
        if(NetMode != ENetMode::NM_Client)
            return;

        if(Step == 1)
            Input_Step1_Pressed(InputTag);
        else if(Step == 3)
            Input_Step3_Pressed(InputTag);
        else if(Step == 4)
            Input_Step4_Pressed(InputTag);
        else if(Step == 7)
            Input_Step7_Pressed(InputTag);
    }

    private void Input_Released_AllClient(FGameplayTag InputTag) override
    {
        if(NetMode != ENetMode::NM_Client)
            return;
    }
//#endregion REGION Input

//#region REGION Check
    /** 常规检查 */
    private bool NormalCheck(FString FuncName) override
    {
        if(!Super::NormalCheck(FuncName))
            return false;

        if(!IsValid(FortDACfg))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AFortressInteractDevice_AS::NormalCheck: FortDACfg is null NetMode:{NetMode}");
            return false;
        }

        if(NetMode == ENetMode::NM_Client && !IsValid(ConfirmBtnWidget))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AFortressInteractDevice_AS::NormalCheck: ConfirmBtnWidget is null NetMode:{NetMode}");
            return false;
        }

        if(NetMode == ENetMode::NM_Client && !IsValid(PositionWidget))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AFortressInteractDevice_AS::NormalCheck: PositionWidget is null NetMode:{NetMode}");
            return false;
        }

        if(NetMode == ENetMode::NM_Client && !IsValid(LoadingWidget))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AFortressInteractDevice_AS::NormalCheck: LoadingWidget is null NetMode:{NetMode}");
            return false;
        }

        if(NetMode == ENetMode::NM_Client && !IsValid(CountDownWidget))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AFortressInteractDevice_AS::NormalCheck: CountDownWidget is null NetMode:{NetMode}");
            return false;
        }

        return true;
    }

    /** 检测一组底座和电缆对象是否有效 */
    private bool CheckIndexGroup(FString FuncName, const int32& Index, const FIndexGroup& IndexGroup)
    {
        if(!IndexGroup.CannonPedestal.IsValid() || !IndexGroup.CannonCable.IsValid())
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AFortressInteractDevice_AS::CheckIndexGroup: Index{Index} IndexGroup is invalid NetMode:{NetMode}");
            return false;
        }

        return true;
    }
//#endregion REGION Check

//#region REGION Step
    private void StartByStep() override
    {
        ConfirmBtnWidgetCP.SetDrawSize(FortDACfg.ConfirmBtnWidgetSize);
        PositionWidgetCP.SetDrawSize(FortDACfg.PositionWidgetSize);
        if(Step == 1)
            Start_Step1();
        else if(Step == 2)
            Start_Step2();
        else if(Step == 3)
            Start_Step3();
        else if(Step == 4)
            Start_Step4();
        else if(Step == 5)
            Start_Step5();
        else if(Step == 6)
            Start_Step6(); 
        else if(Step == 7)
            Start_Step7();
        else
        {
            //所有操作完后退出
            // if(NetMode == ENetMode::NM_Client && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            //     InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
        }
    }
//#endregion REGION Step

//#region REGION Interact
    /** 根据当前的交互步骤更新一次UI和特效的表现 */
    private void UpdateWidgetAndNS_Client()
    {
        if(!Neon::IsClientOrStandalone(this))  //仅客户端更新
        {
            return;
        }

        if(Step == 1)
            UpdateWidget_Step1();
        else if(Step == 2)
            UpdateWidget_Step2();
        else if(Step == 3)
            UpdateWidget_Step3();
        else if(Step == 4)
            UpdateWidget_Step4();
        else if(Step == 5 || Step == 6)
            UpdateWidget_Step5();
        else if(Step == 7)
            UpdateWidget_Step7();

        UpdateNS_Step2();
    }
//#endregion REGION Interact 

//#region REGION Net
    void OnRep_Step() override
    {
        Super::OnRep_Step();
        
        FTaskMessageStruct MessageData;
        MessageData.IntParams.Add(Step);
        MessageData.ItemActorId = FortDACfg.DestroyableActorID;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Interact_Fortress_StepChange, MessageData);

        UpdateWidgetAndNS_Client();
    }

    UFUNCTION()
    void OnRep_IndexToStateDic()
    {
        UpdateWidgetAndNS_Client();
    }

    UFUNCTION()
    void OnRep_DestroyedCount()
    {
        UpdateWidgetAndNS_Client();
    }

    void OnRep_TaskActive() override
    {
        Super::OnRep_TaskActive();
        InteractDeviceUtil::SetBuoyActorUI(this, bTaskActive);
    }

    FGameplayMessageListenerHandle OnMonsterCirclePause_LH;
    FGameplayMessageListenerHandle OnMonsterCircleContinue_LH;
    void ReceiveData(FInteractDeviceData InData) override
    {
        Super::ReceiveData(InData);
        NetMode = GetWorld().GetNetMode();
        if(InData.IntArr[0] == 4) //4:所有祟障清除完成
        {
            if(NetMode == ENetMode::NM_Client) //仅客户端处理 
            {
                AllDestroyableCleared_Client();
            }
        }
        else if(InData.IntArr[0] == 5) //5:更新炮台状态
        {
            if(NetMode == ENetMode::NM_Client)
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, "---------------------------Client ReceiveData 更新炮台状态-------------------------");
                IndexToStateDic.Empty();
                for(int32 i = 1; i < InData.IntArr.Num(); i += 2)
                {
                    IndexToStateDic.Add(InData.IntArr[i], InData.IntArr[i + 1]);
                    UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"Client ReceiveData Index:{InData.IntArr[i]} State:{InData.IntArr[i + 1]}");
                }
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, "---------------------------Client ReceiveData 更新炮台状态-------------------------");
                OnRep_IndexToStateDic();
            }
        }
        else if(InData.IntArr[0] == 6)  //6:修改巨炮状态
        {
            //if(NetMode == ENetMode::NM_DedicatedServer) //仅服务器处理
            //{
                if(!IsValid(HugeTurret))
                {
                    UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f" AFortressInteractDevice_AS::ReceiveData: HugeTurret is null NetMode:{NetMode}");
                    return;
                }

                // 关闭/启动 巨炮
                HugeTurret.SetCanFire(InData.IntArr[1] == 0 ? false : true);
                HugeTurret.bIsActive = InData.IntArr[1] == 0 ? false : true;
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f" AFortressInteractDevice_AS::ReceiveData: Set HugeTurret.bIsActive:{HugeTurret.bIsActive} NetMode:{NetMode}");
            //}
        }
        else if(InData.IntArr[0] == 7)  //7:监听怪物圈
        {
            if(NetMode == ENetMode::NM_DedicatedServer) //仅服务器处理
            {
                if(InData.IntArr[1] == 1)
                {
                    UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f" AFortressInteractDevice_AS::ReceiveData: RegisterMonsterCircleEvent NetMode:{NetMode}");
                    OnMonsterCirclePause_LH = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_MonsterCircle_TimePause, this, n"OnMonsterCirclePause_Server_Step3", FTaskMessageStruct());
                    OnMonsterCircleContinue_LH = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_MonsterCircle_TimeSart, this, n"OnMonsterCircleContinue_Server_Step3", FTaskMessageStruct());
                
                    //更新是否开过门标志
                    bStartOpened = true;
                }
                else if(InData.IntArr[1] == 0)
                {
                    UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f" AFortressInteractDevice_AS::ReceiveData: UnRegisterMonsterCircleEvent NetMode:{NetMode}");
                    UGameplayMessageSubsystem::Get().UnregisterListener(OnMonsterCirclePause_LH);
                    UGameplayMessageSubsystem::Get().UnregisterListener(OnMonsterCircleContinue_LH);

                    //倒计时结束时更新动画状态
                    if(IsValid(HugeTurretDoor))
                    {
                        HugeTurretDoor.bIsInit = false;
                        HugeTurretDoor.bIsOpen = true;
                    }
                    else
                    {
                        UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f" AFortressInteractDevice_AS::ReceiveData: InData.IntArr[0]:{InData.IntArr[0]} HugeTurretDoor is null NetMode:{NetMode}");
                    }
                }
            }
        }
        else if(InData.IntArr[0] == 8)  //8:暂停恢复开门
        {
            if(NetMode == ENetMode::NM_Client) //仅客户端处理
            {
                SetCountDownPause_Client_Step3(InData.IntArr[1] == 0 ? true : false);
            }
        }
        else if(InData.IntArr[0] == 9)  //9:加载结束
        {
            End_Step1();
        }
        else if(InData.IntArr[0] == 10)  //10:舱门关闭结束
        {
            if(NetMode == ENetMode::NM_DedicatedServer) //仅服务器处理
            {
                //舱门关闭结束时更新动画状态
                if(IsValid(HugeTurretDoor))
                {
                    HugeTurretDoor.bIsInit = false;
                    HugeTurretDoor.bIsOpen = false;
                }
                else
                {
                    UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f" AFortressInteractDevice_AS::ReceiveData: InData.IntArr[0]:{InData.IntArr[0]} HugeTurretDoor is null NetMode:{NetMode}");
                }
            }
        }
        else if(InData.IntArr[0] == 11)  //11:开始开舱门
        {
            if(Neon::IsClientOrStandalone(this))
            {
                StartOpenDoor();
            }
        }
        else if(InData.IntArr[0] == 12)  //11:开始升巨炮
        {
            if(InData.IntArr[1] == 0)   //11_0:客户端表现
            {
                if(Neon::IsClientOrStandalone(this))
                {
                    StartUpGun_Step4();
                }
            }
            else if(InData.IntArr[1] == 1)  //11_1:改变是否升起过标志
            {
                if(Neon::IsDedicatedServerOrStandalone(this))
                {
                    bUped = true;
                }
            }
        }
    }
//#endregion REGION Net

//#region REGION 交互步骤1
    private bool bStartFinish = false;
    private bool bStartNSFinish = false;
    private bool bLoading = false;
    private void Start_Step1()
    {
        if(NormalCheck("Start_Step1") && FortDACfg.UIData.IsValidIndex(0))
        {
            //开始播放启动特效序列
            bStartNSFinish = false;
            StartPlayStart();
        }
    }

    private void End_Step1()
    {
        ListerEventAndShowNS();
    }

    private void OnStartNSFinish_Step1()
    {
        UpdateWidget_Step1();

        bStartNSFinish = true;
        bStartFinish = false;
        bLoading = false;
        // 由于新交互界面动画还没K，直接执行回调先不等待
        // FWidgetAnimationDynamicEvent InDelegate;
        // InDelegate.BindUFunction(this, n"OnAnimStartFinish_Step1");
        // PositionWidget.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, InDelegate);
        PositionWidget.PlayAnimBy(EMO_ProgressAnimType::Start);
        OnAnimStartFinish_Step1();

        //UI显示的时候马上播第一个加载特效
        LoadingNSArr[0].SetVisibility(true);
        LoadingNSArr[0].Activate(true);
    }


    private void UpdateWidget_Step1()
    {
        if(NormalCheck("UpdateWidget_Step1") && FortDACfg.UIData.IsValidIndex(0))
        {
            FMO_ProgressData UIData = FMO_ProgressData();
            UIData = FortDACfg.UIData[0];
            UIData.CurProgressNum = 0;
            UIData.TotalProgressNum = 0;
            SetUIData(UIData);
        }
    }

    private void Input_Step1_Pressed(FGameplayTag InputTag)
    {
        if(NormalCheck("Input_Step1_Pressed") && FortDACfg.UIData.Num() > 1)
        {
            ConfirmBtnWidget.KeyPress(InputTag);
            if(FortDACfg.UIData[0].HasInputTag(InputTag) && bStartFinish && !bLoading && bStartNSFinish)
            {
                FMO_ProgressData UIData = FMO_ProgressData();
                UIData = FortDACfg.UIData[1];
                UIData.CurProgressNum = 0;
                UIData.TotalProgressNum = 0;
                SetUIData(UIData);

                //开始加载
                bLoading = true;
                FWidgetAnimationDynamicEvent InDelegate;
                InDelegate.BindUFunction(this, n"OnLoadingWidgetStartFinish_Step1");
                LoadingWidget.SetVisibility(ESlateVisibility::Visible);
                LoadingWidget.BindToAnimFinishedBy(EMO_ProgressAnimType::Start, InDelegate);
                LoadingWidget.PlayAnimBy(EMO_ProgressAnimType::Start);
                LoadingWidget.OnLoadingFinish.AddUFunction(this, n"OnLoadingFinishHandle");
                LoadingWidget.AutoProgress(FortDACfg.LoadingTime);
                
                HideAllStartNS();
                //开始加载表现
                StartPlayLoading();
            }
        }
    }

    /** 随机所有炮台初始状态 */
    private void InitAllSmallPatteryState_Server()
    {
        if(IndexToGroupDic.IsEmpty())
        {
            InitIndexToGroupDic();
        }
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, "---------------------------InitAllSmallPatteryState_Server-------------------------");
        for(auto& Tmp : IndexToGroupDic)
        {
            int32 Index = Tmp.GetKey();
            FIndexGroup IndexGroup = Tmp.GetValue();
            //int32 RandomState = 1; //ZYY 测试
            int32 RandomState = Math::RandRange(1, 3); //1:正常 2:缺弹药 3.断电缆

            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"InitAllSmallPatteryState_Server Index:{Index} State:{RandomState}");
            if(CheckIndexGroup("InitAllSmallPatteryState_Server", Index, IndexGroup))
            {
                if(RandomState == NormalState)    //正常
                {
                    IndexGroup.CannonPedestal.Get().SetTaskItemState(ETaskItemState::State3);
                    IndexGroup.CannonCable.Get().SetTaskItemState(ETaskItemState::State3);
                }
                else if(RandomState == LackOfAmmoState)   //缺弹药
                {
                    IndexGroup.CannonPedestal.Get().SetTaskItemState(ETaskItemState::State2);
                    IndexGroup.CannonCable.Get().SetTaskItemState(ETaskItemState::State3);
                }
                else if(RandomState == BrokenCableState)   //断电缆
                {
                    IndexGroup.CannonPedestal.Get().SetTaskItemState(ETaskItemState::State3);
                    IndexGroup.CannonCable.Get().SetTaskItemState(ETaskItemState::State2);
                }
                else
                {
                    UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"AFortressInteractDevice_AS::InitAllSmallPatteryState_Server: Index{Index} RandomState{RandomState} is invalid");
                }
            }
        }
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, "---------------------------InitAllSmallPatteryState_Server-------------------------");
        CheckAllPatteryState_Server();
    }

    UFUNCTION()
    void OnAnimStartFinish_Step1()
    {
        if(NormalCheck("OnAnimStartFinish_Step1"))
            PositionWidget.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);
        bStartFinish = true;
    }

    UFUNCTION()
    void OnLoadingWidgetStartFinish_Step1()
    {
        if(NormalCheck("OnLoadingWidgetStartFinish_Step1"))
        {
            LoadingWidget.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Start);
        }
    }

    /** 加载结束 */
    UFUNCTION()
    private void OnLoadingFinishHandle()
    {
        //隐藏需要隐藏的加载特效
        HideLoadingNSPartal();
        
        if(IsValid(LoadingWidget))
            LoadingWidget.SetVisibility(ESlateVisibility::Collapsed);
        
        bLoading = false;
        
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(9);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
        }
    }

    /** 服务器监听炮台状态变动 客户端更新界面和特效 */
    private void ListerEventAndShowNS()
    {
        if(NetMode == ENetMode::NM_DedicatedServer) //服务器监听炮台状态变动
        {
            OnPatteryChange_LH = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_CannonUpdate, this, n"OnPatteryChange_Server", FTaskMessageStruct());
        }
        else if(NetMode == ENetMode::NM_Client) //客户端更新界面和特效
        {
            NS_Cannon_UIComnponent.SetVisibility(true);
            TurretDoorNS.SetVisibility(true);
            TurretNS.SetVisibility(true);
            
            UpdateWidget_Step2();
            UpdateNS_Step2();

            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))    //交互本地结束交互，设置不可交互，直到StateTree通知可以下一步
            {
                //InteractDeviceUtil::SendEventTagToTaskStateTree(GameplayTags::Event_StateTree_Task_FinishActorInteraction, this);
                DeactiveDevice(true, false, true);

                if(FortDACfg.LoadingDeactiveDelay > 0)
                {
                    System::SetTimer(this, "DeactiveDeviceDelay_Step1", FortDACfg.LoadingDeactiveDelay, false);
                }
                else
                {
                    DeactiveDevice(false, true, false);
                }
            }
            else
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::Start_Step2 InteractDeviceUtil::IsLocalPlayer Return False, TriggerData.InteractPlayerUID:{TriggerData.InteractPlayerUID}");
            }
        }
    }

    UFUNCTION()
    private void DeactiveDeviceDelay_Step1()
    {
        DeactiveDevice(false, true, false);
    }
//#endregion REGION 交互步骤1

//#region REGION 交互步骤2-修复炮台
    FGameplayMessageListenerHandle OnPatteryChange_LH;
    private void Start_Step2()
    {
    }

    private void End_Step2()
    {
    }

    /** 炮台状态变动 */
    UFUNCTION()
    void OnPatteryChange_Server(FGameplayTag GameTag, FTaskMessageStruct TaskInfo)
    {
        CheckAllPatteryState_Server();
    }

    /** 服务器检查所有炮台状态 */
    private void CheckAllPatteryState_Server()
    {
        if(IndexToGroupDic.IsEmpty())
        {
            InitIndexToGroupDic();
        }

        bool bClientNeedUpdate = false;
        //检查所有炮台状态
        for(auto& Tmp : IndexToGroupDic)
        {
            int32 Index = Tmp.GetKey();
            FIndexGroup IndexGroup = Tmp.GetValue();
            if(!IndexToStateDic.Contains(Index))
            {
                IndexToStateDic.Add(Index, NormalState);
                bClientNeedUpdate = true;
            }

            if(CheckIndexGroup("CheckAllPatteryState_Server", Index, IndexGroup))
            {
                int32 NewState = NormalState;
                if(IndexGroup.CannonPedestal.Get().GetTaskItemState() == ETaskItemState::State2)
                    NewState = LackOfAmmoState;
                else if(IndexGroup.CannonCable.Get().GetTaskItemState() == ETaskItemState::State2)
                    NewState = BrokenCableState;

                if(IndexToStateDic[Index] != NewState)
                {
                    IndexToStateDic[Index] = NewState;
                    bClientNeedUpdate = true;
                }
            }
        }

        if(bClientNeedUpdate)   //有状态变动，通知客户端更新
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, "---------------------------CheckAllPatteryState_Server-------------------------");
            FInteractDeviceData SendData;
            SendData.IntArr.Add(5);
            for(auto& Tmp : IndexToStateDic)
            {
                int32 Index = Tmp.GetKey();
                int32 State = Tmp.GetValue();
                SendData.IntArr.Add(Index);
                SendData.IntArr.Add(State);

                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"CheckAllPatteryState_Server Index:{Index} State:{State}");
                //通知底座状态
                if(IndexToGroupDic.Contains(Index))
                {
                    if(CheckIndexGroup("CheckAllPatteryState_Server", Index, IndexToGroupDic[Index]))
                    {
                        IndexToGroupDic[Index].CannonPedestal.Get().SetCannonSatate(State);
                        IndexToGroupDic[Index].CannonCable.Get().SetCannonSatate(State);
                    }
                }
                else
                {
                    UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "AFortressInteractDevice_AS::CheckAllPatteryState_Server IndexToGroupDic.Contains(Index) is false");
                }
            }
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, "--------------------------CheckAllPatteryState_Server--------------------------");
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID);
            if(IsValid(InteractComp))
                InteractComp.SendInteractDeviceData(this, SendData);
            else
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"AFortressInteractDevice_AS::CheckAllPatteryState_Server Get Player:{TriggerData.InteractPlayerUID} InteractComp is null  NetMode:{NetMode}");
        }
    }

    /** 更新界面显示 */
    private void UpdateWidget_Step2()
    {
        if(NormalCheck("UpdateWidget_Step2") && FortDACfg.UIData.IsValidIndex(2))
        {
            FMO_ProgressData UIData = FMO_ProgressData();
            UIData = FortDACfg.UIData[2];
            UIData.TotalProgressNum = TotalSmallPatteyCount;
            UIData.CurProgressNum = GetNormalPatteryCount();
            SetUIData(UIData);
        }
    }

    /** 更新特效 */
    private void UpdateNS_Step2()
    {
        if(!NormalCheck("UpdateNS_Step2") || !IsValid(NS_Cannon_UIComnponent) || FortDACfg.IndexToNSParamDic.Num() == 0)
            return;

        for(auto& Tmp : IndexToStateDic)
        {
            int32 Index = Tmp.GetKey();
            int32 State = Tmp.GetValue();
            if(FortDACfg.IndexToNSParamDic.Contains(Index))
            {
                //炮台颜色
                FName ParamName = FortDACfg.IndexToNSParamDic[Index].ColorParamName;
                FLinearColor NewColor = State == NormalState ? FortDACfg.NormalColor : FortDACfg.BrokenColor;
                NS_Cannon_UIComnponent.SetColorParameter(ParamName, NewColor);

                //小图标
                FName CableBrokenParamName = FortDACfg.IndexToNSParamDic[Index].CableBrokenParamName;
                FName LackOfAmmoParamName = FortDACfg.IndexToNSParamDic[Index].LackOfAmmoParamName;
                if(State == BrokenCableState)
                {
                    NS_Cannon_UIComnponent.SetIntParameter(CableBrokenParamName, 1);
                    NS_Cannon_UIComnponent.SetIntParameter(LackOfAmmoParamName, 0);
                }
                else if(State == LackOfAmmoState)
                {
                    NS_Cannon_UIComnponent.SetIntParameter(CableBrokenParamName, 0);
                    NS_Cannon_UIComnponent.SetIntParameter(LackOfAmmoParamName, 1);
                }
                else if(State == NormalState)
                {
                    NS_Cannon_UIComnponent.SetIntParameter(CableBrokenParamName, 0);
                    NS_Cannon_UIComnponent.SetIntParameter(LackOfAmmoParamName, 0);
                }
                NS_Cannon_UIComnponent.Activate(true);
            }
            else
            {
                Error(f"AFortressInteractDevice_AS::UpdateNS_Step2: Index{Index} not found in FortDACfg.IndexToNSParamDic");
            }
        }
    }

    private int32 GetNormalPatteryCount()
    {
        int32 Count = 0;
        for(auto& Tmp : IndexToStateDic)
        {
            if(Tmp.GetValue() == NormalState)
                Count++;
        }
        return Count;
    }
//#endregion REGION 交互步骤2

//#region REGION 交互步骤3-开舱门
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_bStartOpened)
    bool bStartOpened = false;

    private void Start_Step3()
    {
        UpdateWidget_Step3();
    }

    private void End_Step3()
    {
    }

    UFUNCTION()
    void OnRep_bStartOpened()
    {
        UpdateWidget_Step3();
    }

    private void UpdateWidget_Step3()
    {
        if(NormalCheck("UpdateWidget_Step3") && FortDACfg.UIData.Num() >= 5)
        {
            if(bStartOpened)
            {
                FMO_ProgressData UIData = FMO_ProgressData();
                UIData = FortDACfg.UIData[4];
                UIData.TotalProgressNum = 1;
                UIData.CurProgressNum = 1;
                SetUIData(UIData);
            }
            else
            {
                FMO_ProgressData UIData = FMO_ProgressData();
                UIData = FortDACfg.UIData[3];
                UIData.TotalProgressNum = 1;
                UIData.CurProgressNum = 0;
                SetUIData(UIData);
            }
        }
    }

    private void Input_Step3_Pressed(FGameplayTag InputTag)
    {
        if(!bStartOpened && NormalCheck("Input_Step3_Pressed") && FortDACfg.UIData.Num() > 4 && FortDACfg.UIData[3].HasInputTag(InputTag))
        {
            ConfirmBtnWidget.KeyPress(InputTag);

            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            {
                FInteractDeviceData SendData;
                SendData.IntArr.Add(11);
                InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
            }

            //本地手动更新一次UI
            bStartOpened = true;  
            UpdateWidget_Step3();       
        }
    }

    /** 开始开舱门 */
    private void StartOpenDoor()
    {
        if(NormalCheck("StartOpenDoor"))
        {
            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            {
                FInteractDeviceData SendData;
                SendData.IntArr.Add(7);
                SendData.IntArr.Add(1);
                InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
                
                if(FortDACfg.OpenDoorDeactiveDelay > 0)
                {
                    System::SetTimer(this, "DeactiveDeviceDelay_Step3", FortDACfg.OpenDoorDeactiveDelay, false);
                }
                else
                {
                    DeactiveDevice(true);
                }
            }

            TurretDoorNS.SetVisibility(true);
            TurretDoorNS.SetPaused(false);
            TurretDoorNS.Activate(true);
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[TurretDoorNS] AFortressInteractDevice_AS::StartOpenDoor Set TurretDoorNS Visible(true) Paused(false) Activate(true) NetMode:{NetMode}");

            //TODO 恢复处理
            //监听倒计时结束事件, 开始倒计时 
            CountDownWidget.SetVisibility(ESlateVisibility::Visible);
            CountDownWidget.OnCountDownFinish.AddUFunction(this, n"OnCountDownFinish_Step3");
            CountDownWidget.PlayAnimBy(EMO_ProgressAnimType::Start);
            CountDownWidget.AutoProgress(FortDACfg.CountDownTime);

            if(IsValid(HugeTurretDoor))
                HugeTurretDoor.PlaySection(true);
            else
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::StartOpenDoor HugeTurretDoor Is Null");
        }
    }

    UFUNCTION()
    private void DeactiveDeviceDelay_Step3()
    {
        DeactiveDevice(true);
    }

    /** 倒计时结束 */
    UFUNCTION()
    void OnCountDownFinish_Step3()
    {
        //if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(7);
            SendData.IntArr.Add(0);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
        }

        FWidgetAnimationDynamicEvent Deleagte;
        Deleagte.BindUFunction(this, n"OnCountDownOutFinish_Step3");
        CountDownWidget.BindToAnimFinishedBy(EMO_ProgressAnimType::Out, Deleagte);
        CountDownWidget.PlayAnimBy(EMO_ProgressAnimType::Out);

        //开门动画
        PlayOpenDoorNS_Step3();
    }

    /** 圈里有怪物 */
    UFUNCTION()
    void OnMonsterCirclePause_Server_Step3(FGameplayTag GameTag, FTaskMessageStruct TaskInfo)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::OnMonsterCirclePause_Server_Step3 NetMode:{NetMode}");
        FInteractDeviceData SendData;
        SendData.IntArr.Add(8);
        SendData.IntArr.Add(0);
        InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
    }

    /** 圈里没怪物 */
    UFUNCTION()
    void OnMonsterCircleContinue_Server_Step3(FGameplayTag GameTag, FTaskMessageStruct TaskInfo)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::OnMonsterCircleContinue_Server_Step3 NetMode:{NetMode}");
        FInteractDeviceData SendData;
        SendData.IntArr.Add(8);
        SendData.IntArr.Add(1);
        InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
    }

    private void SetCountDownPause_Client_Step3(bool InIsPause)
    {
        if(InIsPause)
        {
            CountDownWidget.SetIsPause(true);
            HugeTurretDoor.Stop();
        }
        else
        {
            CountDownWidget.SetIsPause(false);
            HugeTurretDoor.Continue();
        }
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::SetCountDownPause_Client_Step3 IsPause:{InIsPause} NetMode:{NetMode}");
    }

    UFUNCTION()
    void OnCountDownOutFinish_Step3()
    {
        CountDownWidget.UnbindAllFromAnimFinishedBy(EMO_ProgressAnimType::Out);
        CountDownWidget.SetVisibility(ESlateVisibility::Collapsed);
    }

    private void PlayOpenDoorNS_Step3()
    {
        if(IsValid(NS_Cannon_UIComnponent))
        {
            TurretDoorNS.SetPaused(false);
            TurretDoorNS.SetNiagaraVariableLinearColor("Color", FortDACfg.NormalColor);
            TurretDoorNS.SetNiagaraVariableFloat("Door_Animation", FortDACfg.Door_AnimationParamValue);
            TurretDoorNS.Activate(true);
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[TurretDoorNS] AFortressInteractDevice_AS::PlayOpenDoorNS_Step3 Set TurretDoorNS Paused(false) Activate(true) Color({FortDACfg.NormalColor}) Door_Animation({FortDACfg.Door_AnimationParamValue}) NetMode:{NetMode}");

            System::SetTimer(this, "EndOpenDoorNS_Step3", FortDACfg.Door_AnimationTime,false);
        }
        else
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "AFortressInteractDevice_AS::PlayOpenDoorNS_Step3 NS_Cannon_UI_Comnponent is null");
        
    }

    UFUNCTION()
    private void EndOpenDoorNS_Step3()
    {
        System::ClearTimer(this, "EndOpenDoorNS_Step3");
        TurretDoorNS.SetVisibility(false);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[TurretDoorNS] AFortressInteractDevice_AS::EndOpenDoorNS_Step3 Set TurretDoorNS Visible(false) NetMode:{NetMode}");
        
        TurretNS.SetNiagaraVariableLinearColor("Color", FortDACfg.BrokenColor);
        End_Step3();
    }

//#endregion REGION 交互步骤3

//#region REGION 交互步骤4-升起巨炮
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_bUped)
    bool bUped = false;
    private int32 TurretRiseAudioEventID = 0;
    private FGameplayMessageListenerHandle OnTurretDoorCloseFinish_LH;
    private void Start_Step4()
    {
        UpdateWidget_Step4();
    }

    private void End_Step4()
    {
    }

    UFUNCTION()
    void OnRep_bUped()
    {
        UpdateWidget_Step4();
    }

    private void UpdateWidget_Step4()
    {
        if(NormalCheck("UpdateWidget_Step4") && FortDACfg.UIData.IsValidIndex(5))
        {
            if(bUped)
            {
                FMO_ProgressData UIData = FMO_ProgressData();
                UIData = FortDACfg.UIData[5];
                UIData.TotalProgressNum = 1;
                UIData.CurProgressNum = 1;
                SetUIData(UIData);
            }
            else
            {
                FMO_ProgressData UIData = FMO_ProgressData();
                UIData = FortDACfg.UIData[5];
                UIData.TotalProgressNum = 1;
                UIData.CurProgressNum = 0;
                SetUIData(UIData);
            }
        }
    }
    
    private void Input_Step4_Pressed(FGameplayTag InputTag)
    {
        if(!bUped && NormalCheck("Input_Step4_Pressed") && FortDACfg.UIData.IsValidIndex(5) && FortDACfg.UIData[5].HasInputTag(InputTag))
        {
            ConfirmBtnWidget.KeyPress(InputTag);

            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            {
                FInteractDeviceData SendData;
                SendData.IntArr.Add(12);
                SendData.IntArr.Add(0);
                InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);

                if(FortDACfg.RiseDeactiveDelay > 0)
                {
                    System::SetTimer(this, "DeactiveDeviceDelay_Step4", FortDACfg.RiseDeactiveDelay, false);
                }
                else
                {
                    DeactiveDevice(true);
                }
            }

            //本地手动更新一次UI
            bUped = true;
            UpdateWidget_Step4();
        }
    }

    /** 开始升巨炮（客户端） */
    private void StartUpGun_Step4()
    {
        if(NormalCheck("StartUpGun_Step4") && IsValid(HugeTurret))
        {
            //播放升起音效
            FLoadData Data;
            Data.Object = this;
            Data.CallBackName = n"OnTurretRiseAudioLoaded";
            InteractDeviceUtil::LoadAssetBySoftPtr(FortDACfg.TurretRiseAudio, Data);

            OnTurretDoorCloseFinish_LH = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Interact_Fortress_DoorCloseFinish, this, n"OnTurretDoorCloseFinish_Step5", FTurretDoorData());

            float MontageRate = FortDACfg.RiseAnimMontage.Get().GetPlayLength() / FortDACfg.RiseAnimMontageTime;
            HugeTurret.PlayAnimMontage(FortDACfg.RiseAnimMontage, MontageRate);
            System::SetTimer(this, "UpGunFinish_Step4", FortDACfg.RiseAnimMontageTime, false);
            Log(f"AFortressInteractDevice_AS::StartUpGun_Step4 MontageRate:{MontageRate}");

            PlayGunUpNS_Step4();

            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            {
                FInteractDeviceData SendData;
                SendData.IntArr.Add(12);
                SendData.IntArr.Add(1);
                InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Server);
            }
            
        }
        else
            Error("StartUpGun_Step4 HugeTurret Is Null");
    }

    UFUNCTION()
    private void DeactiveDeviceDelay_Step4()
    {
        DeactiveDevice(true);
    }

    UFUNCTION()
    private void OnTurretDoorCloseFinish_Step5(FGameplayTag GameTag, FTurretDoorData DoorData)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::OnTurretDoorCloseFinish_Step5 NetMode:{NetMode}");
        UGameplayMessageSubsystem::Get().UnregisterListener(OnTurretDoorCloseFinish_LH);
        
        //舱门二阶段关闭结束通知
        FInteractDeviceData SendData;
        SendData.IntArr.Add(10);
        InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
    }

    UFUNCTION()
    private void UpGunFinish_Step4()
    {
        if(NormalCheck("AllDestroyableCleared_Client") && IsValid(HugeTurret) && IsValid(HugeTurretDoor))
        {
            TurretNS.SetNiagaraVariableLinearColor("Color", FortDACfg.NormalColor);
            //TurretNS.SetPaused(true);
            System::SetTimer(this, "EndGunUpNS_Step4", FortDACfg.Gun_AnimationTime, false);

            //停止升起音效
            Neon::StopSoundEvent(TurretRiseAudioEventID);
            HugeTurretDoor.PlaySection(false);
        }
    }

    UFUNCTION()
    private void OnTurretRiseAudioLoaded(UObject LoadedObject)
    {
        UAkAudioEvent Audio = Cast<UAkAudioEvent>(LoadedObject);
        if(!IsValid(Audio))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "[Audio] AFortressInteractDevice_AS::OnTurretRiseAudioLoaded: Audio is invalid");
            return;
        }
        TurretRiseAudioEventID = AkGameplay::PostEvent(Audio, HugeTurret, 0);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Audio] AFortressInteractDevice_AS::OnTurretRiseAudioLoaded: PostEvent Audio:{Audio.GetName()}");
    }

    /** 播放巨炮升起特效 */
    private void PlayGunUpNS_Step4()
    {
        if(IsValid(NS_Cannon_UIComnponent))
        {
            auto NiaList = NS_Cannon_UIComnponent.GetChildrenComponentsByClass(UNiagaraComponent, false);
            TurretNS.SetNiagaraVariableFloat("Gun_Anim", 1);
            TurretNS.SetNiagaraVariableLinearColor("Color", FortDACfg.BrokenColor);
            TurretNS.Activate(true);
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::PlayGunUpNS_Step4 Set NSParam Gun_Anim {FortDACfg.Gun_AnimParamValue} NetMode:{NetMode}");
        }
        else
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "AFortressInteractDevice_AS::PlayGunUpNS_Step4 NS_Cannon_UI_Comnponent is null");
    }

    /** 巨炮升起特效结束 */
    UFUNCTION()
    private void EndGunUpNS_Step4()
    {
        System::ClearTimer(this, "EndGunUpNS_Step4");
        End_Step4();
    }
//#endregion REGION 交互步骤4

//#region REGION 交互步骤5-清除祟障
    bool bSubmited = false;
    FGameplayMessageListenerHandle OnKillSceneDestroyable_LH;
    private void Start_Step5()
    {
        if(NormalCheck("Start_Step5") && FortDACfg.UIData.IsValidIndex(6))
        {
            if(Neon::IsClientOrStandalone(this))
                UpdateWidget_Step5();
            if(Neon::IsDedicatedServerOrStandalone(this))
                CheckEnd_Server_Step5();
        }
    }

    private void End_Step5()
    {
        if(Neon::IsDedicatedServerOrStandalone(this))
            UGameplayMessageSubsystem::Get().UnregisterListener(OnKillSceneDestroyable_LH);
        
        if(NetMode == ENetMode::NM_Client && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            if(FortDACfg.DestroyAllActorDeactiveDelay > 0)
            {
                System::SetTimer(this, "DeactiveDeviceDelay_Step5", FortDACfg.DestroyAllActorDeactiveDelay, false);
            }
            else
            {
                DeactiveDevice(true, true, false);
            }
        }
    }

    UFUNCTION()
    private void DeactiveDeviceDelay_Step5()
    {
        DeactiveDevice(true);
    }

    /** 祟障被破坏 */
    UFUNCTION()
    void OnKillSceneDestroyable_Server(FGameplayTag GameTag, FTaskMessageStruct TaskInfo)
    {
        //判断是不是祟障
        if(NormalCheck("OnKillSceneDestroyable_Server") && FortDACfg.DestroyableActorID == TaskInfo.ItemActorId)
        {
            //计数加一
            DestroyedCount++;

            if(bSubmited)
            {
                //检测是否全部销毁
                CheckEnd_Server_Step5();

                FTaskMessageStruct TaskMsgParamData;
                TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
                TaskMsgParamData.ItemActorId = FortDACfg.DestroyableActorID;
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_KillSceneDestroyable, TaskMsgParamData);
            }
        }
    }

    /** 上报当前已经被破坏的数量 */
    private void SubmitCurrentDestroyedCount_Server()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::SubmitCurrentDestroyedCount_Server NetMode:{NetMode}");
        
        FTaskMessageStruct TaskMsgParamData;
        TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
        TaskMsgParamData.ItemActorId = FortDACfg.DestroyableActorID;
        TaskMsgParamData.IntParams.Add(DestroyedCount);
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_SubmitFortressDestroyedCount, TaskMsgParamData);

        bSubmited = true;
    }

    /** 更新界面显示 */
    private void UpdateWidget_Step5()
    {
        if(NormalCheck("UpdateWidget_Step5") && FortDACfg.UIData.IsValidIndex(6))
        {
            FMO_ProgressData UIData = FMO_ProgressData();
            UIData = FortDACfg.UIData[6];
            UIData.TotalProgressNum = FortDACfg.DestroyableActorParams.Num();
            UIData.CurProgressNum = DestroyedCount;
            SetUIData(UIData);
        }
    }

    private void CheckEnd_Server_Step5()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::CheckEnd_Server_Step5: DestroyedCount/TotalDestroyCount {DestroyedCount}/{FortDACfg.DestroyableActorParams.Num()} NetMode:{NetMode}");
        if(NormalCheck("CheckEnd_Step5") && DestroyedCount >= FortDACfg.DestroyableActorParams.Num())    //所有祟障清除完成
        {
            //通知所有客户端所有祟障清除完成
            FInteractDeviceData SendData;
            SendData.IntArr.Add(4);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData);
        }
    }

    /** 生成可破坏物体 */
    private void SpawnDestroyActor_Step5()
    {
        if(!NormalCheck("SpawnDestroyActor_Step5"))
            return;

        UStaticMeshComponent HugeTurretMeshComp = IsValid(HugeTurret) ? HugeTurret.GetComponent(UStaticMeshComponent, n"SM_Building_Cannon_01_B") : nullptr;
        if(!IsValid(HugeTurretMeshComp))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"AFortressInteractDevice_AS::SpawnDestroyActor_Step5: HugeTurretMeshComp Is Null NetMode:{NetMode}");
            return;
        }

        int32 Len = FortDACfg.DestroyableActorParams.Num();
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AFortressInteractDevice_AS::SpawnDestroyActor_Step5: Len:{Len} NetMode:{NetMode}");
        for(int32 i = 0; i < Len; i++)
        {
            UChildActorComponent NewChildComponent = Cast<UChildActorComponent>(CreateComponent(UChildActorComponent));
            if (IsValid(NewChildComponent))
            {
                NewChildComponent.SetChildActorClass(FortDACfg.DestroyableActorParams[i].DestroyableActorClass);
                NewChildComponent.AttachToComponent(HugeTurretMeshComp, NAME_None, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative);
                NewChildComponent.SetRelativeTransform(FortDACfg.DestroyableActorParams[i].Transform);            
            }
            else
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"AFortressInteractDevice_AS::SpawnDestroyActor_Step5: NewChildComponent Is Null NetMode:{NetMode}");
            }
        }
        
    }

    private void AllDestroyableCleared_Client()
    {
        End_Step5();    
    }
//#endregion REGION 交互步骤5

//#region REGION 交互步骤6-炮管伸出
    private void Start_Step6()
    {
        StartStretchOut_Step6();
    }

    private void End_Step6()
    {
        if(NormalCheck("End_Step6") && FortDACfg.bAutoActiveHugeTurret)
            TrySetHugeTurretCanFire(true);
    }

    /** 开始伸炮管 */
    private void StartStretchOut_Step6()
    {
        FName DeviceName = GetName();
        if(NormalCheck("StartStretchOut_Step6") && IsValid(HugeTurret))
        {
            //播放音效
            FLoadData Data;
            Data.Object = this;
            Data.CallBackName = n"OnHugeTurretAudioLoaded";
            InteractDeviceUtil::LoadAssetBySoftPtr(FortDACfg.StretchOutAudio, Data);
            //播放模型动画
            float MontageRate = FortDACfg.StretchOutAnimMontage.Get().GetPlayLength() / FortDACfg.StretchOutMontageTime;
            HugeTurret.PlayAnimMontage(FortDACfg.StretchOutAnimMontage, MontageRate);
            System::SetTimer(this, "StretchOutFinish_Step6", FortDACfg.StretchOutMontageTime, false);
            Log(f"AFortressInteractDevice_AS::StartStretchOut_Step6 MontageRate:{MontageRate}");

            PlayTurretBarrelNS_Step6();
        }
        else
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{DeviceName}::StartStretchOut_Step6 HugeTurret Is Null");
    }

    UFUNCTION()
    private void StretchOutFinish_Step6()
    {
        if(IsValid(TurretBarrelNS))
        {
            TurretBarrelNS.SetNiagaraVariableLinearColor("Color", FortDACfg.NormalColor);
        }
        End_Step6();
    }

    /** 播放炮管伸出特效 */
    private void PlayTurretBarrelNS_Step6()
    {
        FName DeviceName = GetName();
        if(IsValid(TurretBarrelNS))
        {
            TurretBarrelNS.SetVisibility(true);
            TurretBarrelNS.SetNiagaraVariableFloat("Gun_Growth", 1);
            TurretBarrelNS.Activate(true);
        }
        else
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{DeviceName}::StretchOutFinish_Step6 TurretBarrelNS Is Null");
        }
    }

    UFUNCTION()
    private void OnHugeTurretAudioLoaded(UObject LoadedObject)
    {
        UAkAudioEvent Audio = Cast<UAkAudioEvent>(LoadedObject);
        if(!IsValid(Audio))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, "[Audio] AFortressInteractDevice_AS::OnHugeTurretAudioLoaded: Audio is invalid");
            return;
        }
        AkGameplay::PostEvent(Audio, HugeTurret, 0);
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"[Audio] AFortressInteractDevice_AS::OnHugeTurretAudioLoaded: PostEvent Audio:{Audio.GetName()}");
    }
//#endregion REGION 交互步骤6

//#region REGION 交互步骤7-启动巨炮
    private void Start_Step7()
    {
        UpdateWidget_Step7();
    }

    private void End_Step7()
    {
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))    //完成任务
        {
            if(FortDACfg.LaunchDeactiveDelay > 0)
            {
                DeactiveDevice(false, false);
                System::SetTimer(this, "DeactiveDeviceDelay_Step7", FortDACfg.LaunchDeactiveDelay, false);
            }
            else
            {
                ConfirmBtnWidget.SetVisibility(ESlateVisibility::Collapsed);
                PositionWidget.SetVisibility(ESlateVisibility::Collapsed);
                DeactiveDevice(true);
            }
            TrySetStep(99);
        }
    }

    private void UpdateWidget_Step7()
    {
        if(NormalCheck("UpdateWidget_Step7") && FortDACfg.UIData.IsValidIndex(7))
        {
            FMO_ProgressData UIData = FMO_ProgressData();
            UIData = FortDACfg.UIData[7];
            UIData.CurProgressNum = 0;
            UIData.TotalProgressNum = 0;
            SetUIData(UIData);
        }
    }

    UFUNCTION()
    private void DeactiveDeviceDelay_Step7()
    {
        ConfirmBtnWidget.SetVisibility(ESlateVisibility::Collapsed);
        PositionWidget.SetVisibility(ESlateVisibility::Collapsed);
        DeactiveDevice(true);
    }

    private void Input_Step7_Pressed(FGameplayTag InputTag)
    {
        if(NormalCheck("Input_Step7_Pressed") && FortDACfg.UIData.IsValidIndex(7) && FortDACfg.UIData[7].HasInputTag(InputTag))
        {
            ConfirmBtnWidget.KeyPress(InputTag);

            if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            {
                TrySetHugeTurretCanFire(true);
                End_Step7();
            }
        }
    }

    private void TrySetHugeTurretCanFire(bool InIsCanFire = true)
    {
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            FInteractDeviceData SendData;
            SendData.IntArr.Add(6);
            SendData.IntArr.Add(InIsCanFire ? 1 : 0);
            InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).SendInteractDeviceData(this, SendData);
        }
    }
//#endregion REGION 交互步骤7
}