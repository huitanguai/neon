UCLASS(Meta = (DisplayName = "触发器-LocationActor", Category = "任务系统|通用任务|委托|触发器"))
class USTT_Trigger_LocationActor : USTT_TaskBase
{
    // // 与”目标ActorID二选一即可“
    UPROPERTY(DisplayName = "目标ActorID")
    int32 LocationActorID = -1;

    UPROPERTY(DisplayName = "目标距离")
    float Distance = 60;

    // 与”目标ActorID二选一即可“
    UPROPERTY(DisplayName = "目标Actor")
    AActor TargetActor;

    // 如果勾选了 ” 是否完成后自动结束任务 “ 则在到达时会自动FinishTask
    UPROPERTY(Category = "Output", DisplayName = "触发器-到达目标点")
    FStateTreeDelegateDispatcher ArrivedLocationDispatcher;

    // 离开不会触发 ” 是否完成后自动结束任务 “
    UPROPERTY(Category = "Output", DisplayName = "触发器-离开目标点")
    FStateTreeDelegateDispatcher LeaveLocationDispatcher;

    FTimerHandle CheckLocationHandle;

    bool bIsInside = false;

    USTT_Trigger_LocationActor()
    {
        bAutoFinish = true;
    }

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);

        bIsInside = false;

        float32 NoUseDis;
        if (!IsValid(TargetActor) && LocationActorID > 0)
        {
            TargetActor = TaskUtil_ST::GetNearestLocationActor(TaskContextActor.GetActorLocation(), LocationActorID, NoUseDis);
        }
        
        if (!IsValid(TargetActor))
        {
            Error(n"LogStateTree", "USTT_Trigger_LocationActor::LatentEnterState");
            return;
        }

        System::ClearAndInvalidateTimerHandle(CheckLocationHandle);
        CheckLocationHandle = System::SetTimerByName(this, n"CheckLocation", 0.1f, false);
    }

    UFUNCTION(BlueprintOverride)
    void ExitStateInternal()
    {
        Super::ExitStateInternal();
        System::ClearAndInvalidateTimerHandle(CheckLocationHandle);
    }

    UFUNCTION()
    void CheckLocation()
    {
        float ClosestDistance = BIG_NUMBER;
        float GoalDistance_Meter = Distance;

        for (auto PS : Gameplay::GetGameState().PlayerArray)
        {
            APawn PlayerPawn = PS.Get().GetPawn();
            if (!IsValid(PlayerPawn))
            {
                continue;
            }

            float CurDistance = (PlayerPawn.GetActorLocation() - TargetActor.GetActorLocation()).Size();
            if (CurDistance < ClosestDistance)
            {
                ClosestDistance = CurDistance;
            }
        }

        if (Gameplay::GetGameState().PlayerArray.IsEmpty())
        {
            float NextInterval = GetOptimalInterval(500);
            System::ClearAndInvalidateTimerHandle(CheckLocationHandle);
            CheckLocationHandle = System::SetTimerByName(this, n"CheckLocation", NextInterval, bLooping=false);
            Log(n"LogStateTree", f"USTT_Trigger_LocationActor::CheckLocation : if (!IsValid(PlayerPawn)) Maybe Player Is Die");
            return;
        }

        bool bCurrentInside = (ClosestDistance / 100.f) < GoalDistance_Meter;

        // ============================
        // outside → inside 触发到达
        // ============================
        if (!bIsInside && bCurrentInside)
        {
            bIsInside = true;

            BroadcastDelegate(ArrivedLocationDispatcher);

            if (bAutoFinish)
            {
                // 停止所有检查
                ExitStateInternal();
                FinishTask(true);
                return;
            }
        }

        // ============================
        // inside → outside 触发离开
        // ============================
        if (bIsInside && !bCurrentInside)
        {
            bIsInside = false;

            BroadcastDelegate(LeaveLocationDispatcher);
        }

        // ============================
        // 继续下一次检测
        // ============================
        float NextInterval = GetOptimalInterval(ClosestDistance - GoalDistance_Meter * 100.f);
        System::ClearAndInvalidateTimerHandle(CheckLocationHandle);
        CheckLocationHandle = System::SetTimerByName(this, n"CheckLocation", NextInterval, false);
    }

    float GetOptimalInterval(float CurDistance)
    {
        if (CurDistance < 300)
        {
            return 0.3f;
        }

        if (CurDistance < 800)
        {
            return 0.7f;
        }

        if (CurDistance < 2000)
        {
            return 2.f;
        }

        if (CurDistance < 6000)
        {
            return 5.f;
        }

        return 10.0f;     
    }
}