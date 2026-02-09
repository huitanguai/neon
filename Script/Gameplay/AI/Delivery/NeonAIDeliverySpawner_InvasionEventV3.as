// 最大尝试生成位置失败次数
const int32 MaxFailedTryGenerateLocationCountCVar = 10;
// 每帧最大生成AI数量
const int32 CVarMaxSpawnAINumPerFrame = 5;
const int32 INDEX_NONE = -1;

class UNeonAIDeliverySpawner_InvasionEventV3 : UNeonAIInvasionScriptSpawnerBase
{
    access Delivery = private, UNeonAIDeliverySubsystem;
    access Internal = private;

#if EDITOR
	void RecalculateWeightPercent()
	{
		for (auto& Pair : InvasionWaveConfig)
		{
			EGameDifficultyLevel DifficultyLevel = Pair.GetKey();
			FNeonAIDeliverySpawnConfig& SpawnConfig = InvasionWaveConfig[DifficultyLevel];
			for (auto& WaveConfig : SpawnConfig.WaveConfigs)
			{
				WaveConfig.bUseTemplate = true;
				float TotalWeight = 0.f;
				for (auto& TemplateConfig : WaveConfig.TemplatePoolConfig.TemplateConfigs)
				{
					if (TemplateConfig.Weight > 0.f)
					{
						TotalWeight += TemplateConfig.Weight;
					}
				}
				if (TotalWeight <= 0.f)
				{
					for (auto& TemplateConfig : WaveConfig.TemplatePoolConfig.TemplateConfigs)
					{
						TemplateConfig.WeightPercent = 0.f;
					}
				}
				else
				{
					for (auto& TemplateConfig : WaveConfig.TemplatePoolConfig.TemplateConfigs)
					{
						if (TemplateConfig.Weight > 0.f)
						{
							TemplateConfig.WeightPercent = TemplateConfig.Weight * 100.f / TotalWeight;
						}
						else
						{
							TemplateConfig.WeightPercent = 0.f;
						}
					}
				}
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	void OnPostLoad()
	{
		RecalculateWeightPercent();
	}

	UFUNCTION(BlueprintOverride)
	void OnPostEditChangeProperty(FName PropertyName, FName MemberName)
	{
		if (MemberName == n"InvasionWaveConfig")
		{
			RecalculateWeightPercent();
		}
	}
#endif // EDITOR

    UFUNCTION(BlueprintOverride)
    access:Delivery
    void Initialize(UNeonAISpawnerSubsystemBase DeliverySubsystem)
    {
        if (IsValid(DeliverySubsystem))
        {
            Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} Initialize");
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
            Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} OnInvasionEventBegin");
            ResetRuntimeData();
            CachedInvasionEventData.Set(EventData);
            if (nullptr != EventData.Trigger)
            {
                FirstGroupOverrideCenter = EventData.Trigger.Get().GetActorLocation();
                bHasFirstGroupOverride = true;
            }
            else
            {
                FirstGroupOverrideCenter = EventData.TriggerTransform.GetLocation();
                bHasFirstGroupOverride = true;
            }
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
                        Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} AddGameplayEvent {InvasionEventClass.Get().GetName()}");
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
            Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} OnInvasionEventEnd");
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

                    GameplayEventComponent.DelayDestroyGameplayEvent(CachedInvasionEventObject.Get(), CachedInvasionSubsystem.GetInvasionEventConfig().EffectResidualTime);
                    Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} DestroyGameplayEvent {InvasionEventClass.Get().GetName()}");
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
        ReadyToSpawnTimeInfos.Reset();
        PendingSpawnsPerCluster.Reset();
        WaveSpawnParam.Reset();
        GroupSpawnParam.Reset();
        CachedInvasionEventObject = nullptr;
        FailedTryGeneratedLocationCount = 0;
        if (IsValid(TransformGenerator))
        {
            TransformGenerator.Reset();
        }
        bHasFirstGroupOverride = false;
        FirstGroupOverrideCenter = FVector::ZeroVector;
	}

	access:Internal
	bool IsLocationGenerateFinished() const
	{
		if (InvasionWaveConfig.Contains(RealChosedDifficultyLevel))
		{
			return WaveSpawnParam.WaveIndex == InvasionWaveConfig[RealChosedDifficultyLevel].WaveConfigs.Num();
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
		if (InvasionWaveConfig.Contains(RealChosedDifficultyLevel))
		{
			return InvasionWaveConfig[RealChosedDifficultyLevel].WaveConfigs.Num();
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
			EGameDifficultyLevel DesiredDifficulty = CachedDifficultyLevel;
			// if (bOverrideDifficultyForDebug && DebugDifficultyOverride != EGameDifficultyLevel::None)
			// {
			// 	DesiredDifficulty = DebugDifficultyOverride;
			// 	Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} 使用调试难度覆盖 全局难度: {CachedDifficultyLevel} Debug难度: {DebugDifficultyOverride}");
			// }
			RealChosedDifficultyLevel = DesiredDifficulty;
			FNeonAIDeliverySpawnConfig LocalConfig;
			if (!InvasionWaveConfig.Find(DesiredDifficulty, LocalConfig))
			{
				
				EGameDifficultyLevel ClosestLevel = DesiredDifficulty;
				int32 MinDifference = MAX_int32;
				bool bFoundClosest = false;
				for (auto It : InvasionWaveConfig)
				{
					EGameDifficultyLevel AvailableLevel = It.GetKey();
					int32 CurrentDiff = Math::Abs(int32(AvailableLevel) - int32(DesiredDifficulty));
					if (CurrentDiff < MinDifference)
					{
						MinDifference = CurrentDiff;
						ClosestLevel = AvailableLevel;
						bFoundClosest = true;
					}
				}
				if (bFoundClosest)
				{
					RealChosedDifficultyLevel = ClosestLevel;
					
				}
				else
				{
					Error(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} No available difficulty settings found");
					return false;
				}
			}
			else
			{
				// 使用期望难度对应的配置
			}
			Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} StartWave Difficulty CachedDifficultyLevel: {CachedDifficultyLevel} RealChosedDifficultyLevel: {RealChosedDifficultyLevel}");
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
		FNeonAIDeliveryWaveConfig WaveConfig;
		if (InvasionWaveConfig.Contains(RealChosedDifficultyLevel))
		{
			WaveConfig = InvasionWaveConfig[RealChosedDifficultyLevel].WaveConfigs[WaveSpawnParam.WaveIndex];
		}
		else
		{
			return false;
		}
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
		GroupSpawnParam.SetGroupConfig(WaveSpawnParam.WaveConfig.GetValue().GetGroupConfig(NextGroupIndex, CachedInvasionSubsystem.GetWorld()));
		FName TemplateRowName = NAME_None;
		if (GroupSpawnParam.GroupConfig.IsSet())
		{
			TemplateRowName = GroupSpawnParam.GroupConfig.GetValue().DebugTemplateRowName;
		}
		Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} GotoNextGroup Wave: {GroupSpawnParam.WaveIndex} Group: {GroupSpawnParam.GroupIndex} Difficulty: {RealChosedDifficultyLevel} TemplateRow: {TemplateRowName}");
		return true;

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
        FNeonAITransformGeneratorParam TransformGeneratorParam = GetTransformGeneratorParam();
        if (bHasFirstGroupOverride && WaveSpawnParam.WaveIndex == 0 && GroupSpawnParam.GroupIndex == 0)
        {
            TransformGeneratorParam.Center = FirstGroupOverrideCenter;
            TransformGeneratorParam.MinRadius = 0.f;
            TransformGeneratorParam.MaxRadius = 0.f;
        }
        //if (!ensure(TransformGeneratorParam.AgentParams.Num() > 0))
        if (TransformGeneratorParam.AgentParams.Num() <= 0)
        {
            Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {GetName()} Wave: {WaveSpawnParam.WaveIndex} Group: {GroupSpawnParam.GroupIndex} GenerateLocation_Sync AgentParams Num <= 0");
            return false;
        }
        TransformGenerator.GenerateTransforms(CachedInvasionSubsystem.GetWorld(), TransformGeneratorParam, SpawnParams);
        const int32 NewLocationGeneratedNum = SpawnParams.Num();
        int32 LocationGeneratedNum = NewLocationGeneratedNum - OldLocationGeneratedNum;
        GroupSpawnParam.LocationGeneratedNum += LocationGeneratedNum;

        Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} GenerateLocation_Sync Wave: {WaveSpawnParam.WaveIndex} Group: {GroupSpawnParam.GroupIndex} LocationGeneratedNum: {LocationGeneratedNum}");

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
                        Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} AddClusterEntry ClusterIndex: {CurrentClusterIndex} Center: {ClusterCenter} LocationGeneratedNum: {LocationGeneratedNum}");
                    }
                    PendingSpawnsPerCluster.Add(CurrentClusterIndex, LocationGeneratedNum);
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
        
        while (CurrentSpawnAINum < CVarMaxSpawnAINumPerFrame && !ReadyToSpawnTimeInfos.IsEmpty())
        {
            FNeonAIDeliverySpawnTimeInfo SpawnTimeInfo = ReadyToSpawnTimeInfos[0];
            ReadyToSpawnTimeInfos.RemoveAt(0);
            
            const int32 SpawnIndex = SpawnTimeInfo.SpawnParamIndex;

            if (ensure(SpawnIndex >= 0 && SpawnIndex < SpawnParams.Num()))
            {
                FNeonAIDeliverySpawnAdditionalParams AdditionalSpawnParams;
                AdditionalSpawnParams.BehaviorState = OverrideBehaviorState;
                AdditionalSpawnParams.SpawnType = ENeonAISpawnType::Chase;
                AdditionalSpawnParams.bSpawnAsEntity = true;
                int32 DefaultLevel = 1;
                if (IsValid(CachedDeliverySubsystem))
                {
                    UNeonAIManager AIManager = UNeonAIManager::Get();
                    if (IsValid(AIManager))
                    {
                        DefaultLevel = AIManager.GetDifficultConfigDefaultMonsterLevel();
                    }
                }

                int32 FinalLevel = bOverrideMonsterLevel? CachedDeliverySubsystem.ResolveMonsterLevel(bOverrideMonsterLevel, OverrideMonsterLevel, DefaultLevel): DefaultLevel;
                if (WaveSpawnParam.WaveConfig.IsSet())
                {
                    FinalLevel += WaveSpawnParam.WaveConfig.GetValue().LevelOffset;
                }
                AdditionalSpawnParams.Level = FinalLevel;

                auto& SpawnParam = SpawnParams[SpawnIndex];
                FNeonAIDeliverySpawnResult SpawnResult = CachedDeliverySubsystem.SpawnAI(SpawnParam, AdditionalSpawnParams);

                if (IsValid(SpawnResult.SpawnedObject.Get()))
                {
                    CurrentSpawnAINum++;
                    Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {GetName()} SpawnParam.Type {SpawnParam.Type.ToString()} spawn success at {SpawnParam.Transform}");
                }
                else if (NeonMassAI::IsValidEntityHandle(SpawnResult.EntityHandle))
                {
                    CurrentSpawnAINum++;
                    Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {GetName()} SpawnParam.Type {SpawnParam.Type.ToString()} spawn success at {SpawnParam.Transform} as Entity");
                }
                else
                {
                    Error(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} ProcessSpawning SpawnIndex: {SpawnIndex} SpawnParam: {SpawnParam.Type.GetTagName()} Spawn Failed");
                }
                SpawnResults.Add(SpawnResult);

                FName SpawnedObjectName = IsValid(SpawnResult.SpawnedObject.Get()) ? SpawnResult.SpawnedObject.Get().GetName() : NAME_None;
                Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} ProcessSpawning SpawnIndex: {SpawnIndex} SpawnParam: {SpawnParam.Type.GetTagName()} SpawnResult: {SpawnedObjectName} TotalSpawnedNum: {CurrentSpawnAINum}");
            }

			if (SpawnTimeInfo.ClusterIndex != INDEX_NONE)
			{
				if(PendingSpawnsPerCluster.Contains(SpawnTimeInfo.ClusterIndex))
				{
					int32& Count = PendingSpawnsPerCluster[SpawnTimeInfo.ClusterIndex];
					Count--;
				if (Count <= 0)
				{
					float RetentionTime = 0.f;
					if (InvasionWaveConfig.Contains(RealChosedDifficultyLevel))
					{
						RetentionTime = InvasionWaveConfig[RealChosedDifficultyLevel].ClusterRetentionTime;
					}
					FNeonAIDeliveryClusterRemoveTimeInfo ClusterRemoveInfo(SpawnTimeInfo.ClusterIndex, RetentionTime);
					PendingClusterRemoveTimeInfos.Add(ClusterRemoveInfo);
					Log(f"UNeonAIDeliverySpawner_InvasionEventV3 {InvasionEventTag.GetTagName()} ProcessSpawning AddClusterRemoveTimeInfo ClusterIndex: {SpawnTimeInfo.ClusterIndex} RetentionTime: {RetentionTime}");
					PendingSpawnsPerCluster.Remove(SpawnTimeInfo.ClusterIndex);
					}
				}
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
            Error("UNeonAIDeliverySpawner_InvasionEventV3: ClusterSpawnParam is invalid");
        }
        return TransformGeneratorParam;
    }

    // 更新PendingTimeInfo
    access:Internal
    void UpdatePendingTimeInfos(float DeltaTime)
    {
        TArray<FNeonAIDeliverySpawnTimeInfo> RemainingPendingTimeInfos;
        for (int32 Index = 0; Index < PendingSpawnTimeInfos.Num(); Index++)
        {
            FNeonAIDeliverySpawnTimeInfo& SpawnTimeInfo = PendingSpawnTimeInfos[Index];
            SpawnTimeInfo.SpawnTime -= DeltaTime;
            if (SpawnTimeInfo.SpawnTime <= 0.f)
            {
                ReadyToSpawnTimeInfos.Add(SpawnTimeInfo);
            }
            else
            {
                RemainingPendingTimeInfos.Add(SpawnTimeInfo);
            }
        }
        PendingSpawnTimeInfos = RemainingPendingTimeInfos;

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
	TSubclassOf<UNeonGameplayEvent_AIInvasion> InvasionEventClass = UNeonAIInvasionEvent;

	UPROPERTY(EditAnywhere, Meta = (Categories = "AI.Behavior"))
	FGameplayTag OverrideBehaviorState = GameplayTags::AI_Behavior_ForceCombat;

	UPROPERTY(EditAnywhere)
	TMap<EGameDifficultyLevel, FNeonAIDeliverySpawnConfig> InvasionWaveConfig;

    //测试用覆盖游戏局内难度
	// UPROPERTY(EditAnywhere)
	// bool bOverrideDifficultyForDebug = false;
    //测试用覆盖游戏局内难度
	// UPROPERTY(EditAnywhere)
	// EGameDifficultyLevel DebugDifficultyOverride = EGameDifficultyLevel::None;

    // 生成最小半径
    UPROPERTY(EditAnywhere, Meta=(ClampMin="0", UIMin="0"))  
    float MinRadius = 1500.0f;

    // 生成最大半径
    UPROPERTY(EditAnywhere, Meta=(ClampMin="0", UIMin="0"))  
    float MaxRadius = 5000.0f;

    //是否覆盖等级
    UPROPERTY(EditAnywhere)
    bool bOverrideMonsterLevel = false;
    //覆盖等级
    UPROPERTY(EditAnywhere, Meta=(EditCondition="bOverrideMonsterLevel", ClampMin="1", UIMin="1"))
    int32 OverrideMonsterLevel = 1;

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
    TArray<FNeonAIDeliverySpawnTimeInfo> ReadyToSpawnTimeInfos;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    TMap<int32, int32> PendingSpawnsPerCluster;

	UPROPERTY(Transient, NotEditable)
	access:Internal
	TArray<FNeonAIDeliveryClusterRemoveTimeInfo> PendingClusterRemoveTimeInfos;

	access:Internal
	int32 FailedTryGeneratedLocationCount = 0;

	UPROPERTY(Transient, NotEditable)
	access:Internal
	EGameDifficultyLevel CachedDifficultyLevel = EGameDifficultyLevel::None;

	UPROPERTY(Transient, NotEditable)
	access:Internal
	EGameDifficultyLevel RealChosedDifficultyLevel = EGameDifficultyLevel::None;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    bool bHasFirstGroupOverride = false;

    UPROPERTY(Transient, NotEditable)
    access:Internal
    FVector FirstGroupOverrideCenter = FVector::ZeroVector;
};
