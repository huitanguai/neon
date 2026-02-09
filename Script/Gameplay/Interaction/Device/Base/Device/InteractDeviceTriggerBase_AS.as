/** 交互触发数据 */
USTRUCT(Blueprintable)
struct FInteractTriggerData
{
    /** 是否可交互 */
    UPROPERTY()
    bool bCanTrigger = true;
    /** 交互角色UID */
    UPROPERTY()
    int64 InteractPlayerUID = 0;
};


/** 交互设备触发流程逻辑 */
UCLASS(Abstract)
class AInteractDeviceTriggerBase_AS : ANeonInteractableTaskDevice
{
//#region REGION Component
    /** 场景根组件 */
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent SceneRoot;

    /** 可交互碰撞球 */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    USphereComponent TriggerSphere;

    /** 交互UI组件 */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent TriggerWidget;
//#endregion REGION Component

//#region REGION Var
    default bReplicates = true;

    UPROPERTY(EditAnywhere, Category="InteractDevice|Config")
    protected int32 InteractDeviceConfigID = 0;

    // 交互设备触发数据
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_TriggerData)
    FInteractTriggerData TriggerData;

    /** 任务激活标记位 */
    UPROPERTY(BlueprintReadOnly, Replicated, ReplicatedUsing = OnRep_TaskActive)
    bool bTaskActive = false;    //测试

    /** 输入绑定句柄 */
    private TArray<uint32> IABindHandles;

    protected float InteractTriggerGap = 0.7f;
    protected float CurTime = 0.f;
//#endregion REGION Var

//#region REGION Other
    AInteractDeviceTriggerBase_AS()
    {
    }

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
        TriggerSphere.SetSphereRadius(100.f);
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        // 监听碰撞球的重叠事件
        TriggerSphere.OnComponentBeginOverlap.AddUFunction(this, n"OnTriggerSphereBeginOverlap");
        TriggerSphere.OnComponentEndOverlap.AddUFunction(this, n"OnTriggerSphereEndOverlap");
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        CurTime += DeltaSeconds;
    }

    /** 进入可交互碰撞球 */
    UFUNCTION()
    private void OnTriggerSphereBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor,UPrimitiveComponent OtherComponent, int OtherBodyIndex, bool bFromSweep, const FHitResult&in Hit)
    {
        if (!IsValid(OtherActor))
        {
            Error("AInteractDeviceTriggerBase_AS::OnTriggerSphereBeginOverlap: OtherActor is not valid");
            return;
        }

        if (!TriggerData.bCanTrigger)
        {
            Warning("AInteractDeviceTriggerBase_AS::OnTriggerSphereBeginOverlap: Device is not available");
            return;
        }

        // 服务器/模拟端 不交互, 仅在当前交互玩家的主控端交互
        ENetMode NetMode = GetWorld().GetNetMode();
        ENetRole NetRole = OtherActor.GetLocalRole();
        if (NetMode == ENetMode::NM_DedicatedServer || NetRole == ENetRole::ROLE_SimulatedProxy)
        {
            Warning(f"AInteractDeviceTriggerBase_AS::OnTriggerSphereBeginOverlap: World NetMode:{NetMode} OverlapActorRole:{NetRole}");
            return;
        }

        ALyraCharacter LyraCharacter = IsValid(OtherActor) ? Cast<ALyraCharacter>(OtherActor) : nullptr;
        if (!IsValid(LyraCharacter))
        {
            Error("AInteractDeviceTriggerBase_AS::OnTriggerSphereBeginOverlap: OtherActor is not valid");
            return;
        }

        // 判断是否为当前玩家的主控客户端
        if (!LyraCharacter.IsLocallyControlled())
        {
            Warning("AInteractDeviceTriggerBase_AS::OnTriggerSphereBeginOverlap: OverlapActor is not locally controlled");
            return;
        }

        // 读取交互配置表, 包含当前交互设备的名称、IMC、FC、DeviceConfig等配置
        FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        if (Cfg.ID <= 0)
        {
            Error("AInteractDeviceTriggerBase_AS::OnTriggerSphereBeginOverlap: InputMapPriority is invalid");
            return;
        }

        // Lijiale Modify: 切换到新的交互设备框架
        // if(!Cfg.InteractTriggerAction.IsNull() && Cfg.InteractTriggerAction.IsPending())
        // {
        //     Cfg.InteractTriggerAction.LoadAsync(FOnSoftObjectLoaded(this, n"OnTriggerIALoadedAndBind"));
        // }
        // else if(!Cfg.InteractTriggerAction.IsNull() && !Cfg.InteractTriggerAction.IsPending())
        // {
        //     // 直接绑定InputAction按键输入
        //     OnTriggerIALoadedAndBind(Cfg.InteractTriggerAction.Get());
        // }

        // 显示UI, 仅在主控客户端执行
        ShowInteractTriggerUI();
    }

    /** 离开可交互碰撞球 */
    UFUNCTION()
    private void OnTriggerSphereEndOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComponent, int OtherBodyIndex)
    {
        // 当前重叠玩家的服务器/模拟端不交互, 仅在主控端交互
        ENetMode NetMode = GetWorld().GetNetMode();
        ENetRole NetRole = OtherActor.GetLocalRole();
        if(NetMode == ENetMode::NM_DedicatedServer || NetRole == ENetRole::ROLE_SimulatedProxy)
        {
            Warning(f"AInteractDeviceTriggerBase_AS::OnTriggerSphereEndOverlap: World NetMode:{NetMode} OverlapActorRole:{NetRole}");
            return;
        }

        // Lijiale Modify: 切换到新的交互设备框架
        // 解绑按键事件的绑定
        //UnBindTriggerIA();

        // 隐藏UI, 仅在主控客户端执行
        HideInteractTriggerUI();
    }

    /** 获取配置ID */
    const int32& GetInteractDeviceConfigID()
    {
        return InteractDeviceConfigID;
    }
//#endregion REGION Other

//#region REGION Input
    UFUNCTION()
	private void OnTriggerIALoadedAndBind(UObject LoadedObject)
    {
        UInputAction TriggerIA = Cast<UInputAction>(LoadedObject);
        if(!IsValid(TriggerIA))
        {
            Error("AInteractDeviceTriggerBase_AS::OnTriggerIALoaded: TriggerIA is not valid");
            return;
        }

        ALyraPlayerController LyraPC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
        ALyraPlayerState LyraPS = InteractDeviceUtil::GetLocalPlayerState(GetWorld());
        if(!IsValid(LyraPC) || !IsValid(LyraPS))
        {
            Error("AInteractDeviceTriggerBase_AS::OnTriggerIALoaded: LyraPlayerController is " + (IsValid(LyraPC) ? "valid" : "not valid"));
            Error("AInteractDeviceTriggerBase_AS::OnTriggerIALoaded: LyraPlayerState is " + (IsValid(LyraPS) ? "valid" : "not valid"));
            return;
        }

        ULyraInputComponent LyraInputComponent = ULyraInputComponent::Get(LyraPC);
        if(!IsValid(LyraInputComponent))
        {
            Error("AInteractDeviceTriggerBase_AS::OnTriggerIALoaded: LyraInputComponent is not valid");
            return;
        }

        // 添加按键绑定
        uint32 ActionEventBindingHandle = LyraInputComponent.BindAction(
            TriggerIA, 
            ETriggerEvent::Triggered, 
            FEnhancedInputActionHandlerDynamicSignature(this, n"Input_Action")).GetHandle();
        int64 PlayerUID = LyraPS.GetPlayerUID();
        IABindHandles.Add(ActionEventBindingHandle);
        Log(f"AInteractDeviceTriggerBase_AS::OnTriggerIALoadedAndBind: 【BindTriggerIA】 TriggerIA:{TriggerIA.GetPathName()} PlayerUID:{PlayerUID}, ActionEventBindingHandle:{ActionEventBindingHandle}");
    }

    private void UnBindTriggerIA()
    {
        ALyraPlayerController LyraPC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
        ALyraPlayerState LyraPS = InteractDeviceUtil::GetLocalPlayerState(GetWorld());
        if(!IsValid(LyraPC) || !IsValid(LyraPS))
        {
            Error("AInteractDeviceTriggerBase_AS::UnBindTriggerIA: LyraPlayerController is " + (IsValid(LyraPC) ? "valid" : "not valid"));
            Error("AInteractDeviceTriggerBase_AS::UnBindTriggerIA: LyraPlayerState is " + (IsValid(LyraPS) ? "valid" : "not valid"));
            return;
        }

        ULyraInputComponent LyraInputComponent = ULyraInputComponent::Get(LyraPC);
        if(!IsValid(LyraInputComponent))
        {
            Error("AInteractDeviceTriggerBase_AS::UnBindTriggerIA: LyraInputComponent is not valid");
            return;
        }

        // 移除按键绑定
        int64 PlayerUID = LyraPS.GetPlayerUID();
        for(auto& Tmp : IABindHandles)
        {
            LyraInputComponent.RemoveBindingByHandle(Tmp);
            Log(f"AInteractDeviceTriggerBase_AS::UnBindTriggerIA: 【BindTriggerIA】Remove PlayerUID:{PlayerUID} Handle:{Tmp} From IABindHandles");
        }
        IABindHandles.Empty();
    }

    // 按键回调事件, 仅针对开始交互. 此函数目前已废弃
    UFUNCTION()
    private void Input_Action(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, UInputAction SourceAction)
    {
        if (CurTime < InteractTriggerGap)
        {
            Warning(f"AInteractDeviceTriggerBase_AS::Input_Action CurTime < InteractEventGap CurTime:{CurTime} InteractEventGap:{InteractTriggerGap}");
            return;
        }
        CurTime = 0.f;

        ALyraPlayerState LyraPS = InteractDeviceUtil::GetLocalPlayerState(GetWorld());
        if(!IsValid(LyraPS))
        {
            Error("AInteractDeviceTriggerBase_AS::Input_Action: LyraPlayerState is not valid");
            return;
        }
        int64 LocalPlayerUID = LyraPS.GetPlayerUID();

        // 这个组件挂载于玩家身上
        UInteractDeviceComponent_AS InteractionComponent = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractionComponent))
        {
            Error("AInteractDeviceTriggerBase_AS::Input_Action: InteractionComponent is not valid");
            return;
        }

        ALyraCharacter LCharacter = InteractDeviceUtil::GetLocalPlayerCharacter(GetWorld());
        if(!IsValid(LCharacter))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"AInteractDeviceTriggerBase_AS::Input_Action LCharacter Is Null");
            return;
        }

        bool bHasLocalPlayer = false;
        TArray<AActor> OverlapActors;
        TriggerSphere.GetOverlappingActors(OverlapActors);
        for(AActor& Actor : OverlapActors)
        {
            ALyraCharacter OverlapCharacter = Cast<ALyraCharacter>(Actor);
            if(IsValid(OverlapCharacter) && OverlapCharacter == LCharacter)
            {
                bHasLocalPlayer = true;
                break;
            }
        }

        float Radius = TriggerSphere.GetScaledSphereRadius();
        float Dis = LCharacter.GetActorLocation().Distance(TriggerSphere.GetWorldLocation());
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, f"AInteractDeviceTriggerBase_AS::Input_Action bHasLocalPlayer:{bHasLocalPlayer} Radius:{Radius} Dis:{Dis}");
        if (!bHasLocalPlayer)
        {
            return;
        }

        if (TriggerData.bCanTrigger)
        {
            // 申请开始交互, C2S RPC, 此处会调用SetData, 设置bCanTrigger=false, 随后开始交互
            InteractionComponent.TryStartInteract_Server(this, LocalPlayerUID);
        }
        else
        {
            Warning(f"AInteractDeviceTriggerBase_AS::Input_Action: TriggerData.bCanTrigger Is False, PlayerUID={LocalPlayerUID}");
        }
    }
//#endregion REGION Input

//#region REGION Interact
    /** 设置 */
    void SetTriggerData(FInteractTriggerData InData)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AInteractDeviceTriggerBase_AS::SetData bCanTrigger={InData.bCanTrigger} InteractPlayerUID={InData.InteractPlayerUID}"); 
        
        // 缓存触发数据
        TriggerData = InData;

        // 主控端与权威端主动调用一次
        InternalTriggerData();
    }

    const FInteractTriggerData& GetTriggerData()
    {
        return TriggerData;
    }

    /** 能否开始交互 */
    bool CanStartInteract(int64 InPlayerUID=0)
    {
        //UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AInteractDeviceTriggerBase_AS::CanStartInteract InPlayerUID={InPlayerUID} bTaskActive={bTaskActive} TriggerData.bCanTrigger={TriggerData.bCanTrigger} Device:{GetName()} NetMode:{GetWorld().GetNetMode()}");   
        // 任务激活 & 没人交互
        return bTaskActive && TriggerData.bCanTrigger;
    }

    /** 能否结束交互 */
    bool CanEndInteract(int64 InPlayerUID)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AInteractDeviceTriggerBase_AS::CanEndInteract TriggerData.bCanTrigger:{TriggerData.bCanTrigger} TriggerData.InteractPlayerUID:{TriggerData.InteractPlayerUID} Device:{GetName()} InPlayerUID:{InPlayerUID} NetMode:{GetWorld().GetNetMode()}");
        return !TriggerData.bCanTrigger && TriggerData.InteractPlayerUID == InPlayerUID;
    }

    /** 是否正在交互中 */
    bool IsInInteract()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AInteractDeviceTriggerBase_AS::IsInInteract TriggerData.bCanTrigger:{TriggerData.bCanTrigger} TriggerData.InteractPlayerUID:{TriggerData.InteractPlayerUID} Device:{GetName()} NetMode:{GetWorld().GetNetMode()}");
        return !TriggerData.bCanTrigger && TriggerData.InteractPlayerUID > 0;
    }

    /** 开始交互 */
    protected void StartInteract()
    {
    }

    /** 结束交互 */
    protected void EndInteract()
    {
    }
//#endregion REGION Interact

//#region REGION UI
    /** 显示交互图标 */
    private void ShowInteractTriggerUI()
    {
        SetTriggerWidgetActive(true);
    }

    /** 隐藏交互图标 */
    private void HideInteractTriggerUI()
    {
        SetTriggerWidgetActive(false);
    }

    UFUNCTION(BlueprintEvent)
    private void SetTriggerWidgetActive(bool bValue)
    {
        UUserWidget UI = TriggerWidget.GetWidget();
        if (IsValid(UI))
        {
            ALyraPlayerState LyraPS = InteractDeviceUtil::GetLocalPlayerState(GetWorld());
            if (!IsValid(LyraPS))
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"AInteractDeviceTriggerBase_AS::SetTriggerWidgetActive LyraPlayerState is not valid");
                return;
            }

            if (CanStartInteract(LyraPS.GetPlayerUID()))
            {
                ViewUtil::SetActive(UI, bValue);
            }
            else
            {
                ViewUtil::SetActive(UI, false);
            }
        }    
    }
//#endregion REGION UI

//#region REGION Net
    UFUNCTION()
    void OnRep_TriggerData()
    {
        Log(f"AInteractDeviceTriggerBase_AS::OnRep_TriggerData InteractPlayerUID={TriggerData.InteractPlayerUID}, TriggerData.bCanTrigger={TriggerData.bCanTrigger}");
        
        // 仅在模拟端执行属性同步回调
        bool IsLocally = InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld());
        if (Neon::IsClientOrStandalone(this) && !IsLocally)
        {
            InternalTriggerData();
        }    
    }

    UFUNCTION()
    void OnRep_TaskActive()
    {
    }

    // 交互设备, 开始与结束调用入口
    void InternalTriggerData()
    {
        if (!TriggerData.bCanTrigger)
        {
            StartInteract();
        }
        else
        {
            EndInteract();
        }
    }
//#endregion REGION Net

//#endregion REGION ANeonInteractableTaskDevice
    /** 交互管理哈希网格调用该函数, 判断该设备能否进入交互 */
    UFUNCTION(BlueprintOverride)
    bool K2_CanStartInteracting(int64 InPlayerUID)
    {
        return CanStartInteract(InPlayerUID);
    }

    /** 当前交互者的主控端 与 权威端 执行 */
    UFUNCTION(BlueprintOverride)
	void K2_OnInteractStart(int64 InPlayerUID)
    {
        // 设置交互触发数据
        FInteractTriggerData Data = FInteractTriggerData();
        Data.bCanTrigger = false;  // 当设备被交互后, 此处设为false
        Data.InteractPlayerUID = InPlayerUID;
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AInteractDeviceTriggerBase_AS::K2_OnInteractStart, bCanTrigger={Data.bCanTrigger}");
        
        SetTriggerData(Data);

        // 仅在权威端设置
        if (HasAuthority())
        {
            // 记录交互设备占用信息
            UNeonInteractDeviceSubsystemAS DeviceMgr = UNeonDsSysMgr::Get().InteractDeviceSubSys;   
            if (!DeviceMgr.OnPlayerStartInteractHandle_Server(InPlayerUID, this))
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"InteractDeviceComponent_AS::TryStartInteract_Server: Occupation Faile");
                return;
            }
        }
    }

    /** 当前交互者的主控端 与 权威端 执行 */
    UFUNCTION(BlueprintOverride)
	void K2_OnInteractEnd(int64 InPlayerUID)
    {
        // 设置交互触发数据
        FInteractTriggerData Data = FInteractTriggerData();
        Data.bCanTrigger = true;  // 当设备交互完毕后, 此处设为true
        Data.InteractPlayerUID = InPlayerUID;
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AInteractDeviceTriggerBase_AS::K2_OnInteractEnd, bCanTrigger={Data.bCanTrigger}");

        SetTriggerData(Data);

        // 仅在权威端设置
        if (HasAuthority())
        {
            // 清除设备占用信息
            UNeonInteractDeviceSubsystemAS DeviceMgr = UNeonDsSysMgr::Get().InteractDeviceSubSys;  
            if (!DeviceMgr.OnPlayerEndInteractHandle_Server(InPlayerUID))
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"InteractDeviceComponent_AS::TryEndInteract_Server:Remove Occupation Faile");
                return;
            }
        }
    }
//#region REGION ANeonInteractableTaskDevice
}
