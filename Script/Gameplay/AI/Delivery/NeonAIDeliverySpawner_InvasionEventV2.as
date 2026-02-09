// 最大尝试生成位置失败次数
const int32 MaxFailedTryGenerateLocationCountCVar = 10;
// 每帧最大生成AI数量
const int32 CVarMaxSpawnAINumPerFrame = 5;
const int32 INDEX_NONE = -1;

class UNeonAIDeliverySpawner_InvasionEventV2 : UNeonAIInvasionScriptSpawnerBase
{
    access Delivery = private, UNeonAIDeliverySubsystem;
    access Internal = private;

    UFUNCTION(BlueprintOverride)
    access:Delivery
    void Initialize(UNeonAISpawnerSubsystemBase DeliverySubsystem)
    {
        if (IsValid(DeliverySubsystem))
        {
            auto _World = FAngelscriptGameThreadScopeWorldContext(DeliverySubsystem.GetWorld());
            auto GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
            if (IsValid(GameplayMessageSubsystem))
            {
                InvasionMessageHandle = GameplayMessageSubsystem.RegisterListener(
                    InvasionEventTag,
                    this,
                    n"OnInvasionEventBegin",
                    FNeonAIInvasionEventData()
                );
            }
            else
            {
                Error("GameplayMessageSubsystem is not valid");
            }
        }
        else
        {
            Error("DeliverySubsystem is not valid");
        }
    }

    UFUNCTION(BlueprintOverride)
    access:Delivery
    void Reset()
    {
        ResetRuntimeData();
    }

    UFUNCTION(BlueprintOverride)
    bool IsActive() const
    {
        if (bActive && IsValid(CachedInvasionSubsystem))
        {
            if (CachedInvasionEventData.IsSet())
            {
                float64 CurrentTime = CachedInvasionSubsystem.GetWorld().GetTimeSeconds();
                float InvasionStartTime = CachedInvasionEventData.GetValue().StartTime;
                return CurrentTime >= InvasionStartTime;
            }   
        }
        return false;
    }

    // 激活时BP_Tick才会执行
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        UpdatePendingTimeInfos(DeltaTime);

        if (IsSpawnFinished())
        {
            NotifyInvasionEventEnd();
        }
    }

    UFUNCTION(BlueprintOverride)
    bool ShouldGenerateLocation() const
    {
        return IsValid(TransformGenerator) && !IsLocationGenerateFinished();
    }

    UFUNCTION(BlueprintOverride)
    bool ShouldProcessSpawning() const
    {
        return SpawnParams.Num() != SpawnResults.Num();
    }

    UFUNCTION()
    access:Internal
    void OnInvasionEventBegin(FGameplayTag EventTag, FNeonAIInvasionEventData EventData)
    {
        if(nullptr != EventData.Instigator)//#67961 【刷怪】入侵事件 - 在世界场景设置提供一个开关快捷配置。默认不开启
        {
            UWorld LocalWorld = EventData.Instigator.Get().GetWorld();
            if(nullptr != LocalWorld)
            {
                ALyraWorldSettings LyraWorldSettings = Cast<ALyraWorldSettings>(LocalWorld.GetWorldSettings());
                if (nullptr != LyraWorldSettings && true == LyraWorldSettings.DisableInvasionEvnet)
                {
                    return;
                }
            }
        }

        if (bActive && IsValid(CachedInvasionSubsystem))
        {
            ResetRuntimeData();
            CachedInvasionEventData.Set(EventData);
            CachedInvasionSubsystem.OnInvasionEventBegin(EventData);
            StartWave();
            const UWorld World = CachedInvasionSubsystem.GetWorld();
            auto GameState = World.GetGameState();
            if (IsValid(GameState))
            {
                UNeonGameplayEventComponent GameplayEventComponent = GameState.GetComponentByClass(UNeonGameplayEventComponent);
                if (IsValid(GameplayEventComponent))
                {
                    auto InvasionEvent = GameplayEventComponent.CreateGameplayEvent(IsValid(InvasionEventClass) ? InvasionEventClass : UNeonGameplayEvent_AIInvasion);
                    if (IsValid(InvasionEvent) && GameplayEventComponent.AddGameplayEvent(InvasionEvent))
                    {
                        InvasionEvent.EventTag = InvasionEventTag;
                        InvasionEvent.TriggerActor = CachedInvasionEventData.GetValue().Trigger;
                        InvasionEvent.InstigatorActor = CachedInvasionEventData.GetValue().Instigator;
                        InvasionEvent.TriggerLocation = CachedInvasionEventData.GetValue().TriggerTransform.GetLocation();
                        InvasionEvent.InstigatorLocation = CachedInvasionEventData.GetValue().InstigatorTransform.GetLocation();
                        InvasionEvent.MarkDirty();
                        CachedInvasionEventObject = Cast<UNeonGameplayEvent_AIInvasion>(InvasionEvent);
                    }
                }
            }
        }
    }

    void NotifyInvasionEventEnd()
    {
        if (IsValid(CachedInvasionSubsystem))
        {
            CachedInvasionSubsystem.OnInvasionEventEnd(CachedInvasionEventData.GetValue());
        }
        if (IsValid(CachedInvasionEventObject.Get()))
        {
            const UWorld World = CachedInvasionSubsystem.GetWorld();
            auto GameState = World.GetGameState();
            if (IsValid(GameState))
            {
                UNeonGameplayEventComponent GameplayEventComponent = GameState.GetComponentByClass(UNeonGameplayEventComponent);
                if (IsValid(GameplayEventComponent))
                {
                    GameplayEventComponent.DestroyGameplayEvent(CachedInvasionEventObject.Get());
                }
            }
            CachedInvasionEventObject = nullptr;
        }
        CachedInvasionEventData.Reset();
    }

    access:Internal
    void ResetRuntimeData()
    {
        CachedInvasionEventData.Reset();
        SpawnParams.Reset();
        SpawnResults.Reset();
        PendingSpawnTimeInfos.Reset();
        WaveSpawnParam.Reset();
        GroupSpawnParam.Reset();
        CachedInvasionEventObject = nullptr;
        FailedTryGeneratedLocationCount = 0;
        if (IsValid(TransformGenerator))
        {
            TransformGenerator.Reset();
        }
    }

    access:Internal
    bool IsLocationGenerateFinished() const
    {
        if (InvasionWaveConfigMap.Contains(RealChosedDifficultyLevel))
        {
            return WaveSpawnParam.WaveIndex == InvasionWaveConfigMap[RealChosedDifficultyLevel].WaveConfigs.Num();
        }
        else
        {
            Warning(f"InvasionWaveConfigMap not contain difficulty level: {RealChosedDifficultyLevel}");
        }
        return true;
    }

    bool IsCurrentWaveLocationGenerateFinished()
    {
        if (GroupSpawnParam.IsValid())
        {
            return GroupSpawnParam.GroupIndex >= WaveSpawnParam.GroupNum;
        }
        return true;
    }

    bool IsCurrentGroupLocationGenerateFinished()
    {
        if (GroupSpawnParam.IsValid())
        {
            return GroupSpawnParam.LocationGeneratedNum >= GroupSpawnParam.GroupConfig.GetValue().GetTotalNum();
        }
        return false;
    }

    bool IsSpawnFinished() const
    {
        return IsLocationGenerateFinished() && SpawnParams.Num() == SpawnResults.Num();
    }

    int32 GetWaveNum()
    {
        if (InvasionWaveConfigMap.Contains(RealChosedDifficultyLevel))
        {
            return InvasionWaveConfigMap[RealChosedDifficultyLevel].WaveConfigs.Num();
        }
        return 0;
    }

    access:Internal
    bool StartWave()
    {
        if (IsValid(CachedInvasionSubsystem) && CachedInvasionEventData.IsSet())
        {
            auto _World = FAngelscriptGameThreadScopeWorldContext(CachedInvasionSubsystem.GetWorld());
            CachedDifficultyLevel = Neon::GetGameDifficultyLevel();
            RealChosedDifficultyLevel = InvasionWaveConfigMap.Contains(CachedDifficultyLevel) ? CachedDifficultyLevel : EGameDifficultyLevel::None;
            if (RealChosedDifficultyLevel == EGameDifficultyLevel::None)
            {
                Warning(f"InvasionWaveConfigMap not contain difficulty level: {CachedDifficultyLevel}");
                for (const auto& Pair : InvasionWaveConfigMap)
                {
                    RealChosedDifficultyLevel = Pair.GetKey();
                    Warning(f"GameDifficultyLevel : {CachedDifficultyLevel} RealChosedDifficultyLevel : {RealChosedDifficultyLevel}");
                    break;
                }
            }
            return GotoNextWave();
        }
        return false;
    }

    access:Internal
    bool GotoNextWave(bool bResetGroup = false)
    {
        const int32 WaveNum = GetWaveNum();
        if (!IsValid(CachedInvasionSubsystem) || WaveNum <= 0 || WaveSpawnParam.WaveIndex == WaveNum)
        {
            return false;
        }
        const float64 CurrentTime = CachedInvasionSubsystem.GetWorld().GetTimeSeconds();
        int32 NextWaveIndex = INDEX_NONE;
        if (WaveSpawnParam.WaveConfig.IsSet())
        {
            if (WaveSpawnParam.WaveEndTime < 0.f)
            {
                WaveSpawnParam.WaveEndTime = CurrentTime;
            }
            const float WaveInterval = WaveSpawnParam.WaveConfig.GetValue().GetNextWaveInterval();
            if (CurrentTime >= WaveSpawnParam.WaveEndTime + WaveInterval)
            {
                NextWaveIndex = WaveSpawnParam.WaveIndex + 1;
            }
            else
            {
                // Wait for interval
                return false;
            }
        }
        else
        // Wave initialize
        {
            NextWaveIndex = 0;
        }

        WaveSpawnParam.Reset();
        if (bResetGroup)
        {
            GroupSpawnParam.Reset();
        }
        WaveSpawnParam.WaveIndex = NextWaveIndex;

        if (NextWaveIndex < 0 || NextWaveIndex >= WaveNum)
        {
            return false;
        }
        const auto& WaveConfig = InvasionWaveConfigMap[RealChosedDifficultyLevel].WaveConfigs[WaveSpawnParam.WaveIndex];
        WaveSpawnParam.WaveStartTime = CurrentTime;
        const int32 PlayerNum = CachedInvasionSubsystem.GetWorld().GetPlayerControllerNum();
        WaveSpawnParam.GroupNum = WaveConfig.GetTotalGroupNum(CachedInvasionSubsystem.GetWorld());
        WaveSpawnParam.WaveConfig.Set(WaveConfig);
        return GotoNextGroup();
    }

    access:Internal
    bool GotoNextGroup()
    {
        if (!IsValid(CachedInvasionSubsystem) || !WaveSpawnParam.IsValid())
        {
            return false;
        }

        int32 NextGroupIndex = INDEX_NONE;
        if (GroupSpawnParam.IsValid())
        {
            const float GroupInterval = GroupSpawnParam.GroupConfig.GetValue().NextInterval;
            const float64 CurrentTime = CachedInvasionSubsystem.GetWorld().GetTimeSeconds();
            if (CurrentTime < GroupSpawnParam.GroupStartTime + GroupInterval)
            {
                // Group Interval
                return false;
            }
            NextGroupIndex = GroupSpawnParam.GroupIndex + 1;
        }
        else
        {
            NextGroupIndex = 0;
        }

        GroupSpawnParam.Reset();
        GroupSpawnParam.GroupIndex = NextGroupIndex;
        
        if (NextGroupIndex < 0 || NextGroupIndex >= WaveSpawnParam.GroupNum)
        {
            return false;
        }

        GroupSpawnParam.WaveIndex = WaveSpawnParam.WaveIndex;
        GroupSpawnParam.GroupStartTime = CachedInvasionSubsystem.GetWorld().GetTimeSeconds();
        GroupSpawnParam.GroupConfig.Set(WaveSpawnParam.WaveConfig.GetValue().GetGroupConfig(NextGroupIndex, CachedInvasionSubsystem.GetWorld()));
        return true;

    }

    access:Internal
    bool CanSpawnNextEntity()
    {
        if (!PendingSpawnTimeInfos.IsEmpty())
        {
            FNeonAIDeliverySpawnTimeInfo& SpawnTimeInfo = PendingSpawnTimeInfos[0];
            if (SpawnTimeInfo.SpawnTime <= 0.f)
            {
                return true;
            }
        }
        return false;
    }

    // TODO:优化下数组操作逻辑，使用封装的队列结构
    access:Internal
    bool GetNextSpawnParamTimeInfo(FNeonAIDeliverySpawnTimeInfo& SpawnTimeInfo)
    {
        if (!PendingSpawnTimeInfos.IsEmpty())
        {
            SpawnTimeInfo = PendingSpawnTimeInfos[0];
            PendingSpawnTimeInfos.RemoveAt(0);
            return true;
        }
        return false;
    }

    bool IsCurrentGroupValid()
    {
        return GroupSpawnParam.IsValid() && GroupSpawnParam.GroupIndex < WaveSpawnParam.GroupNum;
    }

    UFUNCTION(BlueprintOverride)
    bool GenerateLocation_Sync(float DeltaTime)
    {
        if (IsCurrentGroupLocationGenerateFinished())
        {
            if (!GotoNextGroup())
            {
                return false;
            }
        }

        if (IsCurrentWaveLocationGenerateFinished())
        {
            if (!GotoNextWave())
            {
                return false;
            }
        }

        if (!ensure(IsCurrentGroupValid()))
        {
            return false;
        }
        
        const int32 OldLocationGeneratedNum = SpawnParams.Num();
        const FNeonAITransformGeneratorParam TransformGeneratorParam = GetTransformGeneratorParam();
        //if (!ensure(TransformGeneratorParam.AgentParams.Num() > 0))
        if (TransformGeneratorParam.AgentParams.Num() <= 0)
        {
            Log(f"UNeonAIDeliverySpawner_InvasionEventV2 {GetName()} Wave: {WaveSpawnParam.WaveIndex} Group: {GroupSpawnParam.GroupIndex} GenerateLocation_Sync AgentParams Num <= 0");
            return false;
        }
        TransformGenerator.GenerateTransforms(CachedInvasionSubsystem.GetWorld(), TransformGeneratorParam, SpawnParams);
        const int32 NewLocationGeneratedNum = SpawnParams.Num();
        GroupSpawnParam.LocationGeneratedNum += NewLocationGeneratedNum - OldLocationGeneratedNum;

        if (NewLocationGeneratedNum > OldLocationGeneratedNum)
        {
            int32 CurrentClusterIndex = INDEX_NONE;
            // TODO:改为从SpawnParam回调触发
            UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint ClusterGenerator = Cast<UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint>(TransformGenerator);
            if (IsValid(ClusterGenerator))
            {
                const TArray<FVector>& CenterPoints = ClusterGenerator.GetCenterPoints();
                CurrentClusterIndex = CenterPoints.Num() > 0 ? CenterPoints.Num() - 1 : INDEX_NONE;
                if (ensure(CurrentClusterIndex != INDEX_NONE))
                {
                    const FVector ClusterCenter = CenterPoints[CurrentClusterIndex];

                    if (IsValid(CachedInvasionEventObject.Get()))
                    {
                        CachedInvasionEventObject.Get().AddClusterEntry(CurrentClusterIndex, ClusterCenter, NewLocationGeneratedNum - OldLocationGeneratedNum);
                    }
                }
            }

            float CurrentTimeStamp = CachedInvasionSubsystem.GetWorld().GetTimeSeconds();
            for (int32 i = OldLocationGeneratedNum; i < NewLocationGeneratedNum; i++)
            {
                GroupSpawnParam.RestoreTimeStamp(CurrentTimeStamp);
                const float LastSpawnTime = PendingSpawnTimeInfos.IsEmpty() ? 0.f : PendingSpawnTimeInfos.Last().SpawnTime;
                const float NextSpawnTime = GroupSpawnParam.GetEntitySpawnInterval(LastSpawnTime, CurrentTimeStamp);
                
                FNeonAIDeliverySpawnTimeInfo TimeInfo;
                TimeInfo.SpawnTime = NextSpawnTime;
                TimeInfo.SpawnParamIndex = i;
                TimeInfo.GroupIndex = GroupSpawnParam.GroupIndex;
                TimeInfo.WaveIndex = WaveSpawnParam.WaveIndex;
                TimeInfo.ClusterIndex = CurrentClusterIndex;
                PendingSpawnTimeInfos.Add(TimeInfo);
                GroupSpawnParam.AdvanceEntityIndex();
            }
        }
        else
        {
            FailedTryGeneratedLocationCount++;
            if (FailedTryGeneratedLocationCount >= MaxFailedTryGenerateLocationCountCVar)
            {
                Error(f"UNeonAIDeliverySpawner_InvasionEvent: Failed to generate location for cluster %{GroupSpawnParam.GroupIndex}. Totally generated location num: %{OldLocationGeneratedNum}, Total failed count: %{FailedTryGeneratedLocationCount}");
                NotifyInvasionEventEnd();
            }
            else
            {
                Log(f"UNeonAIDeliverySpawner_InvasionEvent: Failed to generate location for cluster %{GroupSpawnParam.GroupIndex}. Totally generated location num: %{OldLocationGeneratedNum}, Total failed count: %{FailedTryGeneratedLocationCount}");
            }
        }
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void ProcessSpawning(float DeltaTime)
    {
        int32 CurrentSpawnAINum = 0;
        while (CurrentSpawnAINum < CVarMaxSpawnAINumPerFrame && CanSpawnNextEntity())
        {
            FNeonAIDeliverySpawnTimeInfo SpawnTimeInfo;
            if (!ensure(GetNextSpawnParamTimeInfo(SpawnTimeInfo)))
            {
                Warning(f"UNeonAIDeliverySpawner_InvasionEventV2 GetNextSpawnParamTimeInfo Failed");
            }
            const int32 SpawnIndex = SpawnTimeInfo.SpawnParamIndex;

            if (ensure(SpawnIndex >= 0 && SpawnIndex < SpawnParams.Num()))
            {
                FNeonAIDeliverySpawnAdditionalParams AdditionalSpawnParams;
                AdditionalSpawnParams.BehaviorState = OverrideBehaviorState;
                AdditionalSpawnParams.SpawnType = ENeonAISpawnType::Chase;
                AdditionalSpawnParams.bSpawnAsEntity = true;

                auto& SpawnParam = SpawnParams[SpawnIndex];
                FNeonAIDeliverySpawnResult SpawnResult = CachedDeliverySubsystem.SpawnAI(SpawnParam, AdditionalSpawnParams);
                if (IsValid(SpawnResult.SpawnedObject.Get()))
                {
                    SpawnResults.Add(SpawnResult);
                    CurrentSpawnAINum++;
                }
            }

            if (SpawnTimeInfo.ClusterIndex != INDEX_NONE && (PendingSpawnTimeInfos.IsEmpty() || PendingSpawnTimeInfos[0].ClusterIndex != SpawnTimeInfo.ClusterIndex))
            {
                FNeonAIDeliveryClusterRemoveTimeInfo ClusterRemoveInfo(SpawnTimeInfo.ClusterIndex, InvasionWaveConfigMap[RealChosedDifficultyLevel].ClusterRetentionTime);
                PendingClusterRemoveTimeInfos.Add(ClusterRemoveInfo);
            }
        }
    }

    FNeonAITransformGeneratorParam GetTransformGeneratorParam()
    {
        FNeonAITransformGeneratorParam TransformGeneratorParam;
        if (IsValid(CachedInvasionSubsystem) && IsCurrentGroupValid())
        {
            auto _World = FAngelscriptGameThreadScopeWorldContext(CachedInvasionSubsystem.GetWorld());
            UNeonAISpawnSubsystem NeonAISpawnSubsystem = UNeonAISpawnSubsystem::Get();

            TransformGeneratorParam.AgentParams.SetNum(GroupSpawnParam.GroupConfig.GetValue().EntityConfigs.Num());
            int32 AlreadyGeneratedNum = GroupSpawnParam.LocationGeneratedNum;
            const bool bHasAlreadyGenerated = AlreadyGeneratedNum > 0;
            TArray<int32> InvalidAgentParamIndices;

            for (int32 i = 0; i < TransformGeneratorParam.AgentParams.Num(); i++)
            {
                FNeonAITransformGeneratorParam_AgentParam& AgentParam = TransformGeneratorParam.AgentParams[i];
                auto& EntityConfig = GroupSpawnParam.GroupConfig.GetValue().EntityConfigs[i];
                AgentParam.Type = EntityConfig.EntityTag;
                AgentParam.RequestNum = EntityConfig.Num;

                if (AlreadyGeneratedNum > 0)
                {
                    int32 SubNum = Math::Min(AgentParam.RequestNum, AlreadyGeneratedNum);
                    AgentParam.RequestNum -= SubNum;
                    AlreadyGeneratedNum -= SubNum;
                }

                if (AgentParam.RequestNum <= 0)
                {
                    InvalidAgentParamIndices.Add(i);
                    continue;
                }

                if (ensure(IsValid(NeonAISpawnSubsystem)))
                {
                    AgentParam.AgentProperties = NeonAISpawnSubsystem.GetNavAgentPropertiesRefBySpawnTag(AgentParam.Type);
                }
            }

            // 修正：从后往前删除，避免索引错位
            if (bHasAlreadyGenerated && InvalidAgentParamIndices.Num() > 0)
            {
                for (int32 idx = InvalidAgentParamIndices.Num() - 1; idx >= 0; --idx)
                {
                    TransformGeneratorParam.AgentParams.RemoveAt(InvalidAgentParamIndices[idx]);
                }
            }

            TransformGeneratorParam.Center = CachedInvasionEventData.GetValue().TriggerTransform.GetLocation();
            TransformGeneratorParam.MinRadius = MinRadius;
            TransformGeneratorParam.MaxRadius = MaxRadius;
            TransformGeneratorParam.InstigatorLocation = CachedInvasionEventData.GetValue().InstigatorTransform.GetLocation();
        }
        else
        {
            Error("UNeonAIDeliverySpawner_InvasionEventV2: ClusterSpawnParam is invalid");
        }
        return TransformGeneratorParam;
    }

    // 更新PendingTimeInfo
    access:Internal
    void UpdatePendingTimeInfos(float DeltaTime)
    {
        for (int32 Index = 0; Index < PendingSpawnTimeInfos.Num(); Index++)
        {
            FNeonAIDeliverySpawnTimeInfo& SpawnTimeInfo = PendingSpawnTimeInfos[Index];
            SpawnTimeInfo.SpawnTime -= DeltaTime;
        }

        TArray<int32> IndexToRemoves;
        for (int32 Index = 0; Index < PendingClusterRemoveTimeInfos.Num(); Index++)
        {
            FNeonAIDeliveryClusterRemoveTimeInfo& ClusterRemoveTimeInfo = PendingClusterRemoveTimeInfos[Index];
            ClusterRemoveTimeInfo.RetentionTime -= DeltaTime;

            if (ClusterRemoveTimeInfo.RetentionTime <= 0.f)
            {
                if (IsValid(CachedInvasionEventObject.Get()))
                {
                    CachedInvasionEventObject.Get().RemoveClusterEntry(ClusterRemoveTimeInfo.ClusterIndex);
                }
                IndexToRemoves.Add(Index);
            }
        }
        for (const int32 IndexToRemove : IndexToRemoves)
        {
            PendingClusterRemoveTimeInfos.RemoveAtSwap(IndexToRemove);
        }
    }

    UPROPERTY(EditAnywhere, Meta = (Categories = "Event.AI.Invasion"))
    FGameplayTag InvasionEventTag = GameplayTags::Event_AI_Invasion;

    UPROPERTY(EditDefaultsOnly)
    TSubclassOf<UNeonGameplayEvent_AIInvasion> InvasionEventClass;

    UPROPERTY(EditAnywhere, Meta = (Categories = "AI.Behavior"))
    FGameplayTag OverrideBehaviorState = GameplayTags::AI_Behavior_ForceCombat;

    UPROPERTY(EditAnywhere)
    TMap<EGameDifficultyLevel, FNeonAIDeliverySpawnConfig> InvasionWaveConfigMap;

    // 生成最小半径
    UPROPERTY(EditAnywhere, Meta=(ClampMin="0", UIMin="0"))  
    float MinRadius = 1500.0f;

    // 生成最大半径
    UPROPERTY(EditAnywhere, Meta=(ClampMin="0", UIMin="0"))  
    float MaxRadius = 5000.0f;

    access:Internal
    FGameplayMessageListenerHandle InvasionMessageHandle;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    TOptional<FNeonAIInvasionEventData> CachedInvasionEventData;

    UPROPERTY(Transient, NotEditable)
    access:Delivery
    TObjectPtr<UNeonGameplayEvent_AIInvasion> CachedInvasionEventObject;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    EGameDifficultyLevel CachedDifficultyLevel = EGameDifficultyLevel::None;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    TArray<FNeonAIDeliverySpawnParam> SpawnParams;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    TArray<FNeonAIDeliverySpawnResult> SpawnResults;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    FNeonAIDeliveryWaveSpawnParam WaveSpawnParam;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    FNeonAIDeliveryGroupSpawnParam GroupSpawnParam;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    TArray<FNeonAIDeliverySpawnTimeInfo> PendingSpawnTimeInfos;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    TArray<FNeonAIDeliveryClusterRemoveTimeInfo> PendingClusterRemoveTimeInfos;

    access:Internal
    int32 FailedTryGeneratedLocationCount = 0;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    EGameDifficultyLevel RealChosedDifficultyLevel = EGameDifficultyLevel::None;
};