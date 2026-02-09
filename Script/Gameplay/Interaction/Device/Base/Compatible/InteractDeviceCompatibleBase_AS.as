struct FSaveInteractData
{
    int32 Step = 0;
}

enum EDeviceMoveState
{
    None,
    Active,
    Deactive,
}

/*
*   兼容老交互设备的类
*   步骤记录，交互UI(UInteractionPanelBase)，DeviceMessage
*   
* */
UCLASS(Abstract)
class AInteractDeviceCompatibleBase_AS : AInteractDeviceBase_AS
{
//#region REGION Component
    UPROPERTY(DefaultComponent)
    UBoxComponent Box;
    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp1;
    UPROPERTY(DefaultComponent, Attach=MeshScene)
    UStaticMeshComponent MeshComp2;
    /** 交互UI组件 */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UWidgetComponent DeviceWidget;
//#endregion REGION Component

//#endregion REGION Var
    /* 是否自动保存设备状态 */
    private bool bAutoSaveInteractState = false;
    /** Mesh运动 */
    private FTransform Source = FTransform();
    private FTransform Target = FTransform();
    private float Duration = 1.f;
	private float ElapsedTime = 0.f;
    private EDeviceMoveState MoveState = EDeviceMoveState::None;
    private bool bResetMeshAnimAtEndInteract = false;

    /** 灯带材质 */
    private int32 Index1 = 3;
    private int32 Index2 = 5;
    private UMaterialInstanceConstant ActiveLightMaterial;
    private UMaterialInstanceConstant DeactiveLightMaterial;
    
    /** 输入 */
    private float InputGapTime = 0.f;
    private float InputGap = 0.5f;

    UPROPERTY(BlueprintReadOnly, Replicated, ReplicatedUsing = OnRep_RepControl)
    bool bControl = false;
    UPROPERTY(BlueprintReadOnly, Replicated, ReplicatedUsing = OnRep_RepSaveInteractData)
    FSaveInteractData SaveInteractData;
    
    UInteractionPanelBase_AS UIPanel = nullptr;
//#region REGION Var

//#region REGION Other
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        UIPanel = Cast<UInteractionPanelBase_AS>(DeviceWidget.GetWidget());
        if(IsValid(UIPanel))
        {
            UIPanel.SetInteractDevice(this);
        }

        UGameplayMessageSubsystem MessMgr = UGameplayMessageSubsystem::Get();
        if(IsValid(MessMgr))
        {
            MessMgr.RegisterListener(GameplayTags::Event_Interact_Device_StepChange, this, n"OnInteractStepChange", FStepChangeParam());
        }

        SetUIActive(false);

        FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        if(!Cfg.DeviceConfig.IsNull() && Cfg.DeviceConfig.IsPending())
        {
            Cfg.DeviceConfig.LoadAsync(FOnSoftObjectLoaded(this, n"OnDataAssetCfgLoaded"));
        }
        else if(!Cfg.DeviceConfig.IsNull() && !Cfg.DeviceConfig.IsPending())
        {
            OnDataAssetCfgLoaded(Cfg.DeviceConfig.Get());
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        Super::Tick(DeltaSeconds);
        
        InputGapTime += DeltaSeconds;
        if (MoveState != EDeviceMoveState::None)
        {
            if(MoveState == EDeviceMoveState::Active)
                ElapsedTime += DeltaSeconds;
            else if(MoveState == EDeviceMoveState::Deactive)
                ElapsedTime -= DeltaSeconds;

            float Alpha = Math::Clamp(ElapsedTime / Duration, 0.f, 1.f);
            FVector NewLocation = Math::Lerp(Source.GetLocation(), Target.GetLocation(), Alpha);
            FQuat NewRotation = FQuat::Slerp(Source.GetRotation().GetNormalized(), Target.GetRotation().GetNormalized(), Alpha);

            FTransform NewTransform(NewRotation, NewLocation, MeshComp1.GetWorldScale());
            MeshComp1.SetRelativeTransform(NewTransform);

            if ((MoveState == EDeviceMoveState::Active && Alpha >= 1.f) || (MoveState == EDeviceMoveState::Deactive && Alpha <= 0.f))
            {
                MoveState = EDeviceMoveState::None;
            }
        }
    }

    /** 加载数据资产配置回调 */
    UFUNCTION()
    void OnDataAssetCfgLoaded(UObject LoadedObject)
    {
        if(!IsValid(LoadedObject))
        {
            Error("InteractDeviceUtil::OnDataAssetCfgLoaded: LoadedObject is null");
            return;
        }
        UInteractDeviceCompatibleConfigBase DACfg = Cast<UInteractDeviceCompatibleConfigBase>(LoadedObject);
        if(IsValid(DACfg))
        {
            bAutoSaveInteractState = DACfg.bAutoSaveInteractState;
            Index1 = DACfg.Index1;
            Index2 = DACfg.Index2;
            ActiveLightMaterial = DACfg.ActiveLightMaterial;
            DeactiveLightMaterial = DACfg.DeactiveLightMaterial;
            Source = DACfg.Source;
            Target = DACfg.Target;
            Duration = DACfg.Duration;
            bResetMeshAnimAtEndInteract = DACfg.bResetMeshAnimAtEndInteract;
        }
        else
        {
            Error("InteractDeviceUtil::OnDataAssetCfgLoaded: LoadedObject is not UInteractDeviceCompatibleConfigBase");
        }
    }

    bool IsLocalPlayerInteract()
    {
        return InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld());
    }
//#endregion REGION Other

//#region REGION Control
    void InitControl() override
    {
        if(!bControl)
        {
            Super::InitControl();
        
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(IsValid(InteractComp))
            {
                // 设置设备交互状态，通知所有客户端设置控制状态
                bControl = true;
                InteractComp.SetbControl_Server(this, true);
            }
            else
            {
                Log("AInteractDeviceBase::InitControl InteractComp Is InValid");
            }
        }
    }

    void ResetControl() override
    {
        Super::ResetControl();
        
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp))
        {
            // 重置本地控制状态, 并通知所有客户端
            bControl = false;
            InteractComp.SetbControl_Server(this, false);
        }
        else
        {
            Log("AInteractDeviceBase::ResetControl InteractCharacter Is InteractComp");
            return;
        }
    }
//#endregion REGION Control 

//#region REGION Input 
    void Input_InteractDevicePressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        if(!bControl || InputGapTime < InputGap)
            return;
        
        InputGapTime = 0.f;
        
        Super::Input_InteractDevicePressed(InputActionInstance, InputTag);
        
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp) || !InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            return;

        if(InputTag != GameplayTags::InputTag_Interact_Device_F && InputTag != GameplayTags::InputTag_Interact_Device_ESC)  
        {
            InteractComp.AllClient_UIPanel_Input_InteractPressed(this, InputActionInstance, InputTag);
        }
    }
    
    void Input_InteractDeviceReleased(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        if(!bControl)
            return;
        
        Super::Input_InteractDeviceReleased(InputActionInstance, InputTag);

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp) || !InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            return;

        if(IsValid(UIPanel))
        {
            InteractComp.AllClient_UIPanel_Input_InteractReleased(this, InputActionInstance, InputTag);
        } 
    }
//#endregion REGION Input 

//#region REGION InteractState
    /** 还原设备 */
    UFUNCTION()
    void RestoreAllInteraction()
    {
        SetUIActive(false);

        DeactiveEffect();

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp) && IsLocalPlayerInteract())
        {
            if(IsValid(UIPanel))
                UIPanel.ReceiveMessage(true, InteractDeviceMessage::RestoreAllInteractionMsg);
            
            InteractComp.Server_SendUIStateMessage(this, InteractDeviceMessage::RestoreAllInteractionMsg);
        }

        ResetInteractState();

        Log(f"AInteractDeviceBase::RestoreAllInteraction SaveInteractData={SaveInteractData.Step}");
    }
    
    /** 重置为从第一步开始 */
    UFUNCTION()
    void ResetInteractState()
    {
        if(IsLocalPlayerInteract())
        {
            SaveInteractData.Step = 0;
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(IsValid(InteractComp))
            {
                InteractComp.SetSaveInteractData_Server(this, SaveInteractData);
            }
            
        }
    }

    /** 保存当前交互状态 */
    UFUNCTION()
    void SaveInteractState(bool bJumpLocalPlayerInteract = false)
    {
        if((IsLocalPlayerInteract() || bJumpLocalPlayerInteract)  && IsValid(UIPanel))
        {
            SaveInteractData.Step = UIPanel.CurrentStep;
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(IsValid(InteractComp))
                InteractComp.SetSaveInteractData_Server(this, SaveInteractData);
        }
    }

    /** 从第一步开始交互 */
    UFUNCTION()
    void StartInteractState()
    {
        if(IsValid(UIPanel))
            UIPanel.StartBy(0);
    }

    /** 加载之前保存的交互状态 */
    UFUNCTION()
    void LoadInteractState()
    {
        if(IsValid(UIPanel))
            UIPanel.StartBy(SaveInteractData.Step);
    }
//#endregion REGION InteractState

//#region REGION Interact
    void OnDeviceBeginInteract() override
    {   
        ENetMode NetMode = GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer || NetMode == ENetMode::NM_ListenServer)
            return;

        Log(f"AInteractDeviceCompatibleBase_AS::OnDeviceBeginInteract SaveInteractData={SaveInteractData.Step}");

        if(bAutoSaveInteractState)
            LoadInteractState();
        else
            StartInteractState();

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp))
        {
            if(IsLocalPlayerInteract())
            {
                InteractComp.Server_SendUIStateMessage(this, InteractDeviceMessage::OpenUIMsg);
            }
            else
            {
                Log("Is Not LocalPlayer Interact");
            }
        }
        else
        {
            Log("InteractComp Is InValid");
        }

        Super::OnDeviceBeginInteract();
    }

    void OnDeviceEndInteract() override
    {
        ENetMode NetMode = GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer || NetMode == ENetMode::NM_ListenServer)
            return;
        
        if(IsValid(UIPanel))
            UIPanel.ReceiveMessage(true, InteractDeviceMessage::CloseUIMsg);

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp) && IsLocalPlayerInteract())
            InteractComp.Server_SendUIStateMessage(this, InteractDeviceMessage::CloseUIMsg);

        if(bAutoSaveInteractState)
            SaveInteractState();

        Super::OnDeviceEndInteract();
    }

    /** 激活效果 */
    void ActiveEffect() override
    {
        MeshComp1.SetMaterial(Index1, ActiveLightMaterial);
        MeshComp2.SetMaterial(Index2, ActiveLightMaterial);
        
        MoveState = EDeviceMoveState::Active;
    }

    /** 停用效果 */
    void DeactiveEffect() override
    {
        if(bResetMeshAnimAtEndInteract)
        {
            MeshComp1.SetMaterial(Index1, DeactiveLightMaterial);
            MeshComp2.SetMaterial(Index2, DeactiveLightMaterial);
        
            MoveState = EDeviceMoveState::Deactive;
        }
    }

    UFUNCTION()
    void OnInteractStepChange(FGameplayTag InTag, FStepChangeParam InData)
    {
    }
//#endregion REGION Interact

//#region REGION Message 
    void ReceiveMessage(FName Message)
    {
        if(GetWorld().GetNetMode() != ENetMode::NM_Client)
        {
            return;
        }

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp) && !IsLocalPlayerInteract())
            return;

        if(Message == InteractDeviceMessage::PanelCompleteMsg)
        {    
            InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
        }
        else if(Message == InteractDeviceMessage::DeviceCompleteMsg)
        {
            InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
        }
        else if(Message == InteractDeviceMessage::SubPanelExitAtEndMsg)
        {
            InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
        }
        else if(IsValid(UIPanel))
        {
            InteractComp.AllClient_UIPanel_ReceiveMessage(this, true, Message);
        } 
    }
//#endregion REGION Message

//#region REGION UI
    void SetUIActive(bool bValue)
    {
        UUserWidget UI = DeviceWidget.GetWidget();
        if(IsValid(UI))
        {
            if(bTaskActive)
            {
                ViewUtil::SetActive(UI, bValue);
            }else
            {
                ViewUtil::SetActive(UI, false);
            }
        }
        DeviceWidget.SetHiddenInGame(!bValue);
                
    }
//#endregion REGION UI

//#region REGION Net
    UFUNCTION()
    void OnRep_RepControl()
    {
        
    }
    
    // UFUNCTION()
    // void OnRep_RepCompleted()
    // {
        
    // }

    UFUNCTION(BlueprintEvent)
    void OnRep_RepSaveInteractData()
    {
        if(IsValid(UIPanel))
            UIPanel.RefreshUI();
    }
//#endregion REGION Net
}
