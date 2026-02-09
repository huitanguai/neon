
struct FPlayerInformation
{
    APlayerState PS; 
    bool bIABind;
}
UCLASS()
class AAWildernessAirdropPod : ANeonTaskItemActorBase
{
    default bReplicates = true;
    default bAlwaysRelevant = true;


//#region Component组件

    UPROPERTY(DefaultComponent)
    USceneComponent SceneRoot;

    // 空投仓投放架
    UPROPERTY(DefaultComponent,Attach = SceneRoot)
    UStaticMeshComponent Weapon_storage_01;

    // 空投仓
    UPROPERTY(DefaultComponent,Attach = SceneRoot)
    UStaticMeshComponent Weapon_storage_02;

    // 顶部光环特效
    UPROPERTY(DefaultComponent,Attach = SceneRoot)
    UWidgetComponent TopRing;

    // TODO 等美术资产
    // 连线特效
    // 底部投影 
//#endregion

//#region 1. 缓存配置 (不需要同步，两端各自加载，防作弊 + 省流量)
    private UAirDropInteractDeviceConfig DeviceCfg;
    private int TargetSuccessCount;
    private float MaxTime;
    private float PenaltyTime;
    private float CooldownTime;
    private int NumSectors;
    private float UnlockDuration;
    private float InnerRadius;
    private float OuterRadius;
    private float TriggerBuffer;
    private float ScaleFactor;
    private FTransform Trans;
    private FName HeaderSocketName;
    private FGameplayTag PlayTag;

    
    default TopRing.Space = EWidgetSpace::World; // 世界空间
    default TopRing.DrawSize = FIntPoint(2000, 2000); // 默认大小
    default TopRing.RelativeRotation = FRotator(90, 0, 0); // 躺平



    private bool bLocalInputBound = false;
    
    // 运行时辅助计算 (不需要同步)
    float OuterRangeSq;
    float InnerRangeSq;
    
    UPROPERTY()
    bool bEnableDebugDraw = true;

    // 服务器端的玩家列表缓存
    UPROPERTY()
    TArray<FPlayerInformation> AllPlayerInformation;

    // 设备专属ID，用于Config属性导入使用
    UPROPERTY(EditAnywhere, Category="InteractDevice|Config")
    protected int32 InteractDeviceConfigID = 15;

    /** 输入绑定句柄 */
    private TArray<uint32> IABindHandles;

    //防止设备多次连击
    protected float InteractTriggerGap = 0.7f;
    protected float CurTime = 0.f;

    private int BatchSize = 4;

    // 头顶光环动态材质
    private UMaterialInstanceDynamic RingMaterial;
//#endregion

//#region 2. 核心同步状态 (Replicated Variables)
    
    // 状态同步 + 回调刷新视觉 (灯光、特效)
    UPROPERTY(Replicated, ReplicatedUsing = OnRep_CurrentState)
    EStationState CurrentState = EStationState::Idle;

    // 连接互斥锁
    UPROPERTY(Replicated)
    bool bLINK;

    // 连线玩家必须同步，否则客户端不知道激光连给谁
    UPROPERTY(Replicated)
    ALyraCharacter LinkedPlayer;

    // 目标扇区同步 + 回调刷新材质 (高亮区域)
    UPROPERTY(Replicated, ReplicatedUsing = OnRep_TargetSectorIndex)
    int TargetSectorIndex; 

    // 生成的战利品箱引用同步
    UPROPERTY(Replicated)
    ANeonBoxContain BoxContain;

    // 倒计时同步 (UI显示用)
    UPROPERTY(Replicated)
    float CurrentTimeLeft; 

    // 冷却时间同步
    UPROPERTY(Replicated)
    float CurrentCooldownTimer;

    // 成功次数同步 (判断结束)
    UPROPERTY(Replicated)
    int CurrentSuccessCount = 0;
//#endregion

//#region 3. 回调函数声明
    UFUNCTION()
    void OnRep_CurrentState()
    {
        // switch(CurrentState)
        // {
        //     case EStationState::Idle:
        //     {

        //     }
        //     case EStationState::Sleep:
        //     {
        //         // StartInteract();
        //     }
        // }
        //当状态变化时，更新UI
        //UpdateVisualState();
    }

    UFUNCTION()
    void OnRep_TargetSectorIndex()
    {
        //当重新随机扇形区域后，重新随机渲染
    }
//#endregion

//#region 4. 初始化
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {   
        UClass WidgetCls = Cast<UClass>(LoadObject(nullptr, "/Game/UI/WBP_TopRing.WBP_TopRing_C"));
        InitData();    
    }

    void InitData()
    {
        //设备配置初始化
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

    UFUNCTION()
    void OnDataAssetCfgLoaded(UObject LoadedObject)
    {
        if(LoadedObject == nullptr)
        {
            Error("InteractDeviceUtil::OnDataAssetCfgLoaded: LoadedObject is null");
            return;
        }
        DeviceCfg = Cast<UAirDropInteractDeviceConfig>(LoadedObject);
        if(IsValid(DeviceCfg))
        {   
            TargetSuccessCount = DeviceCfg.TargetSuccessCount;
            MaxTime = DeviceCfg.MaxTime;
            PenaltyTime = DeviceCfg.PenaltyTime;
            CooldownTime = DeviceCfg.CooldownTime;
            NumSectors = DeviceCfg.NumSectors;
            UnlockDuration = DeviceCfg.UnlockDuration;
            InnerRadius = DeviceCfg.InnerRadius;
            OuterRadius = DeviceCfg.OuterRadius;
            TriggerBuffer = DeviceCfg.TriggerBuffer;
            HeaderSocketName = DeviceCfg.HeaderSocketName;
            PlayTag = DeviceCfg.PlayTag;
            InteractDeviceConfigID = DeviceCfg.InteractDeviceConfigID;
            UpdateVisualState();
            bLINK = true;     
            TopRing.SetVisibility(true);

        }   
        else
        {
            Error("InteractDeviceUtil::OnDataAssetCfgLoaded: LoadedObject is not UCollectInteractDeviceConfig");
        }
    }

    void RefreshPlayerCache()
    {
        // 1. 获取 GameState
        AGameStateBase GS = Gameplay::GetGameState();
        if (!IsValid(GS)) return;

        // 2. 清空旧数据 
        AllPlayerInformation.Empty();

        // 临时引用来接住 GameState 的数组
        const TArray<TObjectPtr<APlayerState>>& SourceArray = GS.PlayerArray;

        for(auto PtrWrapper : SourceArray)
        {
            // 从 TObjectPtr 中取出真正的 PlayerState
            APlayerState PS = PtrWrapper.Get(); 
            
            // 如果取出来有效
            if(IsValid(PS))
            {
                // 1. 创建一个新的结构体实例
                FPlayerInformation NewInfo;
                
                // 2. 填入 PlayerState
                NewInfo.PS = PS;
                
                // 3. 初始化绑定状态为 false
                // 这样 Tick 里检测到 false 才会去执行 LoadAsync
                NewInfo.bIABind = false; 

                // 4. 加到数组里
                AllPlayerInformation.Add(NewInfo);
            }
        }
    }
//#endregion

//#region 5.输入设备设置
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

        uint32 ActionEventBindingHandle = LyraInputComponent.BindAction(
            TriggerIA, 
            ETriggerEvent::Triggered, 
            FEnhancedInputActionHandlerDynamicSignature(this, n"Input_Action")).GetHandle();
        int64 PlayerUID = LyraPS.GetPlayerUID();
        IABindHandles.Add(ActionEventBindingHandle);
        Log(f"AInteractDeviceTriggerBase_AS::OnTriggerIALoadedAndBind: 【BindTriggerIA】 TriggerIA:{TriggerIA.GetPathName()} PlayerUID:{PlayerUID}, ActionEventBindingHandle:{ActionEventBindingHandle},南北");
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

        int64 PlayerUID = LyraPS.GetPlayerUID();
        for(auto& Tmp : IABindHandles)
        {
            LyraInputComponent.RemoveBindingByHandle(Tmp);
            Log(f"AInteractDeviceTriggerBase_AS::UnBindTriggerIA: 【BindTriggerIA】Remove PlayerUID:{PlayerUID} Handle:{Tmp} From IABindHandles绿豆");
        }
        IABindHandles.Empty();
    }

    UFUNCTION()
    private void Input_Action(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, UInputAction SourceAction)
    {
        ALyraPlayerState LyraPS = InteractDeviceUtil::GetLocalPlayerState(GetWorld());
        if(!IsValid(LyraPS))
        {
            Error("AInteractDeviceTriggerBase_AS::Input_Action: LyraPlayerState is not valid");
            return;
        }

        int64 LocalPlayerUID = LyraPS.GetPlayerUID();

        // 获取你们项目组提供的 RPC 组件 (假设在 Controller 或 Character 上)
        // TODO: 这里需要替换成你们实际获取 RPC 组件的代码
        // UMyRpcComponent RpcComp = InteractDeviceUtil::GetRpcComponent(LyraPS); 
        
        // -------------------------------------------------------------
        // 情况 A: 第一次交互 (请求 Link / 开始)
        // -------------------------------------------------------------

        if(CurrentState == EStationState::Idle && LinkedPlayer == nullptr)
        {
            // 客户端先做个简单的距离检查，省流量（可选）
            if (CalculatePlayerInstance(InteractDeviceUtil::GetPlayerCharacterByPlayerUID(LocalPlayerUID)) > OuterRadius) return;

            // 发送 RPC 请求：告诉服务器“我想连这个设备”
            // 参数通常需要传：(哪个设备, 哪个玩家)
            // TODO: RpcComp.Server_RequestInteract(this); 
            Log(f"Client: Attempting to send RPC... 哇库，Net:{GetWorld().GetNetMode()}");
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(LocalPlayerUID).Server_AirDropRequestInteract(this,LocalPlayerUID);
            // 注意：不要在这里直接调用 TryStartInteract_Server，等待服务器回调状态同步
        }

        // -------------------------------------------------------------
        // 情况 B: 扫描中 (请求判定 / 解锁)
        // -------------------------------------------------------------
        // 只有被 Link 的人才能按 F 解锁
        if(CurrentState == EStationState::Scanning && InteractDeviceUtil::GetPlayerCharacterByPlayerUID(LocalPlayerUID) == LinkedPlayer)
        {   
            // 发送 RPC 请求：告诉服务器“我按 F 了，请判定我赢没赢”
            // 这里不需要传客户端计算的 Sector，防止作弊，服务器自己算
            // TODO: RpcComp.Server_RequestUnlock(this);
            InteractDeviceUtil::GetDeviceComponentByPlayerUID(LocalPlayerUID).Server_RequestUnlock(this, LocalPlayerUID);
        }

        
        // UInteractDeviceComponent_AS InteractionComponent = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        // ENetRole Role = ENetRole::ROLE_None;
        // if(LinkedPlayer != nullptr)
        // {
        //     Role = LinkedPlayer.GetLocalRole();
        // }
        // // Link互斥锁，防止有多人Link
        // if(bLINK ==  false && (Role != ENetRole::ROLE_AutonomousProxy)) return;

        // // 第一次交互
        // if(CurrentState == EStationState::Idle && LinkedPlayer == nullptr)
        // {
        //     TryStartInteract_Server(LocalPlayerUID);
        // }

        // // 进行扇区判定交互
        // if(CurrentState == EStationState::Scanning && InteractDeviceUtil::GetPlayerCharacterByPlayerUID(LocalPlayerUID) == LinkedPlayer)
        // {   
        //     TryUnlock();
        // }
    }
//#endregion

//#region 6.交互相关函数
    /** 尝试开始交互 */
    // protected void TryStartInteract_Server(int64 LocalPlayerUID)
    // {       
    //         if (CurrentState == EStationState::Sleep) 
    //         {
    //             // 可选：播放“拒绝/冷却中”音效
    //             return;
    //         }

    //         // 通过交互的UID去绑定Link玩家
    //         LinkedPlayer = InteractDeviceUtil::GetPlayerCharacterByPlayerUID(LocalPlayerUID);
    //         bLINK = false;
    //         if(!IsValid(LinkedPlayer))
    //         {
    //             UE_LOG(
    //                 n"LogNeonInteract", 
    //                 ELogVerbosity::Error, 
    //                 f"AInteractDeviceTriggerBase_AS::Input_Action LinkedPlayer Is Null");
    //             return;
    //         }
            
    //         // 再次检验LinkedPlayer的正确性
    //         bool bHasLinkedPlayer = false;
    //         for(auto Info : AllPlayerInformation)
    //             {
    //                 APlayerState PS = Info.PS; 
    //                 // 1. 判空 PlayerState
    //                 if(IsValid(PS))
    //                 {                        
    //                     // 2. 通过 State 拿到当前的 Pawn (Character)
    //                     APawn CurrentPawn = PS.GetPawn();
                        
    //                     // 3. 检查 Pawn 是否有效，并且是不是那个 LinkedPlayer
    //                     if(IsValid(CurrentPawn) && CurrentPawn == LinkedPlayer)
    //                     {
    //                         bHasLinkedPlayer = true;
    //                         break;
    //                     }
    //                 }
    //             }
            
    //         // TODO 计算设备与LinkPlayer的距离
    //         double DistSq = LinkedPlayer.GetActorLocation().Distance(this.GetActorLocation()) / 10;
    //         // UE_LOG(
    //         //     n"LogNeonInteract", 
    //         //     ELogVerbosity::Warning, 
    //         //     f"AInteractDeviceTriggerBase_AS::Input_Action bHasLocalPlayer:{bHasLinkedPlayer} Dis:{DistSq}");

    //         // 判定是否在要求区域内，若不在的话就将LinkPlyaer归空，返回
    //         if(DistSq < OuterRadius && CurrentState == EStationState::Idle && bHasLinkedPlayer)
    //         {
    //             //开始交互
    //             StartInteract();
    //         }
    //         else  
    //         {   
    //             LinkedPlayer = nullptr;
    //             bLINK = true;
    //             Warning(f"AInteractDeviceTriggerBase_AS::Input_Action: TriggerData.bCanTrigger Is False, PlayerUID={LocalPlayerUID}");
    //             return;
    //         }
    // }        
       
    /** 开始交互 */
    private void StartInteract()
    {
        if (AllPlayerInformation.Num() == 0) return;
        Log(FString("Interaction Started by: ") + LinkedPlayer.GetName());
        
        // 开始游戏逻辑
        CurrentSuccessCount = 0; // 重置成功计数
        StartScanning();
    }

    /** 结束交互 */
    private void EndInteract()
    {
        
    }

    private void StartScanning()
    {
        // if (!System::IsServer()) return;

        CurrentState = EStationState::Scanning;
        CurrentTimeLeft = MaxTime;

        
        // 记录旧的索引
        int OldSector = TargetSectorIndex;

        // 随机一个新的，但不能和旧的一样
        // 这样玩家必须移动鼠标/位置才能进行下一次交互，杜绝了原地连点
        do
        {
            TargetSectorIndex = Math::RandRange(0, NumSectors - 1);
        } 
        while (NumSectors > 1 && TargetSectorIndex == OldSector); 

       // 【关键 5】服务器自己也要刷新画面 (因为服务器不会触发自己的 OnRep)
        OnRep_CurrentState();
        OnRep_TargetSectorIndex();
    }

    private void TryUnlock()
    {   
        int PlayerSector = CalculatePlayerSectorIndex(LinkedPlayer);

        if (PlayerSector == TargetSectorIndex && CalculateTheDistanceToDetermine() && PlayTag == GameplayTags::InputTag_Interact_Device_F )
        {
            HandleSuccess();
        }
        else
        {
            HandleFailure();
        }
    }

    void HandleSuccess()
    {
        // if (!System::IsServer()) return;

        CurrentSuccessCount++;
        if(TargetSuccessCount == 0) return;
        
        // 判定是否达到目标解锁次数
        if (CurrentSuccessCount >= TargetSuccessCount)
        {   
            // 全部完成，进入解锁动画流程
            CurrentState = EStationState::Unlocking;
            // UpdateVisualState(); // 关闭投影，播放特效
            
            // 延迟调用最终开启
            System::SetTimer(this, FString("FinishUnlocking"), UnlockDuration, false);
            Log(FString("All Stages Cleared! Unlocking..."));
        }
        else
        {
            // 还没完，进入下一轮
            // 立即开始下一轮扫描
            StartScanning();
            UE_LOG(n"LogTemp", ELogVerbosity::Display, "曼波 当前解锁次数: " + CurrentSuccessCount);
            // 这里可以播放一个“阶段性成功”的音效/特效
        }
    }


    void HandleFailure()
    {
       // 扣除时间
        CurrentTimeLeft -= PenaltyTime;
        if (CurrentTimeLeft < 0) CurrentTimeLeft = 0;
        
        Log(FString("Wrong Sector! Penalty Applied."));
        UE_LOG(n"LogTemp",ELogVerbosity::Display,"哈基米");
        // UpdateRingUI();
        // TODO 更新倒计时UI组件
        // 可选：播放“错误”音效或震动
    }

//#endregion 

//#region 7.功能函数

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {   
        DrawDebugSectors();
        
        // -------------------------------------------------------------
        // 1. 服务器逻辑：维护玩家列表 (保持你原有的逻辑不变，只给服务器跑)
        // -------------------------------------------------------------
        if (System::IsServer())
        {
            if(AllPlayerInformation.Num() == 0)
            {
                RefreshPlayerCache();
            }
        }
        double DistSq = 0;

        UpdateClineInputBinding(DistSq);
         // 1. 获取本地控制器和 Pawn
        auto LocalST = InteractDeviceUtil::GetLocalPlayerState(GetWorld());
        if (!IsValid(LocalST)) return;
        auto LocalPawn = LocalST.GetPawn();
        if (!IsValid(LocalPawn)) return;

        //根据最近距离调整 Tick 频率 (性能优化) ---
        if (!CheackLocalCharacterIsLife())
        {
            // 没人活着，低频刷新
            if(GetActorTickInterval() != 0.5f) SetActorTickInterval(0.5f);
        }
        else
        {
            float NewInterval = 0.5f;
            if (DistSq < 160000.0) NewInterval = 0.0f;      
            else if (DistSq < 1000000.0) NewInterval = 0.1f; 

            if(GetActorTickInterval() != NewInterval) SetActorTickInterval(NewInterval);
        }
        if(CurTime < MaxTime && CurrentState == EStationState::Scanning)
        {
            CurTime +=DeltaSeconds;
            UpdateVisualState();
        }
        else if(CurTime > MaxTime && CurrentState == EStationState::Scanning)
        {
            // 全部完成，进入解锁动画流程
            CurrentState = EStationState::Unlocking;
            // UpdateVisualState(); // 关闭投影，播放特效
    
            // 延迟调用最终开启
            System::SetTimer(this, FString("FinishUnlocking"), UnlockDuration, false);
            Log(FString("All Stages Cleared! Unlocking..."));
        }

        // // 1. 缓存检查 (建议改用结构体数组 TArray<FPlayerInformation>)
        // if(AllPlayerInformation.Num() == 0)
        // {
        //     RefreshPlayerCache(); // 记得修改这个函数，让它填充 AllPlayerInformation
        //     if(AllPlayerInformation.Num() == 0) return;
        // }

        // double MinDistSquared = 1.0e20; // 记录全场最近距离
        // bool bHasAlivePlayer = false;   // 标记场上是否有活人

        // // 2. 使用索引遍历，以便我们能修改结构体里的布尔值
        // for(int i = 0; i < AllPlayerInformation.Num(); i++)
        // {
        //     // 获取结构体数据的引用 (或者是拷贝，取决于AS实现，用索引最稳)
        //     APlayerState PS = AllPlayerInformation[i].PS;

        //     // 校验 PlayerState
        //     if(!IsValid(PS)) continue;

        //     // 获取 Pawn
        //     APawn CurrentPawn = PS.GetPawn();

        //     // 只有当玩家“活着”才计算
        //     if(IsValid(CurrentPawn))
        //     {
        //         // --- A. 计算距离 ---
        //         double DistSq = CurrentPawn.GetActorLocation().Distance(this.GetActorLocation()) / 10;

        //         // 更新最近距离 (用于后续调整 Tick 频率)
        //         if(DistSq < MinDistSquared)
        //         {
        //             MinDistSquared = DistSq;
        //         }
        //         bHasAlivePlayer = true;
        //         // --- B. 处理交互逻辑 (进入范围) ---
        //         APlayerController LocalPC = Gameplay::GetPlayerController(0);
        //         UE_LOG(n"LogTemp", ELogVerbosity::Display, "曼波 当前解锁次数: " + PS);
        //         if(IsValid(LocalPC) && IsValid(LocalPC.PlayerState))
        //         {
        //             if(PS == LocalPC.PlayerState)
        //                 {
        //                     if(DistSq < OuterRadius)
        //                     {
        //                         // 检查 bIABind，如果已经绑定过，就不再执行了
        //                         if(AllPlayerInformation[i].bIABind == false)
        //                         {
        //                             // 获取配置
        //                             FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
                                    
        //                             if(Cfg.ID > 0) // 只有配置有效才执行
        //                             {
        //                                 // 1. 标记为已绑定 (锁住，防止下一帧重复进来)
        //                                 AllPlayerInformation[i].bIABind = true;

        //                                 // 2. 执行加载/绑定逻辑
        //                                 if(!Cfg.InteractTriggerAction.IsNull())
        //                                 {
        //                                     if(Cfg.InteractTriggerAction.IsPending())
        //                                     {
        //                                         // 异步加载
        //                                         Cfg.InteractTriggerAction.LoadAsync(FOnSoftObjectLoaded(this, n"OnTriggerIALoadedAndBind"));
        //                                     }
        //                                     else 
        //                                     {
        //                                         // 已加载，直接绑定
        //                                         OnTriggerIALoadedAndBind(Cfg.InteractTriggerAction.Get());
        //                                     }
        //                                 }
        //                             }
        //                             else
        //                             {
        //                                 // 如果配置无效，记录错误
        //                                 Error("DeviceConfig Invalid in Tick");
        //                                 AllPlayerInformation[i].bIABind = true; 
        //                             }
        //                         }
        //                     }
        //                     // C.处理离开逻辑
        //                     else 
        //                     {
        //                         // 如果需要解绑，在这里重置：
        //                         if (AllPlayerInformation[i].bIABind == true) 
        //                         { 
        //                             UnBindTriggerIA();
        //                             AllPlayerInformation[i].bIABind = false; 
        //                         }
        //                     }
        //                 }
        //             }
        //         }
               
        // }
    }

    void UpdateClineInputBinding(float &DistSq)
    {
        // 1. 获取本地控制器和 Pawn
        auto LocalST = InteractDeviceUtil::GetLocalPlayerState(GetWorld());
        if (!IsValid(LocalST)) return;
        auto LocalPawn = LocalST.GetPawn();
        if (!IsValid(LocalPawn)) return;

        // 2. 计算距离 (直接算，不依赖 PlayerState)
        DistSq = LocalPawn.GetActorLocation().Distance(this.GetActorLocation()) / 10;
        
        // 3. 判断逻辑
        bool bShouldBind = (DistSq < OuterRadius);

        // 4. 状态机：根据当前状态决定是绑定还是解绑
        if (bShouldBind && !bLocalInputBound)
        {
            // --- 进入范围：执行绑定 ---
            FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
            if(Cfg.ID > 0 && !Cfg.InteractTriggerAction.IsNull())
            {
                if(Cfg.InteractTriggerAction.IsPending())
                {
                    Cfg.InteractTriggerAction.LoadAsync(FOnSoftObjectLoaded(this, n"OnTriggerIALoadedAndBind"));
                }
                else 
                {
                    UE_LOG(n"LogTemp", ELogVerbosity::Display, "已经成功绑定权柄！");
                    OnTriggerIALoadedAndBind(Cfg.InteractTriggerAction.Get());
                }
                bLocalInputBound = true; // 标记为已绑定
            }
        }
        else if (!bShouldBind && bLocalInputBound)
            {
                // --- 离开范围：执行解绑 ---
                UE_LOG(n"LogTemp", ELogVerbosity::Display, "已经成功解除权柄！");
                UnBindTriggerIA();
                bLocalInputBound = false; // 标记为已解绑
            }
    }

    void UpdateTickRate(double ClosestDistSq)
        {
            float NewInterval = 0.0f;

            // 分级判定（这里用平方值，避免开根号）
            // 20米 (400) | 100米 (10000)
            
            if (ClosestDistSq < 120.0 * 120.0) 
            {
                // 第一级
                NewInterval = 0.0f;
            }
            else if (ClosestDistSq < 240.0 * 240.0)
            {
                // 第二级
                NewInterval = 0.1f;
            }
            else
            {
                // 第三级
                NewInterval = 0.5f;
            }

            // 只有当频率真的变了才去设置，避免重复调用引擎函数
            if (GetActorTickInterval() != NewInterval)
            {
                SetActorTickInterval(NewInterval);
            }
        }

    int CalculatePlayerSectorIndex(AActor Player)
    {
        if (NumSectors <= 0) return 0;
        FVector LocalPos = GetActorTransform().InverseTransformPosition(Player.GetActorLocation());
        float AngleRad = Math::Atan2(LocalPos.Y, LocalPos.X);
        float AngleDeg = Math::RadiansToDegrees(AngleRad);
        if (AngleDeg < 0) AngleDeg += 360.0f;
        float SectorSize = 360.0f / float(NumSectors);
        return Math::Clamp(int(AngleDeg / SectorSize), 0, NumSectors - 1);
    }

    double CalculatePlayerInstance(ALyraCharacter Character)
    {
        double DistSq = Character.GetActorLocation().Distance(this.GetActorLocation()) / 10;
        return DistSq;
    }

    bool CalculateTheDistanceToDetermine()
    {

        double DistSq = LinkedPlayer.GetActorLocation().Distance(this.GetActorLocation()) / 10;

        // 比较平方值，结果和比较距离是一模一样的，但性能更好
       if (DistSq > InnerRadius && DistSq < OuterRadius)
        {
           return true;
        }
        else
        {
           return false;
        }
    }

    void OnScanTimeout()
    {
        Log(FString("Time limit exceeded!"));
        EnterSleepState();
    }

        // 进入休眠/冷却状态
    void EnterSleepState()
    {
        CurrentState = EStationState::Sleep;
        LinkedPlayer = nullptr; // 断开连接
        CurrentCooldownTimer = CooldownTime;
        CurrentSuccessCount = 0; // 进度清零
        
        //UpdateVisualState();
        Log(FString("Device entered Sleep Mode. Cooldown: ") + CooldownTime);
    }

    UFUNCTION()
    void FinishUnlocking()
    {
        // 1. 服务器逻辑：改变状态、设置生成箱子的定时器
        // (因为 HandleSuccess 保证了这里只有服务器能进，所以不用再判断 System::IsServer)
        CurrentState = EStationState::Opened;
        Log(FString("DROP POD OPENED - Logic Terminated"));
        
        // 逻辑：延迟生成战利品箱 (这一步必须在服务器，因为要 SpawnActor)
        // System::SetTimer(this, FString("ForceSpawnLootBox"), 1.5f, false);
        LinkedPlayer = nullptr;

        // 2. 表现：通知所有人（包括服务器自己和客户端）让外壳掉下去
        Multicast_DetachAndFall(); 
    }

    // 新增一个多播函数，专门处理物理和视觉
    UFUNCTION(NetMulticast)
    void Multicast_DetachAndFall()
    {
        // 这一步所有端都会执行，客户端也能看到壳子掉下来了
        if(Weapon_storage_02 != nullptr)
        {
            Weapon_storage_02.DetachFromComponent(); 
            Weapon_storage_02.SetSimulatePhysics(true);
            Weapon_storage_02.SetNotifyRigidBodyCollision(true);
            
            // 可选：客户端可以顺便在这里播个音效
            // System::PlaySoundAtLocation(..., GetActorLocation(), ...);
        }
    }


    // UFUNCTION()
    // void ForceSpawnLootBox(UPrimitiveComponent HitComp, AActor OtherActor, UPrimitiveComponent OtherComp, FVector NormalImpulse, const FHitResult&in Hit)
    // {
    //     if (OtherActor == this) return;

    //     //Weapon_storage_02.OnComponentHit.Unbind(this, n"OnStorageHit");

 
    //     FRotator SpawnRot = Weapon_storage_02.GetWorldRotation();
    //     FVector SpawnLoc = FVector(-145270.0f,-60210.0f,100.0f);
    //     FTransform SpawnTransform = FTransform(SpawnRot, SpawnLoc, FVector(1.0f, 1.0f, 1.0f));
    //     if(HasAuthority())
    //     {
    //         Log(f"Has Auth");
    //     }
    //     else
    //     {
    //         Log(f"Client");
    //     }

    //     Weapon_storage_02.DestroyComponent();
    //     //BoxContain = Neon::CreateboxContainByID(this, 10006, SpawnTransform);
        
    //     Weapon_storage_02 = nullptr;
    //     Log(f"Storage Box hit ground -> Spawned new Loot Box!{BoxContain.GetActorLocation()}");
    // }

        // 重新设置状态
    void ResetToIdle()
    {
        // 如果已经是打开或锁定状态，就不回滚了
        if (CurrentState == EStationState::Opened || CurrentState == EStationState::Locked) return;

        CurrentState = EStationState::Idle;
        LinkedPlayer = nullptr;
        CurrentTimeLeft = 0;
        CurrentSuccessCount = 0;
        
    }

    bool CheackLocalCharacterIsLife()
    {
        auto LocalST = InteractDeviceUtil::GetLocalPlayerState(GetWorld());
        if (!IsValid(LocalST)) return false;
        auto LocalPawn = LocalST.GetPawn();
        if (!IsValid(LocalPawn)) return false;
        return true;
    }

    UFUNCTION()
    void UpdateVisualState()
    {
        if(TopRing == nullptr) return;

        UUserWidget UserWidget = TopRing.GetUserWidgetObject();

        if(UUserWidget == nullptr) return;

        UWidget FoundWidget = UserWidget.FindChildWidget(n"ImgProgressBar");
        UImage TargetImage = Cast<UImage>(FoundWidget);
        if (TargetImage != nullptr)
        {
            UMaterialInstanceDynamic DynMat = TargetImage.GetDynamicMaterial();
            if (DynMat != nullptr)
            {
                float TimeRate = CurTime / MaxTime;
                DynMat.SetScalarParameterValue(n"AnimateArcFill", TimeRate);
            }
        }
    }
//#endregion

//#region 8.调试绘制
     void DrawDebugSectors()
    {
        // if (System::IsServer()) return;
        // 1. 【抬高】基础高度，防止被模型遮挡
        float DebugHeight = 50.0f; 
        FVector Center = GetActorLocation() + FVector(0, 0, DebugHeight); 
        FVector Up = GetActorUpVector();     
        FVector Forward = GetActorForwardVector();
        FVector Right = GetActorRightVector();
        
        // 2. 将用于绘图的变换矩阵缩放强制重置为 1
        // 这样保证画出来的圆是正圆，不会被压扁
        Trans.SetScale3D(FVector(1.0, 1.0, 1.0));
        FMatrix DrawMatrix = Trans.ToMatrixWithScale(); 
        
        // 3. 计算半径
        float OuterRingRadiu = OuterRadius * 10;
        float InnerRingRadiu = InnerRadius * 10; 

        // InnerRadius 需要减去“缩放后的 Buffer”
        // 这里的 TriggerBuffer * ScaleFactor 保证了当物体变大时，圆环厚度也跟着变大

        // 2. 画外圈圆环 (红色)
        System::DrawDebugCircle(Center,OuterRingRadiu, 32, FLinearColor::Red, 0.0f, 1.0f, Forward, Right, false);

        // 3.画内圈圆环（蓝色）
        System::DrawDebugCircle(Center,InnerRingRadiu, 32, FLinearColor::Blue, 0.0f, 1.0f, Forward, Right, false);

    
        if (NumSectors <= 0) return;

        float AngleStep = 360.0f / float(NumSectors);

        // 3. 画分割线 (灰色，画短一点，以此区分边界)
        for (int i = 0; i < NumSectors; i++)
        {
            float CurrentAngle = AngleStep * i;
            FVector Dir = Forward.RotateAngleAxis(CurrentAngle, Up);
            // 只画 90% 长度，留点空隙
            FVector EndPos = Center + (Dir * (OuterRingRadiu));
            System::DrawDebugLine(Center, EndPos, FLinearColor::Gray, 0.0f, 1.0f);
        }

        // 4. 【核心】高亮目标扇区
        if (CurrentState == EStationState::Scanning)
        {
            // 计算角度
            float TargetStartAngle = TargetSectorIndex * AngleStep;
            float TargetEndAngle = (TargetSectorIndex + 1) * AngleStep;
            float TargetMidAngle = TargetStartAngle + (AngleStep * 0.5f);

            // 算出方向向量
            FVector DirStart = Forward.RotateAngleAxis(TargetStartAngle, Up);
            FVector DirEnd = Forward.RotateAngleAxis(TargetEndAngle, Up);
            FVector DirMid = Forward.RotateAngleAxis(TargetMidAngle, Up);

            // A. 画边界 (绿色，加粗，比普通线长一点，以此突出)
            System::DrawDebugLine(Center, Center + (DirStart * (OuterRingRadiu)), FLinearColor::Green, 0.0f, 5.0f);
            System::DrawDebugLine(Center, Center + (DirEnd * (OuterRingRadiu)), FLinearColor::Green, 0.0f, 5.0f);

            // B. 【新增】画中心指示线 (一条黄线直指目标区域中心，绝对醒目)
            FVector MidPos = Center + (DirMid * (OuterRingRadiu));
            System::DrawDebugLine(Center, MidPos, FLinearColor::Yellow, 0.0f, 3.0f);
            
            // C. 【新增】画个球在目标中心
            System::DrawDebugSphere(MidPos, 15.0f, 12, FLinearColor::Yellow, 0.0f, 1.0f);

            // D. 【新增】直接写文字
            System::DrawDebugString(MidPos + FVector(0,0,20), "GOAL", nullptr, FLinearColor::Yellow, 0.0f);

            // 5. 玩家连线判定
            if (LinkedPlayer != nullptr)
            {
                // 玩家位置也要抬高一点，方便看
                FVector PlayerPos = LinkedPlayer.GetActorLocation() + FVector(0,0,DebugHeight);
                int PlayerSector = CalculatePlayerSectorIndex(LinkedPlayer);
                
                // 判断对错
                bool bIsCorrect = (PlayerSector == TargetSectorIndex && CalculateTheDistanceToDetermine());
                FLinearColor LineColor = bIsCorrect ? FLinearColor::Green : FLinearColor::Red;
                FString StatusText = bIsCorrect ? "CORRECT!" : "WRONG AREA";

                // 画线：中心 -> 玩家
                System::DrawDebugLine(Center, PlayerPos, LineColor, 0.0f, 2.0f);
                
                // 玩家头顶文字
                System::DrawDebugString(PlayerPos + FVector(0,0,50), StatusText, nullptr, LineColor, 0.0f);
            }
        }
    }
//#endregion


//#region 9.服务器RPC
void Server_ExecuteInteract(ALyraCharacter Player)
{
    // 1. 安全检查：必须是服务器
        if (!System::IsServer()) return;

        RefreshPlayerCache();

        // 2. 状态检查：如果是 Sleep 状态（冷却中），拒绝交互 [cite: 70]
        if (CurrentState == EStationState::Sleep) 
        {
            return;
        }

        // 3. 互斥检查：如果已经有人连着了，且不是当前请求的人，拒绝
        if (LinkedPlayer != nullptr && LinkedPlayer != Player)
        {
            return;
        }

        // 4. 绑定玩家 [cite: 71]
        // 先暂时绑定，用于计算距离，如果距离不合法后面会清空
        LinkedPlayer = Player;
        bLINK = false; //  锁住

        // 5. 验证玩家有效性
        if(!IsValid(LinkedPlayer))
        {
            LinkedPlayer = nullptr;
            bLINK = true;
            return;
        }

        // 6. 距离验证 (防作弊核心) [cite: 78]
        // 计算玩家和设备的距离 / 10 (保持和你原代码一致的单位)
        double DistSq = LinkedPlayer.GetActorLocation().Distance(this.GetActorLocation()) / 10;
        
        // 7. 最终判定 
        if(DistSq < OuterRadius && CurrentState == EStationState::Idle)
        {
            // 距离合法，状态合法 -> 正式开始
            StartInteract(); // [cite: 82]
            Log(f"Server: Interaction Approved for {LinkedPlayer.GetName()}，哇库Net:{GetWorld().GetNetMode()}");
        }
        else  
        {   
            // 验证失败（可能是外挂改了坐标，或者是网络延迟导致的误操作）
            // 恢复空闲状态
            LinkedPlayer = nullptr; // [cite: 81]
            bLINK = true;           // [cite: 82]
            Warning(f"Server: Interaction Denied. Dist:{DistSq} / Radius:{OuterRadius}");
        }
}

void Server_ExecuteUnlock(ALyraCharacter Player)
{
    // 1. 只有服务器能裁决
    if (!System::IsServer()) return;

    // 2. 只有当前连接的玩家能解锁
    if (Player != LinkedPlayer) return;

    // 3. 必须在扫描状态下
    if (CurrentState != EStationState::Scanning) return;

    // 4. 【关键】服务器亲自计算！
    // 之前是在客户端算的，现在服务器拿 Link 玩家的位置自己算一遍
    int ServerCalculatedSector = CalculatePlayerSectorIndex(LinkedPlayer); // [cite: 135]
    
    // 5. 判定逻辑 (原 TryUnlock 的逻辑)
    // 检查扇区是否匹配 + 距离是否合适 + 玩法Tag是否正确
    bool bSectorCorrect = (ServerCalculatedSector == TargetSectorIndex);
    bool bDistCorrect = CalculateTheDistanceToDetermine(); // 这个函数内部用的就是 LinkedPlayer [cite: 139]
    bool bTagCorrect = (PlayTag == GameplayTags::InputTag_Interact_Device_F); // [cite: 91]

    if (bSectorCorrect && bDistCorrect && bTagCorrect)
    {
        // 赢了 -> 调用原有的成功函数 (里面会自动 StartScanning 开启下一轮)
        HandleSuccess(); 
    }
    else
    {
        // 输了 -> 扣时间
        HandleFailure(); 
    }
}
//#endregion


}