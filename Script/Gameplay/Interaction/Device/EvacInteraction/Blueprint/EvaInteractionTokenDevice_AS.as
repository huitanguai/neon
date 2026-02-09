/**
 * 类名：AEvacInteractionToken_AS
 * 作用：撤离点交互设备（带Token认证版）
 * 逻辑流程：
 * 1. 玩家交互 -> 被 OnDeviceBeginInteract 拦截。
 * 2. 检查 bIsLocked -> 如果锁定，打开认证 UI (TokenProgressWidget)。
 * 3. UI 检查背包 -> 发送 RPC 请求服务端扣除道具。
 * 4. 扣除成功 -> 解锁 bIsLocked -> 再次调用 OnDeviceBeginInteract -> 进入父类正常流程。
 */
UCLASS()
class AEvacInteractionToken_AS : AInteractDeviceCompatibleBase_AS
{
    // =========================================================
    // 基础配置与组件
    // =========================================================

    // --- 成员变量定义 ---
    private bool bCheckPlayerNum = true; 
    private UEvacInteractionPanel EvacUIPanel; 

    UPROPERTY(Category = "Evac", DisplayName = "人数检查提示文本")
    private FText ChackActiveText;

    UPROPERTY(Category = "Evac", DisplayName = "触发撤离所需的最小人数")
    private int32 ChackActivePlayerNum = 4;

    FGameplayMessageListenerHandle ActivePlayerHandle;

    UPROPERTY(EditAnywhere,DisplayName = "雷达点亮范围",Meta = (ToolTip = "单位：米"))
    double RadarRadius = 100.f;

    // --- Token 核心组件 ---
    UPROPERTY(DefaultComponent)
    UTokenConsumptionComponent_AS TokenCheckComponent;
    
    // --- 认证 UI 引用持有 ---
    private UMissionCom_TokenProgress TokenProgressWidget;

    // 默认开启锁定状态
    default TokenCheckComponent.bIsLocked = true;

    // =========================================================
    // 生命周期管理
    // =========================================================

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        // [安全检查] 获取并转换 UI 组件
        UWidgetComponent TokenProgressWidgetComp = GetComponent(UWidgetComponent, n"TokenProcess");
        if (IsValid(TokenProgressWidgetComp))
        {
            TokenProgressWidget = Cast<UMissionCom_TokenProgress>(TokenProgressWidgetComp.GetWidget());
            if (!IsValid(TokenProgressWidget))
            {
                Error("AEvacInteractionToken_AS::BeginPlay - TokenProgress Widget Cast Failed or is Null!");
            }
        }
        else
        {
            Error("AEvacInteractionToken_AS::BeginPlay - WidgetComponent 'TokenProcess' not found!");
        }

        // [安全检查] 播放音效
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/Ambient/SpotSound/se_ss_machineloop_2.se_ss_machineloop_2"));
        if (IsValid(Event))
        {
            AkGameplay::PostEvent(Event, this, 0);
        }
        
        SetState(ETaskItemState::State2); 

        // 注册监听器
        ActivePlayerHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_GetActivePlayer,this,n"BackActivePlayer",FTaskActivePlayerData());
    }

    UFUNCTION(BlueprintOverride, Meta = (NoSuperCall))
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        // 销毁时必须清除消息监听
        UGameplayMessageSubsystem::Get().UnregisterListener(ActivePlayerHandle);
    }

    /** 数据资产加载回调 */
    void OnDataAssetCfgLoaded(UObject LoadedObject) override
    {
        Super::OnDataAssetCfgLoaded(LoadedObject);
        UEvacInteractDeviceConfig Cfg = Cast<UEvacInteractDeviceConfig>(LoadedObject);
        
        if(IsValid(Cfg))
        {
            bCheckPlayerNum = Cfg.bCheckPlayerNum;
            
            // [安全检查] UIPanel 来自父类，可能为空或类型不匹配
            if (IsValid(UIPanel))
            {
                EvacUIPanel = Cast<UEvacInteractionPanel>(UIPanel);
                if(IsValid(EvacUIPanel))
                {
                    EvacUIPanel.SetVisibility(ESlateVisibility::Collapsed);
                    // [安全检查] 确保 CheckPlayerClip 存在
                    if (IsValid(EvacUIPanel.CheckPlayerClip))
                    {
                        ViewUtil::SetActive(EvacUIPanel.CheckPlayerClip, false);
                    }
                    EvacUIPanel.EvacRowName = Cfg.EvacRowName;
                }
                else
                {
                    Error("AEvacInteractionToken_AS::OnDataAssetCfgLoaded - UIPanel cast to UEvacInteractionPanel failed.");
                }
            }
        }
    }

    // =========================================================
    // 玩家数量检测逻辑
    // =========================================================

    UFUNCTION()
    void BackActivePlayer(FGameplayTag GameTag,FTaskActivePlayerData TaskActivePlayerData)
    {
        // [安全检查] 确保 TaskSystem 单例存在
        

        Log(f"EvacInteractionST::BackActivePlayer{TaskActivePlayerData.CurNum}/{TaskActivePlayerData.TotalNum}");

        int32 TotalNum = Math::Min(TaskActivePlayerData.TotalNum,ChackActivePlayerNum);
        int32 CurNum = TaskActivePlayerData.CurNum;

        TaskStateTreeType::UTaskData_ST TaskDataTemp_ST = UTaskDataProvider::Get().GetTaskData(GetOuterLevelInstanceOwnerTaskActorGuid());
        
        // [安全检查] 任务数据必须有效
        if(!IsValid(TaskDataTemp_ST) || TaskDataTemp_ST.TaskId != TaskActivePlayerData.TaskId)
            return;

        // [安全检查] 如果 UI 面板没初始化好，逻辑无法执行，防止崩溃
        if (!IsValid(EvacUIPanel)) return;

        if(bCheckPlayerNum && TaskDataTemp_ST.TaskId == 1004 && CurNum < TotalNum)
        {
            if (IsValid(UIPanel)) UIPanel.StartBy(0);
            
            if (IsValid(EvacUIPanel.CheckPlayerClip))
            {
                ViewUtil::SetActive(EvacUIPanel.CheckPlayerClip, true);
            }
            
            FText Msg = FText::Format(ChackActiveText,FText::FromString(String::Conv_IntToString(CurNum)),FText::FromString(String::Conv_IntToString(TotalNum)));
            EvacUIPanel.SetMsgText(Msg);
        }
        else
        {
            if (IsValid(UIPanel) && UIPanel.CurrentStep != 1)
            {
                UIPanel.StartBy(1);
            }
        }
    }

    void ReceiveMessage(FName Message) override
    {
        Super::ReceiveMessage(Message);
        
        if(Message == InteractDeviceMessage::OpenUIMsg)
        {
            // [安全检查]
            if (IsValid(EvacUIPanel) && IsValid(EvacUIPanel.CheckPlayerClip))
            {
                ViewUtil::SetActive(EvacUIPanel.CheckPlayerClip, false);
            }
            
            // [安全检查] 获取任务组件
            TaskStateTreeType::UTaskData_ST TaskDataTemp_ST = UTaskDataProvider::Get().GetTaskDataRef(GetOuterLevelInstanceOwnerTaskActorGuid());
            UGameTaskComponent_ST TaskComponentST = TaskUtil_ST::GetTaskComponent();
            
            if(IsValid(TaskComponentST) && IsValid(TaskDataTemp_ST))
            {
                TaskComponentST.GetPlayerNum_Server(this.GetActorLocation(), 60, TaskDataTemp_ST.TaskId);
            }
            else
            {
                Error("EvacInteractionST::DeviceReceiveMessage TaskComponentST or TaskData is null");
            }
        }
    }

    // =========================================================
    // 交互表现层 (动画、相机、输入)
    // =========================================================

    private void InitInteracter_Location_Rotation_()
    {
        FInteractDeviceConfig InteractDeviceConfig = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        // 确保资源路径有效再加载
        if (InteractDeviceConfig.LocationRotationFC.ToSoftObjectPath().IsValid())
        {
            InteractDeviceConfig.LocationRotationFC.LoadAsync(FOnSoftObjectLoaded(this, n"OnLocationRotationFCLoaded"));
        }
    }

    private void Init_Anim_UI_()
    {
        HideAllUI();
        
        APlayerController PC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
        ALyraCharacter InteractCharacter = InteractDeviceUtil::GetLocalPlayerCharacter(GetWorld());
        
        // [安全检查] 角色和控制器是后续操作的基础
        if(!IsValid(InteractCharacter) || !IsValid(PC))
        {
            Error("AInteractDeviceBase_AS::Init_Anim_UI Character or PC Invalid");
            return;
        }
        
        InteractCharacter.StopAllMontage(); 
        UNeonCharacterMovementComponentBase NMoveComp = Cast<UNeonCharacterMovementComponentBase>(InteractCharacter.GetComponentByClass(UMovementComponent));
        
        // [安全检查] 移动组件判空
        if(IsValid(NMoveComp))
        {
            NMoveComp.StopMovement(); 
        }

        UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GameplayMessageSubsystem))
        {
            FLyraVerbMessage Ver;
            Ver.Instigator = InteractCharacter;
            Ver.Verb = GameplayTags::Event_Interact_Start;
            GameplayMessageSubsystem.BroadcastMessage(GameplayTags::Event_Interact_Start, Ver);
        }
    }

    // =============================================================
    // --- 核心逻辑：交互拦截 (OnDeviceBeginInteract) ---
    // =============================================================
    
    void OnDeviceBeginInteract() override
    {  
        // [拦截分支]：检查 Token 组件是否处于锁定状态
        // [安全检查] TokenCheckComponent 是 DefaultComponent 通常不为空，但防御性检查更佳
        if (IsValid(TokenCheckComponent) && TokenCheckComponent.GetIsLocked()) 
        {
            // [关键安全检查] 如果 UI 组件没有初始化成功，不能进入锁定流程，否则玩家会被卡在无 UI 状态
            if (!IsValid(TokenProgressWidget))
            {
                Error("OnDeviceBeginInteract: TokenProgressWidget is invalid! Cannot start unlock process.");
                // 可以选择直接放行或者不做任何操作，防止死锁
                return; 
            }

            ALyraPlayerController LPC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
            if (IsValid(LPC)) LPC.SetIgnoreMoveInput(true);

            HideAllUI(); 
            InitInteracter_Location_Rotation_(); 
            Init_Anim_UI_();

            // 绑定事件前先清理
            TokenProgressWidget.OnCheckPermissionRequired.Clear();
            TokenProgressWidget.OnConsumeTokenRequired.Clear();
            TokenProgressWidget.OnProcessFinished.Clear();

            TokenProgressWidget.OnCheckPermissionRequired.BindUFunction(this, n"HandleUI_CheckToken");
            TokenProgressWidget.OnConsumeTokenRequired.BindUFunction(this, n"HandleUI_ConsumeToken"); 
            TokenProgressWidget.OnProcessFinished.BindUFunction(this, n"OnTokenUIFinished");      
            
            TokenProgressWidget.StartUnlockProcess();
            
            SetState(ETaskItemState::State5);
            return; 
        }

        Super::OnDeviceBeginInteract();
    }

    // =========================================================
    // 认证流程与状态机 (UI -> Server -> Client)
    // =========================================================

    UFUNCTION()
    void HandleUI_CheckToken() 
    {   
        // [安全检查] UI 触发时，必须保证组件存在
        if (!IsValid(TokenCheckComponent) || !IsValid(TokenProgressWidget)) return;

        // 获取当前交互玩家
        ALyraCharacter TryInrPlayer = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
        
        // [安全检查] 玩家可能已掉线
        if (!IsValid(TryInrPlayer))
        {
            TokenProgressWidget.ReceivePermissionResult(false); // 视为无权限
            return;
        }

        bool bHasToken = TokenCheckComponent.AttemptUnlock(TryInrPlayer);
        TokenProgressWidget.ReceivePermissionResult(bHasToken);
    }

    UFUNCTION()
    void HandleUI_ConsumeToken()
    {
        SetState(ETaskItemState::State4);
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
         Super::OnStateChanged();
        
        if(HasAuthority())
        {
            if(GetTaskItemState() == ETaskItemState::State4)
            {
                Server_TryConsumeToken();
                SetState(ETaskItemState::State2); 
            }
            if(GetTaskItemState() == ETaskItemState::State5)
            {
                OnEvacMiniGameClear();
                SetState(ETaskItemState::State2);
            } 
        }
    }

    UFUNCTION()
    void Server_TryConsumeToken()
    {
        if(!HasAuthority()) return; 
        
        if (!IsValid(TokenCheckComponent)) return;

        ALyraCharacter TryInrPlayer = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(TriggerData.InteractPlayerUID);
        
        // [安全检查] 服务端必须校验玩家有效性
        if (!IsValid(TryInrPlayer))
        {
            Client_NotifyConsumeResult(false);
            return;
        }
        
        bool bSuccess = TokenCheckComponent.AttemptUnlockToConsume(TryInrPlayer);
        Client_NotifyConsumeResult(bSuccess);
    }

    UFUNCTION(Client)
    void Client_NotifyConsumeResult(bool bSuccess)
    {
        // [安全检查] 客户端接收 RPC 时，UI 可能已被销毁（例如地图切换）
        if (IsValid(TokenProgressWidget))
        {
            TokenProgressWidget.ReceiveConsumeResult(bSuccess);
            
            if (bSuccess)
            {
                System::SetTimer(this, FString("OnDeviceBeginInteract"), 1.5f, false);
            }
        }
    }

    UFUNCTION()
    void OnTokenUIFinished(bool bWasSuccessful)
    {
        if (!bWasSuccessful)
        {
            ALyraPlayerController LPC = InteractDeviceUtil::GetLocalPlayerController(GetWorld());
            if (IsValid(LPC)) LPC.SetIgnoreMoveInput(false);
            
            ALyraCharacter InteractCharacter = InteractDeviceUtil::GetLocalPlayerCharacter(GetWorld());
            if (IsValid(LPC) && IsValid(InteractCharacter))
            {
                LPC.SetViewTargetWithBlend(InteractCharacter, 0.3f, EViewTargetBlendFunction::VTBlend_Linear);
            }

            // [安全检查] 获取组件
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(IsValid(InteractComp))
            {
                //InteractComp.TryEndInteract_Server(this, TriggerData.InteractPlayerUID);
                // Lijiale Modify: 切换到新的交互设备框架
                TryToEndInteract();
            }
            
            ResetControl(); 
            ResetInteractState(); 
        }
    }
    
    // =========================================================
    // 其他辅助功能
    // =========================================================

    void OnEvacMiniGameClear()
    {
        if (HasAuthority())
        {
            Server_OnEvacMiniGameClear_Implementation(); 
        }
    }

    void Server_OnEvacMiniGameClear_Implementation()
    {
        FTaskMessageStruct Msg;
        Msg.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
        Msg.ItemActorId = ActorId;
        if(HasAuthority())
        {
             UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_Task_EvacMiniGameSuccess,Msg); 
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_EvacMiniGameSuccess,Msg);
        }
    }

    void SetState(ETaskItemState State)
    {
        UGameTaskComponent_ST TaskComponentST = TaskUtil_ST::GetTaskComponent();
        // [安全检查]
        if(IsValid(TaskComponentST))
        {
            TaskComponentST.SetDeviceState_Server(this,State);
        }
        else
        {
            // 可选：LogWarning("TaskComponentST is null in SetState");
        }
    }
}