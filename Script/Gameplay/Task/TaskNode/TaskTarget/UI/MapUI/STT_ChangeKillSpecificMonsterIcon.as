UCLASS(Meta = (DisplayName = "修改击杀特定怪物目标的地图图标", Category = "任务系统|任务目标|UI|地图图标"))
class USTT_ChangeKillSpecificMonsterIcon : USTT_ChangeTargetMapIcon
{
    // ====================================
    // 1. 配置参数
    // ====================================
    UPROPERTY(DisplayName = "任务POI半径(白圈)")
    float32 TaskRadiu = 1500.f;

    UPROPERTY(DisplayName = "怪物触发距离(发现距离)")
    float32 MonsterRadiu = 800.f; // 直接使用这个数值进行对比

    UPROPERTY(DisplayName = "怪物图标ID")
    int32 MonsterIconID;

    UPROPERTY(DisplayName = "进入POI修改任务描述触发器")
    FStateTreeDelegateDispatcher TaskUI;

    UPROPERTY(DisplayName = "激活怪物修改任务描述触发器")
    FStateTreeDelegateDispatcher MonsterUI;


    // ====================================
    // 2. 运行时状态
    // ====================================
    // 待处理的怪物列表 
    private TArray<FNeonAIHandle> PendingMonsters; 

    // --- 模拟 Tick 频率控制 ---
    private float CurrentTickInterval = 0.1f; 
    private float TickAccumulator = 0.0f;

    // ====================================
    // 3. 初始化 (接收广播)
    // ====================================

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition) override
    {
        USTT_TaskBase::LatentEnterState(Transition);
         for(auto It : ListenTags)
        {
            switch (InMsgScope)
            {
                case ETaskMessageScope::LevelInstance:
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(GetTaskContextActor(), It, this, n"OnReceivedEvent", FTaskSubjectHandleMessage()));
                    break;
                case ETaskMessageScope::World:
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(It, this, n"OnReceivedMonsterEvent", FTaskSubjectHandleMessage()));
                    break;
                case ETaskMessageScope::All:
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(GetTaskContextActor(), It, this, n"OnReceivedEvent", FTaskSubjectHandleMessage()));
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(It, this, n"OnReceivedMonsterEvent", FTaskSubjectHandleMessage()));
                    break;                   
            }
        }

        TragerTime = 0;
    }

    void OnReceivedMonsterEvent(FGameplayTag InGameplayTag, FTaskSubjectHandleMessage InMsg)
    {
        FNeonAIHandle NewMonster = InMsg.ActorHandle;

        // 1. 校验有效性
        

        // 2. 【去重】如果数组里没有，才加进去
        if (!PendingMonsters.Contains(NewMonster))
        {
            PendingMonsters.Add(NewMonster);
            // TriggerSwitchIconForTask(GetTaskContextActor());
            CurrentTickInterval = 0.1f;
            TickAccumulator = 0.0f; 
        }
    }

    // ====================================
    // 4. 核心循环
    // ====================================
    UFUNCTION(BlueprintOverride)
    void LatentTick(float DeltaTime)
    {
        // 1. 空数组直接跳过
        if (PendingMonsters.Num() == 0) return;

        // 2. 频率节流
        TickAccumulator += DeltaTime;
        if (TickAccumulator < CurrentTickInterval) return;
        TickAccumulator = 0.0f; 

        // --- 准备数据 ---
        double GlobalMinDist = 1e9; // 记录最近距离 (不再是平方)
        bool bHasActiveMonsters = false;

        // 获取所有玩家位置 
        TArray<FVector> PlayerLocations;
        AGameStateBase GS = Gameplay::GetGameState();
        if (IsValid(GS))
        {
            for(auto PtrWrapper : GS.PlayerArray)
            {
                APlayerState PS = PtrWrapper.Get();
                if(IsValid(PS) && IsValid(PS.GetPawn()))
                {
                    PlayerLocations.Add(PS.GetPawn().GetActorLocation());
                }
            }
        }

        // 如果没玩家，降频并退出
        if (PlayerLocations.Num() == 0) 
        {
            CurrentTickInterval = 1.0f; 
            return;
        }

        // 3. 【核心逻辑：倒序遍历】
        // 必须倒序，因为我们会 RemoveAt(i)
        for (int i = PendingMonsters.Num() - 1; i >= 0; i--)
        {
            UNeonAIManager Manager = UNeonAIManager::Get();
            AActor CurrentMonster = Manager.FindCharacterByHandle_AS(PendingMonsters[i]);

            // A. 脏数据清理：如果怪没了，直接移除
            if (!IsValid(CurrentMonster))
            {
                PendingMonsters.RemoveAt(i);
                continue;
            }

            // B. 计算距离 (直接距离，非平方)
            double MyMinDist = 1e9;
            FVector MonsterLoc = CurrentMonster.GetActorLocation();

            for (FVector PlayerLoc : PlayerLocations)
            {
                double Dist = PlayerLoc.Distance(MonsterLoc);
                if (Dist < MyMinDist) MyMinDist = Dist;
            }

            // C. 判定触发 (直接对比 MonsterRadiu)
            if (MyMinDist <= MonsterRadiu)
            {
                // --- 1. 触发广播 ---
                TriggerSwitchIconForMonster(CurrentMonster);

                // --- 2. 立即移除 ---
                // 只要触发过一次，就不再属于“待处理”列表
                PendingMonsters.RemoveAt(i);
            }
            else
            {
                // D. 没触发，保留在数组里，并记录距离用于频率控制
                if (MyMinDist < GlobalMinDist) GlobalMinDist = MyMinDist;
                bHasActiveMonsters = true;
            }
        }

        // 4. 动态调整频率 (基于直接距离)
        if (PendingMonsters.Num() == 0)
        {
            // 没怪了，休眠
            CurrentTickInterval = 2.0f; 
        }
        else
        {
            // 根据最近的怪决定频率 (线性距离)
            if (GlobalMinDist < 400.0)       CurrentTickInterval = 0.0f; // 极近 (4米内)
            else if (GlobalMinDist < 1500.0) CurrentTickInterval = 0.1f; // 靠近 (15米内)
            else                             CurrentTickInterval = 0.5f; // 远
        }
    }

    // ====================================
    // 5. 触发逻辑
    // ====================================
    void TriggerSwitchIconForMonster(AActor InTargetMonster)
    {
        if (!IsValid(InTargetMonster)) return;

        OutMessageStruct.TargetActor = InTargetMonster;
        OutMessageStruct.IconID = MonsterIconID;
        OutMessageStruct.Action = ActionType; 

        // 广播给 Task 系统
        BroadcastDelegate(Dispatcher);

        // 广播给 Map 系统
        if(MapSystemChannel.IsValid())
        {
            UGameplayMessageSubsystem::Get().BroadcastMessage(MapSystemChannel, OutMessageStruct);
        }
    }

    // void TriggerSwitchIconForTask(AActor InTargetTask)
    // {
    //     if (!IsValid(InTargetTask)) return;
    //     OutMessageStruct.TargetActor = GetTaskContextActor();
    //     OutMessageStruct.IconID = TaskIconID;
    //     OutMessageStruct.Action = ActionType; 

    //     // 广播给 Task 系统
    //     BroadcastDelegate(Dispatcher);

    //     // 广播给 Map 系统
    //     if(MapSystemChannel.IsValid())
    //     {
    //         UGameplayMessageSubsystem::Get().BroadcastMessage(MapSystemChannel, OutMessageStruct);
    //     }
    // }
}