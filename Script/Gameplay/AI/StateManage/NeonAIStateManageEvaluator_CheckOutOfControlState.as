UCLASS(Meta = (DisplayName = "Check Out Of Control State", Category = "NeonAI|StateManage"))
class UNeonAIStateManageEvaluator_CheckOutOfControlState : UNeonAIStateTreeEvaluatorBlueprintBase
{
    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    UPROPERTY(EditAnywhere, DisplayName = "检查频率")
    float32 TickInterval = 1.f;

    UPROPERTY(EditAnywhere, DisplayName = "检查频率随机偏差")
    float32 TickIntervalRandomDeviation = 0.2f;

    UPROPERTY(NotVisible)
    float64 NextCheckTime = 1.f;

    UPROPERTY(EditAnywhere, Category = "脱离导航", DisplayName = "是否过滤掉Falling状态")
    bool bFilterFallingState = true;

    UPROPERTY(EditAnywhere, Category = "脱离导航", DisplayName = "停滞检测距离阈值", Meta = (ToolTip = "判断是否停滞的距离阈值（厘米）"))
    float32 StuckCheckThreshold = 10.f;

    UPROPERTY(EditAnywhere, Category = "脱离导航", DisplayName = "脱离导航停滞检测时间阈值", Meta = (ToolTip = "判断是否脱离导航停滞的时间阈值（秒）"))
    float32 LostNavStuckTimeThreshold = 2.f;

    UPROPERTY(EditAnywhere, Category = "脱离导航", DisplayName = "脱离导航停滞检测事件间隔", Meta = (ToolTip = "判断是否脱离导航停滞的时间阈值（秒）"))
    float32 LostNavEventInterval = 5.f;

    UPROPERTY(NotVisible)
    float64 AccumulatedOutOfNavTime = 0.f;

    UPROPERTY(NotVisible)
    float64 AccumulatedStuckTime = 0.f;
    
    UPROPERTY(NotVisible)
    float64 TimeSinceLastCheck = 0.f;

    UPROPERTY(VisibleAnywhere)
    FVector LastValidNavLocation = FVector::ZeroVector;

    UPROPERTY(NotVisible)
    FVector LastCheckStuckLocation = FVector::ZeroVector;

    UPROPERTY(NotVisible)
    float64 NextLostNavEventSendTime = 0.f;

    UPROPERTY(VisibleAnywhere)
    float64 LastValidNavLocationTime = 0.f;

    UFUNCTION(BlueprintOverride)
    void TreeStart()
    {
        NextCheckTime = GetRandomTickInterval();
        
        AccumulatedOutOfNavTime = 0.f;
        AccumulatedStuckTime = 0.f;
        TimeSinceLastCheck = 0.f;
        LastValidNavLocation = NeonAI::GetInvalidLocation();
        LastValidNavLocationTime = 0.f;
        LastCheckStuckLocation = NeonAI::GetInvalidLocation();
        NextLostNavEventSendTime = 0.f;
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        NextCheckTime -= DeltaTime;
        TimeSinceLastCheck += DeltaTime;

        if (NextCheckTime <= 0.f)
        {
            CheckOutOfNavigation(TimeSinceLastCheck);
            NextCheckTime = GetRandomTickInterval();
            TimeSinceLastCheck = 0.f;
        }
    }

    float GetRandomTickInterval()
    {
        return TickInterval + TickIntervalRandomDeviation * (Math::FRand() * 2.f - 1.f);
    }

    void CheckOutOfNavigation(float DeltaTime)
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

        UPathFollowingComponent PFComp = AIController.GetPathFollowingComponent();
        if (!IsValid(PFComp))
        {
            return;
        }

        if (NeonNavigation::IsOnNavLink(PFComp))
        {
            return;
        }

        UNeonAICharacterMovementComponent MovementComponent = AICharacter.GetAIMovementComponent();
        if (!IsValid(MovementComponent))
        {
            return;
        }   

        if (bFilterFallingState && MovementComponent.IsFalling())
        {
            return;
        }

        UWorld World = AICharacter.GetWorld();
        if (!IsValid(World))
        {
            return;
        }
        
        auto _World = FAngelscriptGameThreadScopeWorldContext(World);
        UNavigationSystemV1 NavSys = UNavigationSystemV1::GetNavigationSystem();
        if (!IsValid(NavSys))
        {
            return;
        }

        FVector NavAgentLocation = AICharacter.GetNavAgentLocation();
        FVector ProjectedLocation = FVector::ZeroVector;
        ANavigationData NavData = NeonAI::GetNavDataForProps(NavSys, MovementComponent.NavAgentProps);
        bool bProjectSuccess = UNavigationSystemV1::ProjectPointToNavigation(NavAgentLocation, ProjectedLocation, NavData, nullptr);

        if (!bProjectSuccess)
        {
            AccumulatedOutOfNavTime += DeltaTime;

            if (LastCheckStuckLocation.DistSquared(NavAgentLocation) < StuckCheckThreshold * StuckCheckThreshold)
            {
                AccumulatedStuckTime += DeltaTime;

                if (AccumulatedOutOfNavTime > LostNavStuckTimeThreshold)
                {
                    NextLostNavEventSendTime -= DeltaTime;
                    if (NextLostNavEventSendTime <= 0.f)
                    {
                        FStateTreeEvent LostNavEvent;
                        LostNavEvent.Tag = GameplayTags::Event_AI_StateManage_LostControl_LostNav;
                        SendEvent(LostNavEvent);
                        NextLostNavEventSendTime = LostNavEventInterval;
                    }
                }
            }

            //Log(f"AICharacter {AICharacter.GetName()} is out of navigation at {NavAgentLocation}. AccumulatedTime: {AccumulatedOutOfNavTime}, AccumulatedStuckTime: {AccumulatedStuckTime}, LastValidNavLocation: {LastValidNavLocation}");
        }
        else
        {
            LastValidNavLocation = ProjectedLocation;
            LastValidNavLocationTime = World.GetTimeSeconds();
            AccumulatedOutOfNavTime = 0.f;
            AccumulatedStuckTime = 0.f;
        }

        LastCheckStuckLocation = NavAgentLocation;

        UNeonAIStateManageComponent StateManageComponent = AICharacter.GetAIStateManageComponent();
        if (IsValid(StateManageComponent))
        {
            if (!bProjectSuccess)
            {
                StateManageComponent.AddOutOfLogicControlState(ENeonAIOutOfLogicControlState::OutOfNav);
            }
            else
            {
                StateManageComponent.RemoveOutOfLogicControlState(ENeonAIOutOfLogicControlState::OutOfNav);
            }
        }
    }
}