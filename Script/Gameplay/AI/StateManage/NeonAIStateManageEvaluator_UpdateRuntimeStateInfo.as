UCLASS(meta = (DisplayName = "Runtime State Info Evaluator", Category = "NeonAI|StateManage"))
class UNeonAIStateManageEvaluator_UpdateRuntimeStateInfo : UNeonAIStateTreeEvaluatorBlueprintBase
{

    
    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    // 配置资产中指定的默认行为状态
    UPROPERTY(EditAnywhere, DisplayName = "配置默认行为状态", Category = "Context")
    FNeonAIBehaviorStateDescription ConfigDefaultBehaviorState;

    UPROPERTY(VisibleAnywhere, DisplayName = "生命状态")
    ENeonAILifeCycleState LifeCycleState;

    UPROPERTY(VisibleAnywhere, DisplayName = "异常状态")
    ENeonAIAbnormalState AbnormalState;

    UPROPERTY(VisibleAnywhere, DisplayName = "失控状态")
    ENeonAIOutOfLogicControlState OutOfLogicControlState;

    // 怪物生成时设置的覆盖默认行为状态，优先级更高
    UPROPERTY(VisibleAnywhere, DisplayName = "覆盖默认行为状态")
    ENeonAIBehaviorState OverrideDefaultBehaviorState = ENeonAIBehaviorState::Max;

    // 最终使用的默认行为状态
    UPROPERTY(VisibleAnywhere, DisplayName = "最终默认行为状态")
    ENeonAIBehaviorState FinalDefaultBehaviorState = ENeonAIBehaviorState::Max;

    // 巡逻行为策略
    UPROPERTY(VisibleAnywhere, DisplayName = "巡逻行为策略")
    ENeonAIPatrolBehaviorStrategy PatrolBehaviorStrategy = ENeonAIPatrolBehaviorStrategy::Default;

    // 战斗行为策略
    UPROPERTY(VisibleAnywhere, DisplayName = "战斗行为策略")
    ENeonAICombatBehaviorStrategy CombatBehaviorStrategy = ENeonAICombatBehaviorStrategy::Default;

    // 击杀该怪物的武器实例（只接受 UNeonShootWeaponInstance 类型）
    UPROPERTY(VisibleAnywhere, DisplayName = "击杀武器", Category = "Death Info")
    UNeonShootWeaponInstance KillWeapon;

    // 死亡消息标签（在TreeStart中初始化）
    private FGameplayTag DeathMessageTag;

    // 事件监听句柄
    private FGameplayMessageListenerHandle DeathMessageListenerHandle;

    UFUNCTION(BlueprintOverride)
    void TreeStart()
    {
        // 初始化死亡消息标签
        DeathMessageTag = FGameplayTag::RequestGameplayTag(n"Event.Task.KillMonster");

        UpdateRuntimeStateInfo(true);
        RegisterDeathMessageListener();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        UpdateRuntimeStateInfo(false);
    }

    UFUNCTION(BlueprintOverride)
    void TreeStop()
    {
        UnregisterDeathMessageListener();
    }

    //    注册死亡消息监听
    void RegisterDeathMessageListener()
    {
        if (!IsValid(AICharacter))
            return;

        // 使用 UGameplayMessageSubsystem 注册监听器
        DeathMessageListenerHandle = UGameplayMessageSubsystem::Get().RegisterListener(
            DeathMessageTag,                    // 要监听的频道（已在TreeStart中初始化）
            this,                               // 监听器对象
            n"OnGameplayMessageReceived",       // 回调方法名
            FLyraLocationActorBaseParam()       // 消息类型实例
        );
    }

    // 取消死亡消息监听
    void UnregisterDeathMessageListener()
    {
        // 注销监听器
        DeathMessageListenerHandle.Unregister();
    }

    // 死亡消息回调处理（必须定义为 UFUNCTION）
    UFUNCTION()
    void OnGameplayMessageReceived(FGameplayTag Channel, FLyraLocationActorBaseParam InMessage)
    {
        // 检查是否是死亡消息
        if (!Channel.MatchesTag(DeathMessageTag))
            return;

        // 检查死亡的是否是当前 AI 角色
        if (!IsValid(AICharacter))
            return;

        if (InMessage.ActorTarget != AICharacter)
            return;

        // 从 DamageContext 的 DamageCausersAddtional 中获取武器实例
        // 注意：DamageCausersAddtional 是单个 TWeakObjectPtr<UObject>，不是数组
        const FNeonDamageContext& DamageContext = InMessage.DamageContext;
        
        UObject CauserObj = DamageContext.DamageCausersAddtional;
        if (IsValid(CauserObj))
        {
            // 尝试转换为 UNeonShootWeaponInstance
            UNeonShootWeaponInstance WeaponInstance = Cast<UNeonShootWeaponInstance>(CauserObj);
            if (IsValid(WeaponInstance))
            {
                KillWeapon = WeaponInstance;
                
                // 输出调试信息
                LogDisplay(f"AI {AICharacter.GetName()} 被武器 {WeaponInstance.GetName()} 击杀");
            }
        }

    }

    void UpdateRuntimeStateInfo(bool bEntering)
    {
        if (IsValid(AICharacter))
        {
            auto AIStateManageComponent = AICharacter.GetAIStateManageComponent();
            if (IsValid(AIStateManageComponent))
            {
                LifeCycleState = AIStateManageComponent.GetLifeCycleState();
                AbnormalState = AIStateManageComponent.GetAbnormalState();
                OutOfLogicControlState = AIStateManageComponent.GetOutOfLogicControlState();

                //if (bEntering)
                {
                    const bool bHasOverrideBehaviorState = AIStateManageComponent.GetOverrideBehaviorStateInfo().bOverride;
                    if (bHasOverrideBehaviorState)
                    {
                        OverrideDefaultBehaviorState = AIStateManageComponent.GetOverrideBehaviorStateInfo().BehaviorStateDesc.BehaviorState;
                        FinalDefaultBehaviorState = OverrideDefaultBehaviorState;
                        PatrolBehaviorStrategy = AIStateManageComponent.GetOverrideBehaviorStateInfo().BehaviorStateDesc.PatrolBehaviorStrategy;
                        CombatBehaviorStrategy = AIStateManageComponent.GetOverrideBehaviorStateInfo().BehaviorStateDesc.CombatBehaviorStrategy;
                    } else {
                        FinalDefaultBehaviorState = ConfigDefaultBehaviorState.BehaviorState;
                        OverrideDefaultBehaviorState = ENeonAIBehaviorState::Max;
                        PatrolBehaviorStrategy = ConfigDefaultBehaviorState.PatrolBehaviorStrategy;
                        CombatBehaviorStrategy = ConfigDefaultBehaviorState.CombatBehaviorStrategy;
                    }
                }
            }
        }
    }
    
}