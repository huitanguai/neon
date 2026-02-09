UCLASS(meta = (DisplayName = "Update Hatred Status", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_UpdateHatredStatus : UNeonAIStateTreeTaskBlueprintBase
{
    default bShouldStateChangeOnReselect = true;
    default bShouldCopyBoundPropertiesOnTick = true;
    default bShouldCallTickOnlyOnEvents = false;
    default bShouldCopyBoundPropertiesOnExitState = false;

#if EDITOR
#if EDITORONLY_DATA
    default bConsideredForCompletion = false;
    default bCanEditConsideredForCompletion = false;
#endif
#endif

    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    // 敌人目标
    UPROPERTY(VisibleAnywhere, DisplayName = "敌人目标")
    TObjectPtr<AActor> HatredTargetActor;

    // 敌人目标位置
    UPROPERTY(VisibleAnywhere, DisplayName = "敌人目标位置")
    FVector HatredTargetLocation;
    default HatredTargetLocation = NeonAI::GetInvalidLocation();

    // 敌人是否存在
    UPROPERTY(VisibleAnywhere, DisplayName = "敌人是否存在")
    bool bFoundEnemyRef;

    // 敌人丢失检测模式
    UPROPERTY(VisibleAnywhere, DisplayName = "敌人被检测到的模式")
    ENeonAIEnemyDetectionMode EnemyDetectedMode = ENeonAIEnemyDetectionMode::None;

    // 敌人丢失时间累积
    UPROPERTY(VisibleAnywhere, DisplayName = "敌人丢失时间累积")
    float LostEnemyTimeAccumulation = 0.f;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        UpdateHatredInfo(0.f);
    }

    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
        UpdateHatredInfo(DeltaTime);
    }

    void UpdateHatredInfo(float DeltaTime)
    {
        if (IsValid(AICharacter))
        {
            ANeonAIController AIController = Cast<ANeonAIController>(AICharacter.GetController());
            if (IsValid(AIController))
            {
                const UNeonAIHatredComponent HatredComponent = AIController.GetAIHatredComponent();
                if (IsValid(HatredComponent))
                {
                    auto HighestHatredScoreTarget = HatredComponent.GetHighestHatredScoreTarget();
                    bool bNewFoundEnemyRef = HighestHatredScoreTarget.EnemyDetectionMode >= ENeonAIEnemyDetectionMode::Perceived;
                    if (bNewFoundEnemyRef != bFoundEnemyRef)
                    {
                        bFoundEnemyRef = bNewFoundEnemyRef;
                        LostEnemyTimeAccumulation = 0.f;
                    }
                    else if (!bNewFoundEnemyRef)
                    {
                        LostEnemyTimeAccumulation += DeltaTime;
                    }

                    if (bNewFoundEnemyRef)
                    {
                        HatredTargetActor = HighestHatredScoreTarget.TargetActor;
                        HatredTargetLocation = HighestHatredScoreTarget.TargetLocation;
                        EnemyDetectedMode = HighestHatredScoreTarget.EnemyDetectionMode;
                    }
                    else
                    {
                        HatredTargetActor = nullptr;
                        HatredTargetLocation = NeonAI::GetInvalidLocation();
                        EnemyDetectedMode = ENeonAIEnemyDetectionMode::None;
                    }
                }
            }
        }
    }
}