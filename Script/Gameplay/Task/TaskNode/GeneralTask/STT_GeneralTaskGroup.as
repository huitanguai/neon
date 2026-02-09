UCLASS(Meta = (DisplayName = "通用任务组", Category = "任务系统|通用任务"))
class USTT_GeneralTaskGroup : USTT_TaskBase
{
    UPROPERTY(DisplayName = "激活任务")
    bool bActiveTask = false;

    UPROPERTY(DisplayName = "开启该任务时暂停虫潮入侵")
    bool bPauseAISpawnPatrolActor = false;

    FTimerHandle CheckLocationHandle;
    bool bIsInside = false; // 玩家是否在任务区域
    bool bLastNotifiedPauseState = false; // 记录上一次发给系统的最终状态，防止重复调用冗余逻辑

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_GeneralTaskGroup::LatentEnterState");
        Super::LatentEnterState(Transition);

        if (!IsValid(TaskContextActor))
        {
            Warning(n"LogStateTree", f"USTT_GeneralTaskGroup::LatentEnterState : if (!IsValid(TaskContextActor))");
            return;
        }

        TaskContextActor.ChangeActiveState(bActiveTask);

        // 1. 初始化检测
        CheckLocation();

        // 2. 状态进入时，立即根据当前的配置和位置计算一次是否需要通知
        UpdatePauseAIState();
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        // 状态离开时，必须强制恢复（设为false），防止玩家离开状态后虫潮依然暂停
        bIsInside = false;
        UpdatePauseAIState();
        
        System::ClearAndInvalidateTimerHandle(CheckLocationHandle);
        Super::ExitState(Transition);
    }

    UFUNCTION()
    void CheckLocation()
    {
        float ClosestDistance = BIG_NUMBER;
        float GoalDistance_Meter = GetTaskData().TaskConfig.TaskActiveDis;

        AGameStateBase GS = Gameplay::GetGameState();
        if(!IsValid(GS))
            return;

        for (auto PS : GS.PlayerArray)
        {
            if(!IsValid(PS.Get()))
                continue;

            APawn PlayerPawn = PS.Get().GetPawn();
            if (!IsValid(PlayerPawn))
            {
                continue;
            }

            float CurDistance = (PlayerPawn.GetActorLocation() - GetTaskContextActor().GetActorLocation()).Size();
            if (CurDistance < ClosestDistance)
            {
                ClosestDistance = CurDistance;
            }
        }

        bool bCurrentInside = (ClosestDistance / 100.f) < GoalDistance_Meter;

        // 检测位置状态变化
        if (bIsInside != bCurrentInside)
        {
            bIsInside = bCurrentInside;
            // 3. 位置改变时，刷新暂停状态
            UpdatePauseAIState();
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
            return 1.f;
        }

        if (CurDistance < 800)
        {
            return 2.f;
        }

        if (CurDistance < 2000)
        {
            return 4.f;
        }

        if (CurDistance < 6000)
        {
            return 8.f;
        }

        return 16.0f;
    }

    // 计算最终合并状态
    void UpdatePauseAIState()
    {
        // 只有当“外部配置要求暂停”且“玩家确实在里面”时，才真正暂停
        bool bShouldPause = bPauseAISpawnPatrolActor && bIsInside;

        // 如果最终计算出来的状态和上一次通知的状态不一样，才去调用底层接口
        if (bShouldPause != bLastNotifiedPauseState)
        {
            bLastNotifiedPauseState = bShouldPause;
            ChangePauseAISpawnPatrolActorList(bShouldPause);
        }
    }

    void ChangePauseAISpawnPatrolActorList(bool bShouldPause)
    {
		UTaskDataProvider::Get().ChangePauseAISpawnPatrolActorList(TaskContextActor.GetTaskContextActorUniqueId(),bShouldPause);
    }
}