// 刷怪上下文：用于 SpawnKeepTime 分批生成
struct FSpawnEntryContext
{
    FGameplayTag MonsterType;
    int32 CapacityValue;
    FGameplayTag OverrideTag;
    int32 RemainingCount;
    float PerSpawnDelay;
    FPOIWave Wave;
    FPOIEntry Entry;
    int32 Level;
};
struct FSpawnOwnerKey
{
    FName FlowName;
    int32 WaveIndex = 0;
    int32 EntryIndex = 0;
};
struct FSpawnedPawnList
{
    TArray<TWeakObjectPtr<APawn>> Pawns;
};
struct FMassSpawnContext
{
    FGameplayTag MonsterType;
    int32 CapacityValue = 0;
    FGameplayTag OverrideTag;
    int32 FlowIndex = -1;
    int32 WaveIndex = -1;
    int32 EntryIndex = -1;
    bool bFromSpawnKeepTime = false;
    AActor SpawnActor = nullptr;
    int32 Level = 1;
};
struct FScriptAIProcessPOIList
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<UScriptAIProcessPOI> ProcessDataList;
};

UCLASS(Blueprintable)
class AScriptAIProcessPOIActor : ANeonAIProcessPOIActor
{
    bool bIsDebug = true;
    //bIsActive true 默认执行后续Flow
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn")
    bool bIsActive = false;
    UPROPERTY()//先隐藏
    TArray<UScriptAIProcessPOI> ProcessDataList;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TMap<FGameplayTag, FScriptAIProcessPOIList> DifficultyProcessDataMap;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
    FScriptAIProcessPOIList DefaultProcessDataList;
    //config RandomFrom ProcessDataList
    UPROPERTY(VisibleInstanceOnly, Transient)
    UScriptAIProcessPOI ProcessData = nullptr;
    //持续生成生效
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn")
    bool bSpawnKeepTime = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn")
    float LoopCapacityCheckInterval = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn")
    bool bMassEntityAI = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn")
    bool bOverrideMonsterLevel = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn", Meta=(EditCondition="bOverrideMonsterLevel", ClampMin="1", UIMin="1"))
    int32 OverrideMonsterLevel = 1;
    UPROPERTY(VisibleInstanceOnly, Transient)
    bool bWaitingForLoopCapacity = false;

    UPROPERTY(VisibleInstanceOnly, Transient)
    TMap<TWeakObjectPtr<APawn>, FSpawnOwnerKey> SpawnOwnershipByPawn;
    UPROPERTY(VisibleInstanceOnly, Transient)
    TMap<FName, FSpawnedPawnList> FlowSpawnedPawns;
    UPROPERTY(VisibleInstanceOnly, Transient)
    TMap<FMassEntityHandle, FMassSpawnContext> MassSpawnContextMap;

    UPROPERTY(VisibleInstanceOnly, Transient)
    EGameDifficultyLevel CurrentDifficultyLevel;
    UNeonAISpawnSubsystem AISpawnSubsystem;
    UNeonAIManager AIManager;
    UPROPERTY(VisibleInstanceOnly, Transient)
    int32 TotalCapacityNow = 0;
    UPROPERTY(VisibleInstanceOnly, Transient)
    TMap<APawn, FOnCharacterDeathPOIParam> DeadTotalCapacity;
    UPROPERTY(VisibleAnywhere, Transient)
    TArray<AActor> CurrentSpawnables;

    int32 CurrentLoopCycle = 0; // 当前循环轮次（0表示第一轮）
    int32 CurrentFlowIndex = 0;
    int32 CurrentWaveIndex = 0;
    int32 CurrentEntryIndex = 0;
    TMap<FGameplayTag,int32> MonsterTypeCapacityNow;
    TArray<FPOIFlow> RuntimeFlowList;
    FSpawnEntryContext CurrentSpawnCtx;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if (!HasAuthority()) return;
        AISpawnSubsystem = UNeonAISpawnSubsystem::Get();
        AIManager = UNeonAIManager::Get();
        CurrentDifficultyLevel = Neon::GetGameDifficultyLevel();
        FGameplayTag MapTag;
        UNeonPCGSpawnSubsystem PCGSubsystem = UNeonPCGSpawnSubsystem::Get();
        if (IsValid(PCGSubsystem))
        {
            MapTag = PCGSubsystem.GetMonsterThemeTag();
        }
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] BeginPlay 当前地图Tag: " + MapTag.ToString() + " ActorId: " + ActorId +" Name: " + GetName());
        bool bRandowm = RandomProcessDataFromMap();//RandomProcessData();
        if(!bRandowm && bIsDebug) Warning("[AScriptAIProcessPOIActor] BeginPlay RandomProcessData failed ProcessNum: " + ProcessDataList.Num());
        if(IsValid(ProcessData))
        {
            RuntimeFlowList = ProcessData.FlowList;
            CurrentLoopCycle = 0;
        }
        if (bIsActive) SetActiveInternal(true);
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        if (!HasAuthority()) return;
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] EndPlay 清理定时器与事件");
        UnbindActorSpawnedDelegate();
        ClearTimer();
        UnbindAllDeathEvents();
        ClearData();
    }

    bool RandomProcessData()
    {
        int32 ProcessNum = ProcessDataList.Num();
        if (ProcessNum > 0)
        {
            int32 RandomIndex = Math::RandRange(0, ProcessNum - 1);
            ProcessData = ProcessDataList[RandomIndex];
            if(bIsDebug) Log("[AScriptAIProcessPOIActor] RandomProcessData RandomIndex: " + RandomIndex + " ProcessDataName: " + ProcessData.GetName());
            return true;
        }
        return false;
    }

    bool RandomProcessDataFromMap()
    {
        if (DifficultyProcessDataMap.IsEmpty())
        {
            if(bIsDebug) Error("[AScriptAIProcessPOIActor] RandomProcessDataFromMap DifficultyProcessDataMap 未配置数据");
            return false;
        }

        FScriptAIProcessPOIList LocalProcessData;

        FGameplayTag MapTag;
        UNeonPCGSpawnSubsystem PCGSubsystem = UNeonPCGSpawnSubsystem::Get();
        if (IsValid(PCGSubsystem))
        {
            MapTag = PCGSubsystem.GetMonsterThemeTag();
        }

        if (!MapTag.IsValid() || !DifficultyProcessDataMap.Find(MapTag, LocalProcessData))
        {
            if(bIsDebug) Warning("[AScriptAIProcessPOIActor] 未找到地图Tag配置，尝试使用默认列表");
            LocalProcessData = DefaultProcessDataList;
        }

        // 随机取样
        int32 ProcessNum = LocalProcessData.ProcessDataList.Num();
        if (ProcessNum > 0)
        {
            int32 RandomIndex = Math::RandRange(0, ProcessNum - 1);
            ProcessData = LocalProcessData.ProcessDataList[RandomIndex];

            if(bIsDebug) Log("[AScriptAIProcessPOIActor] 随机成功 Index: " + RandomIndex + " DataName: " + ProcessData.GetName());
            return true;
        }

        if(bIsDebug) Error("[AScriptAIProcessPOIActor] 最终获取的 ProcessDataList 为空");
        return false;
    }

    UFUNCTION(BlueprintOverride) bool IsActive() const { return bIsActive; }
    UFUNCTION(BlueprintOverride)
    void SetActive(bool bActive)
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] SetActive 请求: " + bActive);
        if (bIsActive != bActive) SetActiveInternal(bActive);
    }
    void SetActiveInternal(bool bActive)
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] SetActiveInternal 执行 bActive=" + bActive);
        if (!HasAuthority()) return;
        
        // 重置所有状态
        ResetAllState();
        bIsActive = bActive;
        if (IsValid(ProcessData) && bActive)
        {
            StartSpawningFlow();
        }
    }

    void ResetAllState()
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] ResetAllState - 完全重置所有状态");
        MonsterTypeCapacityNow.Reset();
        CurrentFlowIndex = 0;
        CurrentWaveIndex = 0;
        CurrentEntryIndex = 0;
        CurrentLoopCycle = 0; // 重置循环轮次
        ClearTimer();
        StopWaitingForLoopCapacity();
    }

    UFUNCTION(BlueprintOverride)
    void SetFlowActive(FName FlowName, bool bNewActive)
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] SetAIFlowActive SetFlowActive Flow=" + FlowName.ToString() + " 激活=" + bNewActive + " HasAuthority:" + HasAuthority());
        if (!IsValid(ProcessData) || !HasAuthority()) return;

        for (int i=0; i<RuntimeFlowList.Num(); i++)
        {
            FPOIFlow& Flow = RuntimeFlowList[i];
            if (Flow.FlowName == FlowName)
            {
                bool bLastActive = Flow.bIsActive;
                Flow.bIsActive = bNewActive;
                if(bIsDebug) Log("[AScriptAIProcessPOIActor] SetAIFlowActive SetFlowActive Flow=" + FlowName.ToString() + " 激活=" + bNewActive + " bLastActive:" + bLastActive);
                // if (!bNewActive && bLastActive)
                // {
                //     AbandonFlow(FlowName);
                // }
                if (!bLastActive && bNewActive)
                {
                    CurrentFlowIndex = i;
                    CurrentWaveIndex = 0;
                    CurrentEntryIndex = 0;
                    TotalCapacityNow = 0;
                    CurrentLoopCycle = 0; // 重置循环轮次
                    StartSpawningFlow();
                }
                return;
            }
        }
        if(bIsDebug) Warning("[AScriptAIProcessPOIActor] SetAIFlowActive SetFlowActive 未找到 Flow=" + FlowName.ToString());
    }

    void ClearTimer()
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] ClearTimer");
        System::ClearTimer(this,"StartSpawningWave");
        System::ClearTimer(this,"StartSpawnEntry");
        System::ClearTimer(this,"SpawnOneMonster");
        System::ClearTimer(this,"CheckLoopCapacity");
    }
    void ClearData()
    {
        MonsterTypeCapacityNow.Empty();
        FlowSpawnedPawns.Empty();
        SpawnOwnershipByPawn.Empty();
        MassSpawnContextMap.Empty();
    }
    void UnbindAllDeathEvents()
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] UnbindAllDeathEvents");
        for (auto& Pair : DeadTotalCapacity) 
            UnbindPawn(Pair.GetKey());
        DeadTotalCapacity.Empty();
    }
    void UnbindActorSpawnedDelegate()
    {
        UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
        if (IsValid(MassAIEntitySubsystem))
        {
            MassAIEntitySubsystem.UnbindActorSpawnedDelegate(this, n"OnMassEntitySpawnedComplete");
        }
    }
    void UnbindPawn(APawn Monster)
    {
        if (IsValid(Monster))
        {
            ANeonAICharacter AIChar = Cast<ANeonAICharacter>(Monster);
            if (AIChar != nullptr)
            {
                AIChar.OnCharacterDeath.Unbind(this,n"OnMonsterDead");
                AIChar.OnDestroyed.Unbind(this,n"OnMonsterDeadDestroyed");
            }
        }
    }

    void StartSpawningFlow()
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] StartSpawningFlow 当前FlowIndex=" + CurrentFlowIndex + " ActorId: " + ActorId +" Name: " + GetName());
        UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
        if (!IsValid(ProcessData) || !IsValid(MassAIEntitySubsystem))
        {
            if(bIsDebug) Log("[AScriptAIProcessPOIActor !IsValid(ProcessData) || !IsValid(MassAIEntitySubsystem) End Flow");
            return;
        }
        if(CurrentFlowIndex >= RuntimeFlowList.Num())
        {
            if(bIsDebug) Log("[AScriptAIProcessPOIActor StartSpawningFlow] End Flow CurrentFlowIndex=" + CurrentFlowIndex + " Over FlowList:" + RuntimeFlowList.Num());
            return;
        }
        FPOIFlow& Flow = RuntimeFlowList[CurrentFlowIndex];
        if (!Flow.bIsActive)
        {
            if(bIsDebug) Log("[AScriptAIProcessPOIActor] 当前Flow未激活");
            return;
        }

        if (Flow.RunSelectType == EPOISelectGroupType::Loop && Flow.WaveList.Num() > 1)
        {
            Error("[AScriptAIProcessPOIActor] Loop模式 下 Flow [" + Flow.FlowName.ToString() + "] WaveList 数量 > 1，不符合规则！");
            return;
        }
        CurrentWaveIndex = 0;
        ScheduleNextWave();
    }

    void GoToNextFlow() 
    { 
        CurrentFlowIndex++; 
        CurrentLoopCycle = 0; // 进入新Flow时重置循环轮次
        StartSpawningFlow(); 
    }

    void ScheduleNextWave()
    {
        FPOIFlow& Flow = RuntimeFlowList[CurrentFlowIndex];
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] ScheduleNextWave Flow=" + Flow.FlowName.ToString() + " WaveIndex=" + CurrentWaveIndex + " ActorId: " + ActorId +" Name: " + GetName());
        
        if (CurrentWaveIndex >= Flow.WaveList.Num())
        {
            // 处理Loop模式的循环逻辑
            if (Flow.RunSelectType == EPOISelectGroupType::Loop)
            {
                if(bIsDebug) Log("[AScriptAIProcessPOIActor] Loop模式 WaveIndex结束 -> 从头开始下一Wave");
                CurrentWaveIndex = 0;
                CurrentEntryIndex = 0;
                float LoopDelay = Flow.LoopInterval.GetRandomValue();
                HandleStartSpawningWave(LoopDelay);
                return;
            }
            else
            {
                // 非Loop模式，进入下一个Flow
                if(bIsActive)
                {
                    GoToNextFlow();
                }
                else
                {
                    if(bIsDebug) Log("[AScriptAIProcessPOIActor] 当前Flow所有Wave已完成，等待外部SetFlowActive触发下一Flow");
                }
            }
            return;
        }
        
        float Delay = Flow.WaveList[CurrentWaveIndex].WaveIntervalTime;
        HandleStartSpawningWave(Delay);
    }

    void HandleStartSpawningWave(float Delay)
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] CurrentWaveIndex:"+ CurrentWaveIndex + "Wave延迟=" + Delay + " ActorId: " + ActorId +" Name: " + GetName());
        if (Delay > 0.f)
            System::SetTimer(this,"StartSpawningWave",Delay,false);
        else
            StartSpawningWave();
    }

    UFUNCTION()
    void StartSpawningWave()
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] StartSpawningWave WaveIndex=" + CurrentWaveIndex + " ActorId: " + ActorId +" Name: " + GetName());
        CurrentEntryIndex = 0;
        ScheduleNextEntry();
    }

    void ScheduleNextEntry()
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor ScheduleNextEntry] CurrentFlowIndex:" + CurrentFlowIndex + " CurrentWaveIndex:" + CurrentWaveIndex + " CurrentEntryIndex:" + CurrentEntryIndex + " CurrentLoopCycle:"+ CurrentLoopCycle + " ActorId: " + ActorId +" Name: " + GetName());
        FPOIWave& Wave = RuntimeFlowList[CurrentFlowIndex].WaveList[CurrentWaveIndex];
        FPOIGeneralTableRow LocalRow;
        if (Wave.Template.GetRow(LocalRow))
        {
            if (CurrentEntryIndex >= LocalRow.EntryList.Num())
            {
                if(bIsDebug) Log("[AScriptAIProcessPOIActor] 当前Wave已完成" + " ActorId: " + ActorId +" Name: " + GetName());
                CurrentWaveIndex++;
                ScheduleNextWave();
                return;
            }
            float Delay = LocalRow.EntryList[CurrentEntryIndex].SpawnIntervalTime;
            float SpawnKeepTime = LocalRow.EntryList[CurrentEntryIndex].SpawnKeepTime.GetRandomValue();
            if(bIsDebug) Log("[AScriptAIProcessPOIActor ScheduleNextEntry] 当前EntryIndex=" + CurrentEntryIndex + " 延迟=" + Delay + " SpawnKeepTime延迟：" + SpawnKeepTime + " TemplateName: " + Wave.Template.RowName + " ActorId: " + ActorId +" Name: " + GetName());
            if (Delay > 0.f)
                System::SetTimer(this,"StartSpawnEntry",Delay,false);
            else
                StartSpawnEntry();
        }
        else
        {
            if(bIsDebug) Warning("[AScriptAIProcessPOIActor] 无法获取Wave模板数据" + " ActorId: " + ActorId +" Name: " + GetName());
            NextEntry();
        }
    }

    void StartWaitingForLoopCapacity()
    {
        if (bWaitingForLoopCapacity || !HasAuthority() || !IsValid(ProcessData)) return;
        bWaitingForLoopCapacity = true;

        // 停掉可能的生成定时器，避免竞态
        System::ClearTimer(this,"StartSpawnEntry");
        System::ClearTimer(this,"SpawnOneMonster");

        float Interval = LoopCapacityCheckInterval > 0.f ? LoopCapacityCheckInterval : 1.0f;
        System::SetTimer(this, "CheckLoopCapacity", Interval, true);

        if (bIsDebug) Log("[AScriptAIProcessPOIActor] StartWaitingForLoopCapacity 启动定时检查, Interval=" + Interval);
    }

    void StopWaitingForLoopCapacity()
    {
        if (!bWaitingForLoopCapacity) return;
        bWaitingForLoopCapacity = false;
        System::ClearTimer(this, "CheckLoopCapacity");
        if (bIsDebug) Log("[AScriptAIProcessPOIActor] StopWaitingForLoopCapacity 停止定时检查");
    }

    UFUNCTION()
    void CheckLoopCapacity()
    {
        UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
        if (!HasAuthority() || !bIsActive || !IsValid(ProcessData) || !IsValid(MassAIEntitySubsystem))
        {
            StopWaitingForLoopCapacity();
            return;
        }
        if (CurrentFlowIndex < 0 || CurrentFlowIndex >= RuntimeFlowList.Num())
        {
            StopWaitingForLoopCapacity();
            return;
        }

        FPOIFlow& CurFlow = RuntimeFlowList[CurrentFlowIndex];
        if (CurFlow.RunSelectType != EPOISelectGroupType::Loop)
        {
            StopWaitingForLoopCapacity();
            return;
        }
        if (CurrentWaveIndex < 0 || CurrentWaveIndex >= CurFlow.WaveList.Num())
        {
            StopWaitingForLoopCapacity();
            return;
        }

        // 读取当前波模板，取第一个 Entry 的需求
        FPOIWave& Wave = CurFlow.WaveList[CurrentWaveIndex];
        FPOIGeneralTableRow Row;
        if (!Wave.Template.GetRow(Row))
        {
            if (bIsDebug) Warning("[AScriptAIProcessPOIActor] CheckLoopCapacity 无法获取当前波模板，停止等待");
            StopWaitingForLoopCapacity();
            return;
        }
        if (Row.EntryList.Num() <= 0)
        {
            if (bIsDebug) Log("[AScriptAIProcessPOIActor] CheckLoopCapacity 当前波无 Entry，跳到下一波");
            StopWaitingForLoopCapacity();
            CurrentWaveIndex++;
            ScheduleNextWave();
            return;
        }

        // 计算可用容量（与 StartSpawnEntry 中逻辑一致）
        int32 FreeCapTotal = MAX_int32;
        if (CurrentLoopCycle == 0)
        {
            FreeCapTotal = MAX_int32; // 第一轮无限制
        }
        else
        {
            FreeCapTotal = Math::Max(0, CurFlow.LoopCapacity - TotalCapacityNow);
        }

        // 第一个 Entry 的单体容量需求
        const FPOIEntry& FirstEntry = Row.EntryList[0];
        FNeonAICharacterConfigTableRow FirstCfg = GetMonsterProperty(FirstEntry.MonsterType);
        int32 FirstCapVal = FirstCfg.Capacity;

        bool bEnough = (FreeCapTotal == MAX_int32) || (FreeCapTotal >= FirstCapVal);
        if (!bEnough)
        {
            // if (bIsDebug) Log("[AScriptAIProcessPOIActor] CheckLoopCapacity 仍然无足够容量 FreeCapTotal=" + FreeCapTotal + " FirstCapVal=" + FirstCapVal);
            return; // 继续等待
        }

        // 容量足够：停止等待并从当前波第一个 Entry 开始
        if (bIsDebug) Log("[AScriptAIProcessPOIActor] CheckLoopCapacity 容量恢复 -> 从当前波第一个 Entry 开始刷怪");
        StopWaitingForLoopCapacity();

        CurrentEntryIndex = 0; // 从当前波第1个entry开始
        ScheduleNextEntry();
    }

    UFUNCTION()
    void StartSpawnEntry()
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] StartSpawnEntry EntryIndex=" + CurrentEntryIndex + " ActorId: " + ActorId +" Name: " + GetName());
        FPOIFlow& CurFlow = RuntimeFlowList[CurrentFlowIndex];
        FPOIWave& Wave = CurFlow.WaveList[CurrentWaveIndex];
        FPOIGeneralTableRow LocalRow;
        if (!Wave.Template.GetRow(LocalRow)) { NextEntry(); return; }
        if (CurrentEntryIndex >= LocalRow.EntryList.Num()) { NextEntry(); return; }

        FPOIEntry Entry = LocalRow.EntryList[CurrentEntryIndex];
        Entry.SpawnableTags = Wave.EntryList[CurrentEntryIndex].SpawnableTags;
        FNeonAICharacterConfigTableRow MonsterCfg = GetMonsterProperty(Entry.MonsterType);
        ENeonMonsterSizeType SizeType = MonsterCfg.Size;
        int32 CapVal = MonsterCfg.Capacity;

        UNeonAISpawnSubsystem SpawnSubsystem = UNeonAISpawnSubsystem::Get();
        const auto& GenCfg = SpawnSubsystem.GetGeneralSpawnConfig(SizeType);
        float NumScale = GenCfg.SpawnNumModifyInfo.NumScale;
        if (!GenCfg.SpawnLimitInfo.bEnableSpawn)
        {
            if(bIsDebug) Warning("[AScriptAIProcessPOIActor] GeneralSpawnConfigs禁止生成 SizeType:" + SizeType);
            NextEntry(); return;
        }

        int32 Level = 1;
        if (!IsValid(AIManager))
        {
            AIManager = UNeonAIManager::Get();
        }
        if (IsValid(AIManager))
        {
            Level = AIManager.GetDifficultConfigDefaultMonsterLevel();
        }
        else
        if (bOverrideMonsterLevel && OverrideMonsterLevel > 0)
        {
            Level = OverrideMonsterLevel;
        }
        Level += Wave.LevelOffset;
        int32 NumRange = Entry.NumRange.GetRandomIntValue();
        int32 NumToSpawn = Math::RoundToInt(float(NumRange) * NumScale);
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] EntryIndex=" + CurrentEntryIndex + " MonsterType:" + Entry.MonsterType + " SizeType:" + SizeType + " CapVal:" + CapVal + " NumRange:" + NumRange + " NumScale:" + NumScale + " NumToSpawn:" + NumToSpawn +" Level:"+Level + " ActorId: " + ActorId +" Name: " + GetName());
        if(!MonsterTypeCapacityNow.Contains(Entry.MonsterType)) MonsterTypeCapacityNow.Add(Entry.MonsterType, 0);
        int32 FreeCapTotal = MAX_int32;
        if (CurFlow.RunSelectType == EPOISelectGroupType::Loop)
        {
            if (CurrentLoopCycle == 0)
            {
                FreeCapTotal = MAX_int32;
                if(bIsDebug) Log("[AScriptAIProcessPOIActor] Loop模式第一轮 -> 无容量限制");
            }
            else
            {
                FreeCapTotal = Math::Max(0, CurFlow.LoopCapacity - TotalCapacityNow);
                if(bIsDebug) Log("[AScriptAIProcessPOIActor] Loop模式第" + CurrentLoopCycle + "轮 -> 使用LoopCapacity限制 剩余容量=" + FreeCapTotal);
            }
        }
        else
        {
            FreeCapTotal = MAX_int32;
            if(bIsDebug) Log("[AScriptAIProcessPOIActor] 非Loop模式 -> 无容量限制" + " ActorId: " + ActorId +" Name: " + GetName());
        }

        int32 Count = (FreeCapTotal == MAX_int32) ? NumToSpawn : Math::Clamp(NumToSpawn, 0, Math::IntegerDivisionTrunc(FreeCapTotal, CapVal));
        if (Count <= 0)
        {
            if(bIsDebug) Log("[AScriptAIProcessPOIActor] 无可刷数量");
            if (CurFlow.RunSelectType == EPOISelectGroupType::Loop)
            {
                // Loop 模式：容量不足 -> 进入等待，容量恢复后从当前波第一个 Entry 开始
                if(bIsDebug) Log("[AScriptAIProcessPOIActor] Loop模式容量不足 -> 进入等待容量状态");
                StartWaitingForLoopCapacity();
                return;
            }
            else
            {
                NextEntry(); return;
            }
        }

        if(!bSpawnKeepTime || !Entry.SpawnKeepTime.AboveZero())
        {
            FGameplayTag OverrideTag = GetOverrideTag();
            int SpawnedCount = 0;
            for (int i=0; i<Count; i++)
            {
                AActor SpawnActor = GetRandomSpawnPointFromWave(Wave,Entry);
                if (SpawnActor == nullptr)
                {
                    if(bIsDebug) Warning("[AScriptAIProcessPOIActor] 无有效出生点，跳过生成");
                    continue;
                }
                FTransform SpawnTr = GetSpawnTransform(Entry.MonsterType, SpawnActor);
                if(bMassEntityAI)
                {
                    UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
                    FNeonAISpawnRuntimeParameters SpawnRuntimeParameters;
                    SpawnRuntimeParameters.SpawnTransform = SpawnTr;
                    SpawnRuntimeParameters.SpawnType = ENeonAISpawnType::POI;
                    SpawnRuntimeParameters.OverrideBehavior = OverrideTag;
                    SpawnRuntimeParameters.Level = Level;

                    if (IsValid(ProcessData))
                    {
                        SpawnRuntimeParameters.TerritoryID = ProcessData.TerritoryID;
                        SpawnRuntimeParameters.AffiliationTags.AddTag(GameplayTags::StatusTag_AI_Affiliation_TerritoryMonster);
                    }

                    FNeonMassAISpawnResult MassAISpawnResult;
                    bool bSucc = MassAIEntitySubsystem.SpawnEntity(Entry.MonsterType,SpawnRuntimeParameters,MassAISpawnResult);
                    if(bSucc)
                    {
                        FMassSpawnContext Ctx;
                        Ctx.MonsterType = Entry.MonsterType;
                        Ctx.CapacityValue = CapVal;
                        Ctx.OverrideTag = OverrideTag;
                        Ctx.FlowIndex = CurrentFlowIndex;
                        Ctx.WaveIndex = CurrentWaveIndex;
                        Ctx.EntryIndex = CurrentEntryIndex;
                        Ctx.SpawnActor = SpawnActor;
                        Ctx.bFromSpawnKeepTime = false;
                        Ctx.Level = Level;
                        MassSpawnContextMap.Add(MassAISpawnResult.EntityHandle, Ctx);
                        MassAIEntitySubsystem.BindEntityActorSpawnedDelegate(MassAISpawnResult.EntityHandle,this,n"OnMassEntitySpawnedComplete");
                    }
                    else
                    {
                        if(bIsDebug) Warning("[AScriptAIProcessPOIActor StartSpawnEntry] MassAIEntitySubsystem.SpawnEntity 失败 " + Entry.MonsterType.ToString() + " SpawnTr: " + SpawnTr);
                    }
                }
                else
                {
                    FNeonAISpawnResult R = AISpawnSubsystem.SpawnAI(Entry.MonsterType, SpawnTr, OverrideTag);
                    if (R.SpawnSuccess && R.Pawn != nullptr)
                    {
                        MonsterTypeCapacityNow[Entry.MonsterType] += CapVal;
                        TotalCapacityNow += CapVal;
                        BindMonsterDeathEvent(R.Pawn, Entry.MonsterType, CapVal);
                        // RecordSpawnOwnership(R.Pawn);
                        if (ProcessData.bHasEffect)
                        {
                            CommonSpawnFeedDoUpdateFeedingCapacity(SpawnActor);
                        }
                        SpawnedCount++;
                    }
                    if(bIsDebug) Log("[AScriptAIProcessPOIActor SpawnAI] 生成怪物 " + R.SpawnSuccess + " MonsterType:" + Entry.MonsterType.ToString() + " SpawnTr:" + SpawnTr + 
                        " SpawnedCount:" + SpawnedCount + " MonsterTypeCapacityNow:" + MonsterTypeCapacityNow[Entry.MonsterType] + " TotalCapacityNow:"+ TotalCapacityNow);
                }
            }
            if(bIsDebug) Log("[AScriptAIProcessPOIActor Entry] SpawnedCount=" + SpawnedCount + " NumToSpawn:" + NumToSpawn + " CapVal:" + CapVal + " LoopCapacity:" + CurFlow.LoopCapacity);
            OutputStats();
            HandleLoopRecord();
            NextEntry();
        }
        else
        {
            CurrentSpawnCtx.MonsterType = Entry.MonsterType;
            CurrentSpawnCtx.CapacityValue = CapVal;
            CurrentSpawnCtx.OverrideTag = GetOverrideTag();
            CurrentSpawnCtx.RemainingCount = Count;
            CurrentSpawnCtx.PerSpawnDelay = Entry.SpawnKeepTime.GetRandomValue() / Count;
            CurrentSpawnCtx.Wave = Wave; 
            CurrentSpawnCtx.Entry = Entry;
            CurrentSpawnCtx.Level = Level; 
            if(bIsDebug) Log("[AScriptAIProcessPOIActor StartSpawnEntry] 准备刷怪 MonsterType=" + Entry.MonsterType.ToString() + " 数量=" + Count + " PerDelay=" + CurrentSpawnCtx.PerSpawnDelay + " ActorId: " + ActorId +" Name: " + GetName());
            SpawnOneMonster();
        }

    } 
    void HandleLoopRecord()
    {
        if (!RuntimeFlowList.IsValidIndex(CurrentFlowIndex))
        {
            if(bIsDebug) Warning("[AScriptAIProcessPOIActor] HandleLoopRecord CurrentFlowIndex:" + CurrentFlowIndex + " not IsValidIndex" + " RuntimeFlowList:" + RuntimeFlowList.Num());
            return;
        }
        FPOIFlow& CurFlow = RuntimeFlowList[CurrentFlowIndex];
        if (!CurFlow.WaveList.IsValidIndex(CurrentWaveIndex))
        {
            if(bIsDebug) Warning("[AScriptAIProcessPOIActor] HandleLoopRecord CurrentWaveIndex:" + CurrentWaveIndex + " not IsValidIndex" + " WaveList:" + CurFlow.WaveList.Num());
            return;
        }
        FPOIWave& Wave = CurFlow.WaveList[CurrentWaveIndex];
        FPOIGeneralTableRow LocalRow;
        if (!Wave.Template.GetRow(LocalRow)) { return; }
        if (CurFlow.RunSelectType == EPOISelectGroupType::Loop && CurrentEntryIndex == LocalRow.EntryList.Num() - 1)
        {
            if (CurrentLoopCycle == 0)
            {
                CurrentLoopCycle++;
                if(bIsDebug) Log("[AScriptAIProcessPOIActor] Loop模式 第 1 轮完成 -> 进入容量限制模式");
                if(CurrentLoopCycle == 1)
                {
                    TotalCapacityNow = 0;
                    MonsterTypeCapacityNow.Reset();
                }
            }
            else
            {
                if(bIsDebug) Log("[AScriptAIProcessPOIActor] Loop模式 第 " + CurrentLoopCycle + " 轮完成" + " TotalCapacityNow:" + TotalCapacityNow);
                CurrentLoopCycle++;
            }
        }
        if(bIsDebug) Log("[AScriptAIProcessPOIActor End StartSpawnEntry] CurrentFlowIndex:" + CurrentFlowIndex + " CurrentWaveIndex:" + CurrentWaveIndex + " CurrentEntryIndex:" + CurrentEntryIndex + " CurrentLoopCycle:"+ CurrentLoopCycle);
    }

    UFUNCTION()
    void OnMassEntitySpawnedComplete(FMassEntityHandle EntityHandle,AActor Actor)
    {
        APawn Pawn = Cast<APawn>(Actor);
        if(Pawn == nullptr)
        {
            if(bIsDebug) Warning("[AScriptAIProcessPOIActor OnMassEntitySpawnedComplete] Pawn nullptr 生成怪物失败");
            MassSpawnContextMap.Remove(EntityHandle);
            return;
        }
        bool FoundContext = MassSpawnContextMap.Contains(EntityHandle);
        if (!FoundContext)
        {
            if(bIsDebug) Warning("[AScriptAIProcessPOIActor] 警告：未找到MassEntity生成上下文 EntityHandle:" + NeonMassAI::GetEntityHandleDebugString(EntityHandle));
            return;
        }
        FMassSpawnContext Ctx = MassSpawnContextMap[EntityHandle];
        if(bIsDebug) Log("[AScriptAIProcessPOIActor OnMassEntitySpawnedComplete] 成功生成怪物 " + Ctx.MonsterType.ToString() + " Flow=" + Ctx.FlowIndex + " Wave=" + Ctx.WaveIndex + " Entry=" + Ctx.EntryIndex +" bFromSpawnKeepTime=" + Ctx.bFromSpawnKeepTime + " ActorId: " + ActorId +" Name: " + GetName());
        int Used = MonsterTypeCapacityNow.Contains(Ctx.MonsterType)? MonsterTypeCapacityNow[Ctx.MonsterType]: 0;
        if(!MonsterTypeCapacityNow.Contains(Ctx.MonsterType)) MonsterTypeCapacityNow.Add(Ctx.MonsterType, 0);
        MonsterTypeCapacityNow[Ctx.MonsterType] = Used + Ctx.CapacityValue;
        TotalCapacityNow += Ctx.CapacityValue;
        BindMonsterDeathEvent(Pawn, Ctx.MonsterType, Ctx.CapacityValue);
        // RecordSpawnOwnership(Pawn);
        if (ProcessData.bHasEffect && IsValid(Ctx.SpawnActor))
        {
            CommonSpawnFeedDoUpdateFeedingCapacity(Ctx.SpawnActor);
        }
        MassSpawnContextMap.Remove(EntityHandle);
    }
    UFUNCTION()
    void SpawnOneMonster()
    {
        if (CurrentSpawnCtx.RemainingCount <= 0)
        {
            if(bIsDebug) Log("[AScriptAIProcessPOIActor SpawnOneMonster] 当前条目刷怪完成" + " ActorId: " + ActorId +" Name: " + GetName());
            OutputStats(); HandleLoopRecord();NextEntry(); return;
        }

        AActor SpawnActor = GetRandomSpawnPointFromWave(CurrentSpawnCtx.Wave,CurrentSpawnCtx.Entry);
        if (SpawnActor == nullptr)
        {
            if(bIsDebug) Warning("[AScriptAIProcessPOIActor] 定时生成：无法找到出生点，跳过");
            CurrentSpawnCtx.RemainingCount--;
            System::SetTimer(this,"SpawnOneMonster",CurrentSpawnCtx.PerSpawnDelay,false);
            if(bIsDebug) Log("[AScriptAIProcessPOIActor SpawnOneMonster] RemainingCount:" + CurrentSpawnCtx.RemainingCount + " PerSpawnDelay: " + CurrentSpawnCtx.PerSpawnDelay + " ActorId: " + ActorId +" Name: " + GetName());
            return;
        }

        FTransform SpawnTr = GetSpawnTransform(CurrentSpawnCtx.MonsterType, SpawnActor);
        if(bMassEntityAI)
        {
            UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
            FNeonAISpawnRuntimeParameters SpawnRuntimeParameters;
            SpawnRuntimeParameters.SpawnTransform = SpawnTr;
            SpawnRuntimeParameters.SpawnType = ENeonAISpawnType::POI;
            SpawnRuntimeParameters.OverrideBehavior = CurrentSpawnCtx.OverrideTag;
            SpawnRuntimeParameters.Level = CurrentSpawnCtx.Level;
            FNeonMassAISpawnResult MassAISpawnResult;
            bool bSucc = MassAIEntitySubsystem.SpawnEntity(CurrentSpawnCtx.MonsterType,SpawnRuntimeParameters,MassAISpawnResult);
            if(bSucc)
            {
                FMassSpawnContext Ctx;
                Ctx.MonsterType = CurrentSpawnCtx.MonsterType;
                Ctx.CapacityValue = CurrentSpawnCtx.CapacityValue;
                Ctx.OverrideTag = CurrentSpawnCtx.OverrideTag;
                Ctx.FlowIndex = CurrentFlowIndex;
                Ctx.WaveIndex = CurrentWaveIndex;
                Ctx.EntryIndex = CurrentEntryIndex;
                Ctx.SpawnActor = SpawnActor;
                Ctx.bFromSpawnKeepTime = true;
                Ctx.Level = CurrentSpawnCtx.Level;
                MassSpawnContextMap.Add(MassAISpawnResult.EntityHandle, Ctx);
                MassAIEntitySubsystem.BindEntityActorSpawnedDelegate(MassAISpawnResult.EntityHandle,this,n"OnMassEntitySpawnedComplete");
            }
            else
            {
                if(bIsDebug) Warning("[AScriptAIProcessPOIActor SpawnOneMonster] MassAIEntitySubsystem.SpawnEntity 失败 " + CurrentSpawnCtx.MonsterType.ToString() + " SpawnTr: " + SpawnTr);
            }
        }
        else
        {
            FNeonAISpawnResult R = AISpawnSubsystem.SpawnAI(CurrentSpawnCtx.MonsterType, SpawnTr, CurrentSpawnCtx.OverrideTag);
            if (R.SpawnSuccess && R.Pawn != nullptr)
            {
                if(bIsDebug) Log("[AScriptAIProcessPOIActor SpawnOneMonster] 成功生成怪物 " + CurrentSpawnCtx.MonsterType.ToString() + " SpawnTr: " + SpawnTr);
                int Used = MonsterTypeCapacityNow.Contains(CurrentSpawnCtx.MonsterType)?MonsterTypeCapacityNow[CurrentSpawnCtx.MonsterType]:0;
                MonsterTypeCapacityNow[CurrentSpawnCtx.MonsterType] = Used + CurrentSpawnCtx.CapacityValue;
                TotalCapacityNow += CurrentSpawnCtx.CapacityValue;
                BindMonsterDeathEvent(R.Pawn, CurrentSpawnCtx.MonsterType, CurrentSpawnCtx.CapacityValue);
                // RecordSpawnOwnership(R.Pawn);
                if (ProcessData.bHasEffect)
                {
                    CommonSpawnFeedDoUpdateFeedingCapacity(SpawnActor);
                }
            }
            else
            {
                if(bIsDebug) Warning("[AScriptAIProcessPOIActor SpawnOneMonster] 怪物生成失败");
            }
        }
        CurrentSpawnCtx.RemainingCount--;
        if (CurrentSpawnCtx.RemainingCount > 0)
        {
            System::SetTimer(this,"SpawnOneMonster",CurrentSpawnCtx.PerSpawnDelay,false);
            if(bIsDebug) Log("[AScriptAIProcessPOIActor SpawnOneMonster] RemainingCount:" + CurrentSpawnCtx.RemainingCount + " PerSpawnDelay: " + CurrentSpawnCtx.PerSpawnDelay + " ActorId: " + ActorId +" Name: " + GetName());
        }
        else
        {
            HandleLoopRecord();
            NextEntry();
        }
    }

    void NextEntry()
    {
        CurrentEntryIndex++;
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] NextEntry EntryIndex=" + CurrentEntryIndex + " ActorId: " + ActorId +" Name: " + GetName());
        ScheduleNextEntry();
    }

    AActor GetRandomSpawnPointFromWave(FPOIWave& Wave,FPOIEntry& Entry)
    {
        UWorld World = GetWorld();
        if (World == nullptr) return nullptr;
        FGameplayTagContainerArray UseTags;
        bool bEntry = false;
        if (Entry.SpawnableTags.SpawnableTagContainers.Num() > 0 && Entry.SpawnableTags.AllSpawnableTagWeight > 0)
        {
            UseTags = Entry.SpawnableTags;
            bEntry = true;
        }
        else
        {
            UseTags = Wave.SpawnableTags;
        }
        if (UseTags.SpawnableTagContainers.Num() == 0)
        {
            if(bIsDebug) Log("[AScriptAIProcessPOIActor] GetRandomSpawnPointFromWave UseTags SpawnableTagContainers Num=0 UseTags  bEntry:" + bEntry);
            return nullptr;
        } 
        float Rnd = Math::RandRange(0.f, UseTags.AllSpawnableTagWeight);
        float Accum = 0.f;
        FGameplayTagContainer SelTags;
        for (auto& C : UseTags.SpawnableTagContainers)
        {
            Accum += C.SpawnWeight;
            if (Accum >= Rnd)
            {
                SelTags = C.SpawnableTags;
                break;
            }
        }
        CurrentSpawnables.Empty();
        for (auto& T : SelTags.GameplayTags)
        {
            NeonAISpawn::GetAllActorsWithInterfaceAndTag(World, UNeonAISpawnableInterface.Get(), T.GetTagName(), CurrentSpawnables, false);
        }
        if (CurrentSpawnables.Num() == 0) 
        {
            if(bIsDebug) Log("[AScriptAIProcessPOIActor]  GetRandomSpawnPointFromWave GetAllActorsWithInterfaceAndTag CurrentSpawnables Num=0 SelTags=" + SelTags.GameplayTags.Last().ToString());
            return nullptr;
        }   
        int32 RandIndex = Math::RandHelper(CurrentSpawnables.Num());
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] GetRandomSpawnPointFromWave Rnd=" + Rnd + " SelTags=" + SelTags.GameplayTags.Last().ToString() + " CurrentSpawnables:" + CurrentSpawnables.Num() + " RandIndex:" + RandIndex);
        return CurrentSpawnables[RandIndex];
    }

    void BindMonsterDeathEvent(APawn Pawn, FGameplayTag Type, int Cap)
    {
        FOnCharacterDeathPOIParam P; P.MonsterType=Type; P.CapacityValue=Cap;
        if(!DeadTotalCapacity.Contains(Pawn))
        {
            DeadTotalCapacity.Add(Pawn, P);
        }
        ANeonAICharacter Char = Cast<ANeonAICharacter>(Pawn);
        if (Char != nullptr)
        {
            Char.OnCharacterDeath.AddUFunction(this,n"OnMonsterDead");
            Char.OnDestroyed.AddUFunction(this,n"OnMonsterDeadDestroyed");
        }
    }
    void SendTaskData()
    {
        FTaskMessageStruct TaskMsgParamData;
        TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
        TaskMsgParamData.ItemActorId = ActorId;
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_KillSceneDestroyable, TaskMsgParamData);
    }
    UFUNCTION() void OnMonsterDead(ACharacter C) { ApplyMonsterDeath(Cast<APawn>(C)); }
    UFUNCTION() void OnMonsterDeadDestroyed(AActor A) { ApplyMonsterDeath(Cast<APawn>(A)); }
    void ApplyMonsterDeath(APawn Dead)
    {
        if (!IsValid(Dead) || !DeadTotalCapacity.Contains(Dead)) return;
        auto Param=DeadTotalCapacity[Dead];
        int Cur=MonsterTypeCapacityNow.Contains(Param.MonsterType)?MonsterTypeCapacityNow[Param.MonsterType]:0;
        Cur=Math::Max(0,Cur-Param.CapacityValue);
        if(!MonsterTypeCapacityNow.Contains(Param.MonsterType)) MonsterTypeCapacityNow.Add(Param.MonsterType, 0);
        MonsterTypeCapacityNow[Param.MonsterType]=Cur;
        TotalCapacityNow=Math::Max(0,TotalCapacityNow-Param.CapacityValue);
        UnbindPawn(Dead);
        DeadTotalCapacity.Remove(Dead);

        if(bIsDebug) Log("[AScriptAIProcessPOIActor] 怪物死亡 MonsterType=" + Param.MonsterType.ToString() + " curCap=" + Cur);
        OutputStats();
        if (bWaitingForLoopCapacity)
        {
            CheckLoopCapacity();
        }
        // RemoveSpawnOwnership(Dead);
        SendTaskData();
    }
    void RemoveSpawnOwnership(APawn Dead)
    {
        if (!IsValid(Dead)) return;
        if(SpawnOwnershipByPawn.Contains(Dead))
        {
             const FSpawnOwnerKey& K = SpawnOwnershipByPawn[Dead];
            if(FlowSpawnedPawns.Contains(K.FlowName))
            {
                FSpawnedPawnList& ListFlow = FlowSpawnedPawns[K.FlowName];
                for (int i = ListFlow.Pawns.Num() - 1; i >= 0; --i)
                {
                    if (ListFlow.Pawns[i].Get() == Dead)
                    {
                        ListFlow.Pawns.RemoveAt(i);
                        if(bIsDebug) Log("[AScriptAIProcessPOIActor] 怪物死亡 RemoveSpawnOwnership FlowSpawnedPawns" + Dead.GetName());
                        break;
                    }
                }
                if (ListFlow.Pawns.Num() > 0)
                    FlowSpawnedPawns.Add(K.FlowName, ListFlow);
                else
                    FlowSpawnedPawns.Remove(K.FlowName);
            }
            if(bIsDebug) Log("[AScriptAIProcessPOIActor] 怪物死亡 RemoveSpawnOwnership" + Dead.GetName());
            SpawnOwnershipByPawn.Remove(Dead);
        }
    }
    void RecordSpawnOwnership(APawn Pawn)
    {
        FPOIFlow& CurFlow = RuntimeFlowList[CurrentFlowIndex];
        const FName FlowName = CurFlow.FlowName;
        const int32 WaveIdx = CurrentWaveIndex;
        const int32 EntryIdx = CurrentEntryIndex;
        FSpawnOwnerKey Key;
        Key.FlowName = FlowName;
        Key.WaveIndex = WaveIdx;
        Key.EntryIndex = EntryIdx;
        SpawnOwnershipByPawn.Add(Pawn, Key);

        if(FlowSpawnedPawns.Contains(FlowName))
        {
            FSpawnedPawnList& FlowList = FlowSpawnedPawns[FlowName];
            FlowList.Pawns.Add(Pawn);
        }
        else
        {
            FSpawnedPawnList NewList;
            NewList.Pawns.Add(Pawn);
            FlowSpawnedPawns.Add(FlowName, NewList);
        }
    }
    void KillPawnServer(APawn& Pawn)
    {
        if (!HasAuthority() || Pawn == nullptr) return;
        FNeonDamageContext DamageContext;
        DamageContext.Damage = 10000000;
        // DamageContext.DamageTypeTag = JiGuangDamageConfig.DamageTypeTag;
        DamageContext.Instigator = GetOwner();
        DamageContext.DamageCauser = GetOwner();
        // DamageContext.CommonDamageInfo = JiGuangDamageConfig.CommonDamageInfo;
        UNeonHitCommon::ApplyDamage(Pawn, DamageContext);
    }
    void ForceKillList(const TArray<TWeakObjectPtr<APawn>>& List)
    {
        if (!HasAuthority()) return;
        for (int i = 0; i < List.Num(); ++i)
        {
            if (!List[i].IsValid()) continue;
            APawn P = List[i].Get();
            KillPawnServer(P);
        }
    }
    void AbandonFlow(const FName& FlowName)
    {
        if (!HasAuthority()) return;
        TArray<TWeakObjectPtr<APawn>> Empty;
        if(FlowSpawnedPawns.Contains(FlowName))
        {
             Empty = FlowSpawnedPawns[FlowName].Pawns;
        }
        // 停止该 Flow 的定时器（如果是当前 Flow）
        if (RuntimeFlowList.IsValidIndex(CurrentFlowIndex) && RuntimeFlowList[CurrentFlowIndex].FlowName == FlowName)
        {
            StopWaitingForLoopCapacity();
            ClearTimer();
        }
        // 强制击杀
        ForceKillList(Empty);
    }
    FNeonAICharacterConfigTableRow GetMonsterProperty(FGameplayTag Type)
    {
        FNeonAICharacterConfigTableRow Out;
        AIManager.GetCharacterConfigTableRow(Type,Out);
        return Out;
    }
    FGameplayTag GetOverrideTag()
    {
        const UNeonAIBehaviorSettings BehaviorSettings = UNeonAIBehaviorSettings::Get();
        if (BehaviorSettings != nullptr)
        {
            if (ProcessData.Behavior==EBehavior::MoveToArea) return BehaviorSettings.BehaviorPatrolToAreaTag;
            return BehaviorSettings.BehaviorForceCombatTag;
        }
        return FGameplayTag();
    }
    FTransform GetSpawnTransform(FGameplayTag Type, AActor SpawnPt)
    {
        if (SpawnPt.IsA(ANeonAISpawnPoint))
        {
            auto P = Cast<ANeonAISpawnPoint>(SpawnPt);
            FTransform Tr = P.GetActorTransform();
            FNavAgentProperties Props;
            if (AISpawnSubsystem!=nullptr) Props = AISpawnSubsystem.GetNavAgentPropertiesRefBySpawnTag(Type);
            Tr.SetLocation(P.GetSpawnRandomLocationOffset(Props));
            // Tr.SetRotation(FQuat(P.GetSpawnRandomDeflection()));
            Tr.SetScale3D(FVector::OneVector);
            return Tr;
        }
        if (SpawnPt.IsA(ANeonAISpawnArea))
        {
            auto A = Cast<ANeonAISpawnArea>(SpawnPt);
            FVector Loc = A.GetActorLocation();
            FNavAgentProperties Props;
            if (AISpawnSubsystem!=nullptr) Props = AISpawnSubsystem.GetNavAgentPropertiesRefBySpawnTag(Type);
            if (A.GetAreaValidRandomPoints(Loc,Props))
                return FTransform(A.GetActorRotation(), Loc);
                // return FTransform(FRotator(0,Math::RandRange(0,360),0),Loc);
            FTransform Tr = A.GetActorTransform();
            Tr.SetScale3D(FVector::OneVector);
            return Tr;
        }
        if (SpawnPt.IsA(ANeonAISpawnTroop))
        {
            auto T = Cast<ANeonAISpawnTroop>(SpawnPt);
            FTransform Ft = T.GetPathLocation(0);
            Ft.SetLocation(Ft.GetLocation() + T.GetRandomOffsetLocation());
            Ft.SetScale3D(FVector::OneVector);
            return Ft;
        }
        return SpawnPt.GetActorTransform();
    }
    void OutputStats()
    {
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] === 当前存活怪物统计 ===");
        for (auto& Pair: MonsterTypeCapacityNow)
            if(bIsDebug) Log("[AScriptAIProcessPOIActor] " + Pair.GetKey().ToString() + " : " + Pair.GetValue());
        if(bIsDebug) Log("[AScriptAIProcessPOIActor] TotalCapNow=" + TotalCapacityNow);
        // OutputFlowSpawnedPawns();
    }
    void OutputFlowSpawnedPawns()
    {
        for (auto& Pair: FlowSpawnedPawns)
        {
            FName FlowName = Pair.GetKey();
            FSpawnedPawnList& ListFlow = Pair.GetValue();
            int32 Count = ListFlow.Pawns.Num();
            int32 ValidCount = 0;
            for (int i = ListFlow.Pawns.Num() - 1; i >= 0; --i)
            {
                APawn Pawn = ListFlow.Pawns[i].Get();
                if(IsValid(Pawn))
                {
                    ValidCount ++;
                    if(bIsDebug) Log("[AScriptAIProcessPOIActor] FlowName:" + FlowName + " Current:" + i + " Pawn: " + Pawn.GetName());
                }
            }
            if(bIsDebug) Log("[AScriptAIProcessPOIActor] FlowName:" + FlowName + " ValidCount:" +  ValidCount + "/" + Count);
        }
    }
    AScriptAIProcessPOIActor()
    {
#if EDITOR
        CheckAssets_Internal(true);
#endif EDITOR
    }
#if EDITOR
	UFUNCTION(BlueprintOverride)
	FGameplayTagContainer CheckAssets(bool IsPostLoad)
	{
        return CheckAssets_Internal(IsPostLoad);
    }
    FGameplayTagContainer CheckAssets_Internal(bool IsPostLoad)
	{
        FGameplayTagContainer AllReferenceSpawnableTags;
        if(IsValid(ProcessData))
        {
            for (FPOIFlow& LocalFlow : ProcessData.FlowList)
            {
                for (FPOIWave& LocalWave : LocalFlow.WaveList)
                {
                    bool bWaveST = false;
                    for (auto& Entry : LocalWave.EntryList)
                    {
                        if (Entry.SpawnableTags.SpawnableTagContainers.Num() <= 0 || Entry.SpawnableTags.AllSpawnableTagWeight <= 0)
                        {
                            bWaveST = true;
                        }
                        for (auto& C : Entry.SpawnableTags.SpawnableTagContainers)
                        {
                            AllReferenceSpawnableTags.AppendTags(C.SpawnableTags);
                        }
                    }
                    if(bWaveST)
                    {
                        for (auto& C : LocalWave.SpawnableTags.SpawnableTagContainers)
                        {
                            AllReferenceSpawnableTags.AppendTags(C.SpawnableTags);
                        }
                    }
                }
            }
        }
        return AllReferenceSpawnableTags;
	}
#endif EDITOR
}

