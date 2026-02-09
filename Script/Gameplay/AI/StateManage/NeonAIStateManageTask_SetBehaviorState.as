const FName MovementPatternKeyName = n"CurrentBehaviorMovementPattern";

// 状态树蓝图节点的绑定逻辑需要在蓝图虚拟机中进行，如果AS文件为了提升性能，以C++的形式编译，可能会导致相关逻辑全部失效
UCLASS(meta = (DisplayName = "Set Behavior State", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_SetBehaviorState : UNeonAIStateTreeTaskBlueprintBase
{
    default bShouldStateChangeOnReselect = false;
    default bShouldCopyBoundPropertiesOnTick = false;
    default bShouldCallTickOnlyOnEvents = false;
    default bShouldCopyBoundPropertiesOnExitState = false;

#if EDITOR
// TODO: 论坛显示支持当前标识符，实际想要使用还需要额外包裹一层
#if EDITORONLY_DATA
    default bConsideredForCompletion = false;
    default bCanEditConsideredForCompletion = false;
#endif
#endif

    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    UPROPERTY(EditAnywhere)
    ENeonAIBehaviorState TargetBehaviorState;

    UPROPERTY(EditAnywhere)
    FNeonAIBehaviorStateBasicInfo TargetBehaviorStateBasicInfo;

    UPROPERTY(NotEditable)
    bool bIsActive = false;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        bIsActive = true;
        if (IsValid(AICharacter))
        {
            auto AIStateManageComponent = AICharacter.GetAIStateManageComponent();
            if (IsValid(AIStateManageComponent) && TargetBehaviorState != ENeonAIBehaviorState::Max)
            {
                AIStateManageComponent.SwitchToBehaviorState(TargetBehaviorState);
            }

            if (IsValid(AICharacter.GetController()))
            {
                UNeonAIBehaviorTreeBaseComponent BSC = AICharacter.GetController().GetComponentByClass(UNeonAIBehaviorTreeBaseComponent);
                if (IsValid(BSC))
                {
                    // 设置是否要启用行为LOD的更新逻辑
                    BSC.SetEnableLODUpdate(TargetBehaviorStateBasicInfo.bEnableLODConfig);
                }
            }

            SetMovementPattern();

            SetBehaviorState();
        }
        // 默认先不自动结束，需要等待其他Task或者Transition进行切换
        // 该节点可能要等待软指针引用加载
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        bIsActive = false;
    }

    void SetBehaviorState()
    {
        if (!IsValid(AICharacter))
        {
            return;
        }
        FGameplayTag TargetBehaviorStateTag = TargetBehaviorStateBasicInfo.Behavior;
        AAIController AIController = Cast<AAIController>(AICharacter.GetController());
        if (IsValid(AIController) && TargetBehaviorStateTag.IsValid())
        {
            UBlackboardComponent BlackboardComponent = AIController.Blackboard;
            if (IsValid(BlackboardComponent))
            {
                FName BehaviorTypeKeyName = UNeonAIBehaviorSettings::Get().BehaviorStateKeyName;
                FGameplayTagContainer BehaviorTypeTags;
                BehaviorTypeTags.AddTag(TargetBehaviorStateTag);
                GameplayBehavior::SetValueAsGameplayTagForBlackboardComp(BlackboardComponent, BehaviorTypeKeyName, BehaviorTypeTags);
            }

            ANeonAIController NeonAIController = Cast<ANeonAIController>(AIController);
            if (IsValid(NeonAIController))
            {
                NeonAIController.SetBehaviorTag(TargetBehaviorStateTag);
            }

            TSoftObjectPtr<UBehaviorTree> UseBehaviorTree = GetUseBehaviorTree();
            if (!UseBehaviorTree.IsNull())
            {
                UseBehaviorTree.LoadAsync(FOnSoftObjectLoaded(this, n"OnBehaviorSubTreeLoaded"));
            }
        }
    }

    TSoftObjectPtr<UBehaviorTree> GetUseBehaviorTree()
    {
        if (TargetBehaviorStateBasicInfo.bEnableLODConfig)
        {
            int32 MassLOD = AICharacter.GetMassLOD();

            if (MassLOD <= 0)
            {
                return TargetBehaviorStateBasicInfo.BehaviorSubTree;
            }
            else
            {
                // 获取对应LOD的行为树
                for (FNeonAIBehaviorStateLODConfig LODConfig : TargetBehaviorStateBasicInfo.LODConfigs)
                {
                    if (LODConfig.LOD == MassLOD)
                    {
                        return LODConfig.BehaviorSubTree;
                    }
                }
            }
        }
 
        return TargetBehaviorStateBasicInfo.BehaviorSubTree;
    }

    UFUNCTION()
    void OnBehaviorSubTreeLoaded(UObject LoadedObject)
    {
        if (!bIsActive)
        {
            return;
        }
        // TODO: 校验节点是否已经退出
        UBehaviorTree SubBehaviorTree = Cast<UBehaviorTree>(LoadedObject);
        if (!IsValid(AICharacter) || !IsValid(SubBehaviorTree))
        {
            return;
        }

        AAIController AIController = Cast<AAIController>(AICharacter.GetController());
        if (IsValid(AIController))
        {
            UBehaviorTreeComponent BehaviorTreeComponent = AIController.GetComponentByClass(UBehaviorTreeComponent);
            if (IsValid(BehaviorTreeComponent))
            {
                BehaviorTreeComponent.SetDynamicSubtree(TargetBehaviorStateBasicInfo.Behavior, SubBehaviorTree);
            }
        }
    }

    // @brief 设置行为状态对应的MovementPattern
    // 状态的切换到行为树切换的响应，是要等待一帧，到下帧才会执行
    // 为了处理时序问题，保证移动模式的切换可控，不再直接修改移动模式，而是缓存到黑板中
    // 等待行为树子树分支上的ChangeMovePattern修改
    void SetMovementPattern()
    {
        if (!IsValid(AICharacter))
        {
            return;
        }

        AAIController AIController = Cast<AAIController>(AICharacter.GetController());
        if (!IsValid(AIController))
        {
            return;
        }

        UBlackboardComponent BlackboardComponent = AIController.Blackboard;
        if (!IsValid(BlackboardComponent))
        {
            return;
        }

        UNeonAICharacterMovementComponent NeonAIMovementComponent = Cast<UNeonAICharacterMovementComponent>(AICharacter.GetMovementComponent());
        if (!IsValid(NeonAIMovementComponent))
        {
            return;
        }

        BlackboardComponent.ClearValue(MovementPatternKeyName);

        float TotalMovementPatternWeight = 0;
        for (const auto& MovementPattern : TargetBehaviorStateBasicInfo.MovementPatterns)
        {
            TotalMovementPatternWeight += MovementPattern.Weight;
        }

        float RandomMovementPatternWeight = Math::FRand() * TotalMovementPatternWeight;
        for (const auto& MovementPattern : TargetBehaviorStateBasicInfo.MovementPatterns)
        {
            RandomMovementPatternWeight -= MovementPattern.Weight;
            if (!MovementPattern.MovementPattern.IsNone() && RandomMovementPatternWeight <= 0)
            {
                const FName MovementPatternName = MovementPattern.MovementPattern;
                BlackboardComponent.SetValueAsName(MovementPatternKeyName, MovementPatternName);
                Log(f"AICharacter {AICharacter.GetName()} 设置行为状态 {TargetBehaviorStateBasicInfo.Behavior.GetTagName()} 的移动模式为 {MovementPatternName}");
                break;
            }
        }
    }
}