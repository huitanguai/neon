
/**
 * ANeonSmartBridge
 * 
 * 专门用于管理智能链接（NeonNavLinkProxyBase）的 Actor，
 * 用于实现移动桥梁或动态连接处的导航。
 * 
 * 使用方法:
 * 1. 放置在关卡中。
 * 2. 设置 BridgeMesh 的视觉模型。
 * 3. 使用 SetNavigationState(true/false) 控制连通性。
 */
class ANeonSmartBridge : AActor
{
    // 桥梁的视觉网格
    UPROPERTY(DefaultComponent, RootComponent)
    UStaticMeshComponent BridgeMesh;

    // 绑定的导航链接代理（手动在场景中关联）
    UPROPERTY(EditInstanceOnly, Category = "Neon|Navigation")
    TArray<ANeonNavLinkProxyBase> BoundNavLinks;

    // 初始是否连通
    UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
    bool bStartEnabled = false;

    // 运行时初始覆盖 Transform
    UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
    bool bOverrideStartTransform = false;

    UPROPERTY(EditAnywhere, Category = "Neon|Navigation", meta=(EditCondition="bOverrideStartTransform"))
    FTransform StartRelativeTransform;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if (bOverrideStartTransform)
        {
            AddActorLocalTransform(StartRelativeTransform);
        }

        // 应用初始连接状态
        SetNavigationState(bStartEnabled);
    }

    UFUNCTION(BlueprintOverride)
    void ConstructionScript()
    {
#if EDITOR
        ConfigureBoundLinks();
#endif
    }

#if EDITOR
    /**
     * 配置绑定的 Link 代理。
     * 将 SimpleLink 数据“消费”进 SmartLink，以确保：
     * 1. 静态烘焙时不生成不可控的 SimpleLink。
     * 2. 运行时完全由 SmartLink 控制。
     */
    void ConfigureBoundLinks()
    {
        for (ANeonNavLinkProxyBase Link : BoundNavLinks)
        {
            if (Link == nullptr) continue;
            
            // 策略：始终执行 Copy 和 Relevant。然后尝试清空 PointLinks。
            
            // 1. 复制点数据到 SmartLink (覆盖)
            NeonNavigation::NavLinkCopyEndPointsFromSimpleLink(Link);
            
            // 2. 启用 SmartLink 逻辑
            Link.SetSmartLinkRelevant(true);
            
            // 3. 清空 Simple Link 防止静态烘焙
            // 如果我们不清空，NavMesh 会生成双重链接（一条 Static，一条 Smart）。
            // 只要 Link 身上保留有 PointLinks，Recast 就会生成 Static Link。
            // 使用 SetPointLinks 清空。
            TArray<FNavigationLink> EmptyLinks;
            Link.SetPointLinks(EmptyLinks);
        }
    }
#endif

    /**
     * 设置桥梁的导航连通性。
     * @param bEnabled true 允许通行，false 阻断。
     */
    UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
    void SetNavigationState(bool bEnabled)
    {
        for (ANeonNavLinkProxyBase Link : BoundNavLinks)
        {
            if (Link != nullptr)
            {
                Link.SetSmartLinkEnabled(bEnabled);
            }
        }
    }

    /**
     * 获取当前导航状态。
     */
    UFUNCTION(BlueprintPure, Category = "Neon|Navigation")
    bool GetNavigationState() const
    {
        for (ANeonNavLinkProxyBase Link : BoundNavLinks)
        {
            if (Link != nullptr)
            {
                return Link.IsSmartLinkEnabled();
            }
        }
        return false;
    }

    /**
     * 切换当前导航状态
     */
    UFUNCTION(BlueprintCallable, Category = "Neon|Navigation")
    void ToggleNavigationState()
    {
        bool bCurrent = GetNavigationState();
        SetNavigationState(!bCurrent);
    }

    // ===================================
    // TEST & DEBUGGING
    // ===================================
    
    UPROPERTY(EditAnywhere, Category = "Neon|Test")
    bool bEnableTestRotation = false;
    
    // 延迟多久开始测试（秒）
    UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestRotation"))
    float TestStartDelay = 2.0f;
    
    // 旋转速度 (度/秒)
    UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestRotation"))
    float TestRotationSpeed = 45.0f;
    
    // 旋转角度 (相对 Yaw)
    UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestRotation"))
    float TestRotationAngle = 90.0f; 
    
    // 状态切换间隔时间，例如到达终点停顿多久（秒）
    UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestRotation"))
    float TestPauseInterval = 2.0f;

    // 测试时是否自动切换导航连通性（连接时开，断开时关）
    UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestRotation"))
    bool bTestAutoToggleNav = true;    

    // Internal Test State
    private float TestTimeAccumulator = 0.f;
    private int TestState = 0; // 0: StartDelay, 1: Inspecting(0->Angle), 2: PauseAtAngle, 3: Returning(Angle->0), 4: PauseAtZero
    private FRotator InitialRotation;
    private float CurrentYawOffset = 0.f;

    default PrimaryActorTick.bStartWithTickEnabled = true;

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if (!bEnableTestRotation) return;

        TestTimeAccumulator += DeltaSeconds;

        switch (TestState)
        {
            case 0: // Start Delay
                if (TestTimeAccumulator >= TestStartDelay)
                {
                    TestState = 1; // Start Rotating Out
                    TestTimeAccumulator = 0.f;
                    InitialRotation = BridgeMesh.RelativeRotation;
                    
                    // User Request: Do NOT toggle here. Wait until arrived.
                    // if (bTestAutoToggleNav) 
                    // {
                    //    if (GetNavigationState()) ToggleNavigationState();
                    // }
                }
                break;

            case 1: // Rotating Out (0 -> Angle)
                {
                    float Goal = TestRotationAngle;
                    float Diff = Goal - CurrentYawOffset;
                    float Step = TestRotationSpeed * DeltaSeconds;
                    
                    if (Math::Abs(Diff) <= Step)
                    {
                        CurrentYawOffset = Goal;
                        TestState = 2; // Arrived -> Pause
                        TestTimeAccumulator = 0.f;
                        
                        // Arrived at Target Angle (e.g. Open/Disconnected) -> Toggle
                        if (bTestAutoToggleNav) ToggleNavigationState();
                    }
                    else
                    {
                        CurrentYawOffset += Math::Sign(Diff) * Step;
                    }
                    
                    UpdateBridgeRotation();
                }
                break;

            case 2: // Pause at Angle (Open/Disconnected)
                if (TestTimeAccumulator >= TestPauseInterval)
                {
                    TestState = 3; // Start Rotating Back
                    TestTimeAccumulator = 0.f;
                }
                break;

            case 3: // Rotating In (Angle -> 0)
                {
                    float Goal = 0.f;
                    float Diff = Goal - CurrentYawOffset;
                    float Step = TestRotationSpeed * DeltaSeconds;
                    
                    if (Math::Abs(Diff) <= Step)
                    {
                        CurrentYawOffset = Goal;
                        TestState = 4; // Arrived -> Pause (Connected)
                        TestTimeAccumulator = 0.f;
                        
                        // Arrived at Origin (Connected) -> Toggle
                        if (bTestAutoToggleNav) ToggleNavigationState();
                    }
                    else
                    {
                        CurrentYawOffset += Math::Sign(Diff) * Step;
                    }
                    
                    UpdateBridgeRotation();
                }
                break;

            case 4: // Pause at Zero (Closed/Connected)
                if (TestTimeAccumulator >= TestPauseInterval)
                {
                    TestState = 1; // Restart Cycle
                    TestTimeAccumulator = 0.f;
                    
                    // Do NOT toggle here.
                }
                break;
        }
    }

    void UpdateBridgeRotation()
    {
        FRotator NewRot = InitialRotation;
        NewRot.Yaw += CurrentYawOffset;
        BridgeMesh.SetRelativeRotation(NewRot);
    }
}
