
/**
 * ANeonSmartGate
 * 
 * 动态导航阻挡门 Actor。
 * 用于可破坏墙壁或隐形门场景。
 * 包含一个 NavModifierComponent 用于控制导航通行性。
 */
/**
 * ANeonSmartGate
 * 
 * 动态导航阻挡门 Actor (AngelScript 扩展).
 * 继承自 C++ 基类 ANeonDynamicNavModifierActor。
 * 
 * 核心逻辑（导航阻挡、Mesh碰撞控制）已移至 C++ 基类。
 * 此脚本目前主要保留测试逻辑。
 */
class ANeonSmartGate : ANeonTaskDynamicNavModifierActor
{
    default MeshComponent.bCanEverAffectNavigation = false;
    // ===================================
    // TEST & DEBUGGING
    // ===================================
    
    UPROPERTY(EditAnywhere, Category = "Neon|Test")
    bool bEnableTestCycle = false;

    // 延迟多久开始测试（秒）
    UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestCycle"))
    float TestStartDelay = 2.0f;
    
    // 状态切换间隔时间（秒）
    UPROPERTY(EditAnywhere, Category = "Neon|Test", meta = (EditCondition = "bEnableTestCycle"))
    float TestSwitchInterval = 3.0f;

    private float TestTimeAccumulator = 0.f;
    private int TestState = 0; // 0: StartDelay, 1: Loop

    default PrimaryActorTick.bStartWithTickEnabled = true;

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if (!bEnableTestCycle) return;

        TestTimeAccumulator += DeltaSeconds;

        switch (TestState)
        {
            case 0: // Start Delay
                if (TestTimeAccumulator >= TestStartDelay)
                {
                    TestState = 1; 
                    TestTimeAccumulator = 0.f;
                    TogglePassage(); // Call C++ Base Function
                }
                break;
            
            case 1: // Interval Check
                if (TestTimeAccumulator >= TestSwitchInterval)
                {
                    TestTimeAccumulator = 0.f;
                    TogglePassage(); // Call C++ Base Function
                }
                break;
        }
    }
}
