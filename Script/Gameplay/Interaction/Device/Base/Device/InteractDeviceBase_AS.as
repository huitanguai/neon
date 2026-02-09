// 设备状态变化代理[参数1：变化设备  参数2：目前状态  参数3：设备ID]
event void FDeviceStateChange(UObject Object, ETaskItemState DeviceState, int32 ActorID);


/** 交互GA，输入，相机，角色位置，GameUI显示和隐藏，受击退出等逻辑 */
UCLASS(Abstract)
class AInteractDeviceBase_AS : AInteractDeviceTriggerBase_AS
{
//#region REGION Component
    /** 交互设备挂Mesh场景组件 */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    USceneComponent MeshScene;

    /** 相机ChildActor */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UChildActorComponent CameraActor;
    
    /** 交互后，用来更改玩家位置的Box */
    UPROPERTY(DefaultComponent, Attach=SceneRoot)
    UStaticMeshComponent LocationBox;
    
    /** 交互后，用来更改玩家位置的Box旋转Timeline */
    UTimelineComponent LocationRotationTL;
//#endregion REGION Component

//#region REGION Var
    private FGameplayMessageListenerHandle TakeDamageEventHandle;
    private FGameplayMessageListenerHandle DeathEventHandle;

    /** StateTree */
    TaskStateTreeType::UTaskData_ST TaskData_ST;
    TArray<FGameplayMessageListenerHandle> HandleList;

//#endregion REGION Var

    private int32 _LayerFlipID = 0;

//#region REGION Other
    AInteractDeviceBase_AS()
    {
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        BindEvent();
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        if (_LayerFlipID != 0)
        {
            auto UIMgr = UNeonClientSysMgr::Get().UIMgr;
            if (UIMgr != nullptr && UIMgr.IsInWorkingState())
            {
                UIMgr.GetLayerFlipMgr().CancelFlipAction(_LayerFlipID);
            }
        }
        _LayerFlipID = 0;
    }

//#endregion REGION Other

//#region REGION Input
    /** 加卸载交互输入 */
    private void LoadInteractInput(bool bIsApply)
    {
        FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        if(Cfg.ID <= 0)
        {
            Error("InteractDeviceBase_AS::LoadInteractInput: Cfg is invalid");
            return;
        }

        if(!IsValid(Cfg.InputMapping))
        {
            Error("InteractDeviceBase_AS::LoadInteractInput: Cfg.InputMapping is null");
            return;
        }

        ALyraPlayerController LyraPC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
        if(!IsValid(LyraPC))
        {
            Error("InteractDeviceBase_AS::LoadInteractInput: LyraPlayerController is not valid");
            return;
        }
        
        UEnhancedInputLocalPlayerSubsystem Subsystem = UEnhancedInputLocalPlayerSubsystem::Get(LyraPC);
        if(!IsValid(Subsystem))
        {
            Log("AInteractDeviceBase_AS::LoadInteractInput Subsystem Is InValid");
            return;
        }

        if(bIsApply)
        {
            LyraPC.OnInteractDeviceInputDelegate.AddUFunction(this, n"OnInteractDeviceInput");
            int32 HightestPriority = 10;
            FModifyContextOptions Options;
            Subsystem.RemoveMappingContext(Cfg.InputMapping, Options);
            Subsystem.AddMappingContext(Cfg.InputMapping, HightestPriority, Options);
        }
        else
        {
            LyraPC.OnInteractDeviceInputDelegate.Unbind(this, n"OnInteractDeviceInput");
            FModifyContextOptions Options;
            Subsystem.RemoveMappingContext(Cfg.InputMapping, Options);
        }
    }

    UFUNCTION()
    private void OnInteractDeviceInput(ETriggerEvent TriggerType, const FInputActionInstance&in InputActionInstance, FGameplayTag InputTag)
    {
        if(TriggerType == ETriggerEvent::Started)
        {
            Input_InteractDevicePressed(InputActionInstance, InputTag);
        }
        else if(TriggerType == ETriggerEvent::Completed)
        {
            Input_InteractDeviceReleased(InputActionInstance, InputTag);
        }
        else
        {
            Warning(f"InteractDeviceBase_AS::OnInteractDeviceInput: TriggerType={TriggerType} Is Not Supported");
        }
    }

    /** 输入按下 */
    void Input_InteractDevicePressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        if (!IsInInteract())
        {
            Warning(f"InteractDeviceBase_AS::Input_InteractDevicePressed: PlayerUID={TriggerData.InteractPlayerUID} Is Not In Interact");
            return;
        }

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if (!IsValid(InteractComp) || !InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            return;
        }
            
        // 仅在本地主控端执行相关逻辑
        if (IsInInteract() && (InputTag == GameplayTags::InputTag_Interact_Device_F || InputTag == GameplayTags::InputTag_Interact_Device_ESC))
        {
            // 通知服务器结束交互
            // InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);

            // Lijiale Modify: 切换到新的交互设备框架
            TryToEndInteract();
        }

        Log(f"InteractDeviceBase_AS::Input_InteractDevicePressed: InputTag={InputTag}");
    }

    /** 输入释放 */
    void Input_InteractDeviceReleased(FInputActionInstance InputActionInstance, FGameplayTag InputTag)
    {
        if(!IsInInteract())
        {
            Warning(f"InteractDeviceBase_AS::Input_InteractDeviceReleased: PlayerUID={TriggerData.InteractPlayerUID} Is Not In Interact");
            return;
        }

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp) || !InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
            return;

        Log(f"InteractDeviceBase_AS::Input_InteractDeviceReleased: InputTag={InputTag}");
    }

//#endregion REGION Input

//#region REGION Interact
    /** 开始交互 */
    protected void StartInteract() override
    {
        Super::StartInteract();
        
        if(!bTaskActive)
        {
            Error("InteractDeviceBase_AS::StartInteract: bTaskActive is false");
            return;
        }

        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            InitControl();
        }

        ActiveEffect();
    }

    /** 结束交互 */
    protected void EndInteract() override
    {
        Super::EndInteract();
        
        Log(f"AInteractDeviceBase_AS::EndInteract InteractPlayerUID={TriggerData.InteractPlayerUID}");

        // 停用交互效果
        DeactiveEffect();
        
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            // 重置本地控制
            ResetControl();
        }
    }

    /** 玩家可以正式开始交互操作, 例如先等待相机就绪 */
    void OnDeviceBeginInteract()
    {
        Log(f"AInteractDeviceBase_AS::OnDeviceBeginInteract InteractPlayerUID={TriggerData.InteractPlayerUID}");
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            LoadInteractInput(true);

            // 监听伤害事件
            TakeDamageEventHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                GameplayTags::Lyra_Damage_Taken_Message, 
                this, 
                n"OnPlayerTakeDamage", 
                FLyraVerbMessage());

            DeathEventHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                GameplayTags::Event_Player_OnDeathStarted,
                this,
                n"OnPlayerTakeDamage",
                FLyraVerbMessage());
        }
    }

    /** 玩家可以正式结束交互 */
    void OnDeviceEndInteract()
    {
        Log(f"AInteractDeviceBase_AS::OnDeviceEndInteract InteractPlayerUID={TriggerData.InteractPlayerUID}");
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            LoadInteractInput(false);
            FGameplayEventData DeviceEndData;
            DeviceEndData.EventTag = GameplayTags::Ability_Message_Interact_Device_End;
            DeviceEndData.Instigator = this;
            InteractDeviceUtil::SendGameplayEvent(TriggerData.InteractPlayerUID, GameplayTags::Ability_Message_Interact_Device_End, DeviceEndData);
        }
    }
//#endregion REGION Interact

//#region REGION Control
    /** 设备激活表现（动画、发光等） */
    protected void ActiveEffect()
    {
    }

    /** 设备停用表现（动画、发光等） */
    protected void DeactiveEffect()
    {
    }

    protected void InitControl()
    {
        InteractDeviceUtil::SendGameplayEvent(TriggerData.InteractPlayerUID, GameplayTags::TriggerTag_Ability_Neon_Interact_Device, FGameplayEventData());
        Init_Anim_UI();
        Init_Camera();
        InitInteracter_Location_Rotation();
    }

    protected void ResetControl()
    {
        ALyraPlayerController LPC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
        ALyraCharacter InteractCharacter = InteractDeviceUtil::GetLocalPlayerCharacter(GetWorld());
        if(!IsValid(InteractCharacter) || !IsValid(LPC))
        {
            Error("AInteractDeviceBase_AS::ResetControl InteractCharacter Is " + (IsValid(InteractCharacter) ? "Valid" : "InValid"));
            Error("AInteractDeviceBase_AS::ResetControl LPC Is " + (IsValid(LPC) ? "Valid" : "InValid"));
            return;
        }

        // 还原所有HUD UI
        ShowAllUI();

        // 移除受击监听
        UGameplayMessageSubsystem::Get().UnregisterListener(TakeDamageEventHandle);
        UGameplayMessageSubsystem::Get().UnregisterListener(DeathEventHandle);

        // 还原相机
        LPC.SetViewTargetWithBlend(InteractCharacter, 0.5, EViewTargetBlendFunction::VTBlend_Linear);
        //LPC.SetIgnoreMoveInput(false);

        //本地玩家通知所有端该设备结束交互
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp))
            InteractComp.AllClientCall_OnDeviceEndInteract(this);
    }

    private void Init_Anim_UI()
    {
        // 隐藏所有HUD UI
        HideAllUI();
        APlayerController PC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
        ALyraCharacter InteractCharacter = InteractDeviceUtil::GetLocalPlayerCharacter(GetWorld());
        if(!IsValid(InteractCharacter) || !IsValid(PC))
        {
            Error("AInteractDeviceBase_AS::Init_Anim_UI InteractCharacter Is " + (IsValid(InteractCharacter) ? "Valid" : "InValid"));
            Error("AInteractDeviceBase_AS::Init_Anim_UI PC Is " + (IsValid(PC) ? "Valid" : "InValid"));
            return;
        }
        
        // 停止当前角色的所有蒙太奇
        InteractCharacter.StopAllMontage();

        // 停止当前角色的移动
        UNeonCharacterMovementComponentBase NMoveComp = Cast<UNeonCharacterMovementComponentBase>(InteractCharacter.GetComponentByClass(UMovementComponent));
        if(IsValid(NMoveComp))
        {
            NMoveComp.StopMovement();
        }
        else
        {
            Log("AInteractDeviceBase_AS::Init_Anim_UI NMoveComp Is InValid");
        }

        UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GameplayMessageSubsystem))
        {
            // 广播开始交互事件
            FLyraVerbMessage Ver;
            Ver.Instigator = InteractCharacter;
            Ver.Verb = GameplayTags::Event_Interact_Start;
            GameplayMessageSubsystem.BroadcastMessage(GameplayTags::Event_Interact_Start, Ver);
        }
        else
        {
            Log("AInteractDeviceBase_AS::Init_Anim_UI GameplayMessageSubsystem Is InValid");
        }    
    }

    private void Init_Camera()
    {
        APlayerController PC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
        if(!IsValid(PC))
        {
            Log("AInteractDeviceBase_AS::Init_Camera PC Is InValid");   
            return;
        }

        PC.SetViewTargetWithBlend(CameraActor.ChildActor, 0.5, EViewTargetBlendFunction::VTBlend_Linear);
        InitCamera_Delay();//System::SetTimerByName(this, n"InitCamera_Delay", 0.5f, false);
    }

    UFUNCTION()
    private void InitCamera_Delay()
    {
        //本地玩家相机初始化完成后通知所有端该设备开启交互
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(IsValid(InteractComp))
            InteractComp.AllClientCall_OnDeviceBeginInteract(this);
    }

    UFUNCTION()
    private void InitInteracter_Location_Rotation()
    {
        FInteractDeviceConfig InteractDeviceConfig = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        InteractDeviceConfig.LocationRotationFC.LoadAsync(FOnSoftObjectLoaded(this, n"OnLocationRotationFCLoaded"));
    }

    UFUNCTION()
    private void OnLocationRotationFCLoaded(UObject LoadedObject)
    {
        UCurveFloat CF = Cast<UCurveFloat>(LoadedObject);
        if (IsValid(CF))
        {
            FOnTimelineFloat ProgressFunc;
            ProgressFunc.BindUFunction(this, n"OnLocationRotationTLUpdate");
            
            if(!IsValid(LocationRotationTL))
                LocationRotationTL = UTimelineComponent::Create(this, n"LocationRotationTL");
            if(IsValid(LocationRotationTL))
            {
                LocationRotationTL.AddInterpFloat(CF, ProgressFunc);
                LocationRotationTL.SetLooping(false);
                LocationRotationTL.PlayFromStart();
            }
            else
            {
                Log("AInteractDeviceBase_AS::OnLocationRotationFCLoaded LocationRotationTL Create Fail");
            }
        }
        else
        {
            Log("AInteractDeviceBase_AS::OnLocationRotationFCLoaded CF Is InValid");
        }
    }

    UFUNCTION()
    private void OnLocationRotationTLUpdate(float32 Output)
    {
        ALyraCharacter InteractCharacter = InteractDeviceUtil::GetLocalPlayerCharacter(GetWorld());
        if(!IsValid(InteractCharacter) || !IsValid(LocationBox))
        {
            Error("AInteractDeviceBase_AS::OnLocationRotationTLUpdate InteractCharacter Is " + (IsValid(InteractCharacter) ? "Valid" : "InValid"));
            Error("AInteractDeviceBase_AS::OnLocationRotationTLUpdate LocationBox Is " + (IsValid(LocationBox) ? "Valid" : "InValid"));
            return;
        }
        FVector OldLoc = InteractCharacter.GetActorLocation();
        FVector NewLoc = GetPlayerStandLocation(LocationBox.GetWorldLocation(), InteractCharacter);
        FRotator OldRot = InteractCharacter.GetActorRotation();
        FRotator NewRot = LocationBox.GetWorldRotation();


        InteractCharacter.SetActorLocation(Math::Lerp(OldLoc, NewLoc, Output));
        InteractCharacter.SetActorRotation(Math::LerpShortestPath(OldRot, NewRot, Output));
    }

    private FVector GetPlayerStandLocation(FVector Stand, ALyraCharacter InteractCharacter)
    {
        FVector OutPut = Stand;
        FHitResult Hits;
        FVector StartLocation = Stand + FVector(0,0,200);
        FVector EndLocation = Stand + FVector(0,0,-2000);

        if(System::LineTraceSingleByChannel(Hits, StartLocation, EndLocation, ECollisionChannel::ECC_Camera))
        {
            OutPut = Hits.Location + FVector(0, 0, InteractCharacter.CapsuleComponent.CapsuleHalfHeight + 2); 
        }
        return OutPut;
    }

//#endregion REGION Control

//#region REGION UI
    private ESlateVisibility GameLayerVisibility = ESlateVisibility::SelfHitTestInvisible;
    protected void HideAllUI()
    {
        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(IsValid(UIMgr))
        {
            UCommonActivatableWidget UIGameLayer = UIMgr.GetActivatableWidgetFormLayer(GameplayTags::UI_Layer_Game);
            if(IsValid(UIGameLayer))
            {
                GameLayerVisibility = UIGameLayer.GetVisibility();
                UIGameLayer.SetVisibility(ESlateVisibility::Collapsed);
            }
        }

        auto UISys = UNeonClientSysMgr::Get().UIMgr;
        if(UISys != nullptr && UISys.IsInWorkingState())
        {
            UISys.GetLayerFlipMgr().CancelFlipAction(_LayerFlipID);
            TSet<FGameplayTag> OnlyShowLayers;
            OnlyShowLayers.Add(GameplayTags::UMGExt_Layer_WidgetComponentScreenLayer);
            OnlyShowLayers.Add(GameplayTags::UMGExt_Layer_GM);
            _LayerFlipID = UISys.GetLayerFlipMgr().RequestFlipVisibilityForAllLayers("EnterInteractState", false, OnlyShowLayers, TSet<FGameplayTag>());
        }
    }

    protected void ShowAllUI()
    {
        UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
        if(IsValid(UIMgr))
        {
            UCommonActivatableWidget UIGameLayer = UIMgr.GetActivatableWidgetFormLayer(GameplayTags::UI_Layer_Game);
            if(IsValid(UIGameLayer))
                UIGameLayer.SetVisibility(GameLayerVisibility);
        }


        auto UISys = UNeonClientSysMgr::Get().UIMgr;
        if(UISys != nullptr && UISys.IsInWorkingState())
        {
            UISys.GetLayerFlipMgr().CancelFlipAction(_LayerFlipID);
        }
        _LayerFlipID = 0;
    }
//#endregion REGION UI

//#region REGION Event
    /** 玩家受击 */
    UFUNCTION()
    private void OnPlayerTakeDamage(FGameplayTag GameTag, FLyraVerbMessage EventData) final
    {
        // 通知服务器结束交互
        ALyraCharacter Player = Cast<ALyraCharacter>(EventData.Target);
        ALyraPlayerState LPS = IsValid(Player) ? Player.GetLyraPlayerState() : nullptr;
        if(!IsValid(LPS))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnPlayerTakeDamage-Empty- Net:{GetWorld().GetNetMode()}");
            return;
        }

        if(InteractDeviceUtil::GetLocalPlayerCharacter(GetWorld()) == Player)
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnPlayerTakeDamage-Start01-TryEndInteract_Server- Net:{GetWorld().GetNetMode()}");
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(IsValid(InteractComp) && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))// && LPS.GetPlayerUID() == TriggerData.InteractPlayerUID
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnPlayerTakeDamage-Start02-TryEndInteract_Server- Net:{GetWorld().GetNetMode()}");
                OnLocalPlayerTakeDamageHandle(GameTag, EventData);
                //InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);

                // Lijiale Modify: 切换到新的交互设备框架
                TryToEndInteract();
            }
        }
        else
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnPlayerTakeDamage-Not Local Player BeHit- Net:{GetWorld().GetNetMode()}");
        }
    }

    //本地玩家受到攻击
    protected void OnLocalPlayerTakeDamageHandle(FGameplayTag GameTag, FLyraVerbMessage EventData)
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnLocalPlayerTakeDamage{EventData.Target.GetName()}- Net:{GetWorld().GetNetMode()}");
    }

//#endregion REGION Event

//#region REGION StateTree

    FDeviceStateChange DeviceStateChangeDelegate;

    UFUNCTION(BlueprintEvent)
    void BindEvent()
    {

    }
    UFUNCTION(BlueprintEvent)
    void ReleaseEvent()
    {
        for (auto It : HandleList)
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(It);
        }
    }
    UFUNCTION(BlueprintEvent)
    void ResetDeviceToState1()
    {

    }

    UFUNCTION(BlueprintEvent)
    void DeactiveDevice(bool bSendFinishTag = false, bool bEndInteract = true, bool bDeactive = true)
    {
        if(bDeactive)
            InteractDeviceUtil::DeactiveDevice(this);
        InteractDeviceUtil::SetBuoyActorUI(this, false);
        UE_LOG(
            n"LogNeonInteract",
            ELogVerbosity::Log, 
            f"{this.GetName()}::DeactiveDevice TaskState:{GetTaskItemState()} InteracterPlayerUID:{TriggerData.InteractPlayerUID} Net:{GetWorld().GetNetMode()}");
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()))
        {
            if(bEndInteract)
            {
                //InteractDeviceUtil::GetLocalDeviceComponent(GetWorld()).TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
                
                // Lijiale Modify: 切换到新的交互设备框架
                TryToEndInteract();
                UE_LOG(
                    n"LogNeonInteract", 
                    ELogVerbosity::Log, 
                    f"{this.GetName()}::DeactiveDevice TaskState:{GetTaskItemState()} TryEndInteract_Server Net:{GetWorld().GetNetMode()}");
            }
            if(bSendFinishTag)
            {
                InteractDeviceUtil::SendEventTagToTaskStateTree(GameplayTags::Event_StateTree_Task_FinishActorInteraction, this);
                UE_LOG(
                    n"LogNeonInteract", 
                    ELogVerbosity::Log, 
                    f"{this.GetName()}::DeactiveDevice TaskState:{GetTaskItemState()} SendEventTagToTaskStateTree:{GameplayTags::Event_StateTree_Task_FinishActorInteraction} Net:{GetWorld().GetNetMode()}");
            }
        }
    }

    // 状态变化时, 设置交互设备标志位
    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{this.GetName()} ::OnStateChanged-{GetTaskItemState()} Net:{GetWorld().GetNetMode()}");
        //Print(f"InteractDevice=={this.GetName()} ::OnStateChanged-{GetTaskItemState()} Net:{GetWorld().GetNetMode()}");
        if(DeviceStateChangeDelegate.IsBound())
        {
            DeviceStateChangeDelegate.Broadcast(this, GetTaskItemState(), ActorId);
        }

        if(GetTaskItemState() == ETaskItemState::State1)
        {
            bTaskActive = false;
            ResetDeviceToState1();
        }
        else if(GetTaskItemState() == ETaskItemState::State2)
        {
            // 由状态树控制, 当任务开始运行时, 这里会被设置
            TaskData_ST = UTaskDataProvider::Get().GetTaskData(GetOuterLevelInstanceOwnerTaskActorGuid());
            bTaskActive = true;
            InteractDeviceUtil::SetBuoyActorUI(this, true);
        }
        else if(GetTaskItemState() == ETaskItemState::State3)
        {
            bTaskActive = false;
            InteractDeviceUtil::SetBuoyActorUI(this, false);
        }
    }

    TaskStateTreeType::UTaskData_ST GetStTaskData()
    {
        if(IsValid(TaskData_ST))
        {
            return TaskData_ST;
        }
        TaskData_ST = UTaskDataProvider::Get().GetTaskData(GetOuterLevelInstanceOwnerTaskActorGuid());
        if(IsValid(TaskData_ST))
        {
            return TaskData_ST;
        }
        Log(n"LogNeonInteract", "AInteractDeviceBase_AS::Get TaskData Fail");
        return nullptr;
    }
//#endregion REGION StateTree

//#region REGION Net
    /** 接收别端往这个设备发的数据，所有端都会执行（数据字段含义自己定） */
    void ReceiveData(FInteractDeviceData InData)
    {
        UWorld World = GetWorld();
        if (IsValid(World))
        {
            InData.PrintString(GetName() + f"::SendInteractDeviceData NetMode:{World.GetNetMode()}");
        } 
    }
//#endregion REGION Net

//#region REGION GA

    UFUNCTION(BlueprintCallable)
    void OnEndGameplayAbility()
    {
        Log(f"AInteractDeviceBase_AS->AInteractDeviceCompatibleBase_AS::OnDeviceGAEndInteract InteractPlayerUID={TriggerData.InteractPlayerUID}");
        LoadInteractInput(false);
    }

//#endregion REGION GA
}
