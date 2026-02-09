const int32 DELIVERY_INDEX_NONE = -1;

// 投放生成配置
struct FNeonAIDeliverySpawnConfig
{
    // 怪物组配置
    UPROPERTY(EditAnywhere, meta = (TitleProperty="Description"))
    TArray<FNeonAIDeliveryWaveConfig> WaveConfigs;

    // Cluster生成结束后额外保留的时间，影响烟雾显示时间
    UPROPERTY(EditAnywhere)
    float ClusterRetentionTime = 3.f;
}

// 投放波次配置
struct FNeonAIDeliveryWaveConfig
{
    // 投放组候选配置
    UPROPERTY(EditAnywhere, meta = (TitleProperty="RowName", EditCondition = "!bUseTemplate", EditConditionHides))
    TArray<FNeonAIDeliveryGroupCandidateConfig> GroupConfigs;

    // 投放组模板池配置
    UPROPERTY(EditAnywhere, meta = (TitleProperty="RowName", EditCondition = "bUseTemplate", EditConditionHides))
    FNeonAIDeliveryGroupTemplatePoolConfig TemplatePoolConfig;

    // 下个波次的等待时间
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="60", UIMax="30"))
    FVector2D NextWaveInterval = FVector2D(0.f, 10.f);

    UPROPERTY(EditAnywhere)
    int32 LevelOffset = 0;

    // 使用模板配置
    UPROPERTY(EditAnywhere, DisplayName = "使用模板配置")
    bool bUseTemplate = false;

#if EDITOR
#if EDITORONLY_DATA
    UPROPERTY(EditAnywhere)
    FName Description = n"输入波次描述";
#endif
#endif
}

// 从波次配置中动态计算获取下一个波次的等待时间
mixin float GetNextWaveInterval(FNeonAIDeliveryWaveConfig WaveConfig)
{
    return Math::RandRange(WaveConfig.NextWaveInterval.X, WaveConfig.NextWaveInterval.Y);
}

// 从波次配置中动态计算获取总投放组数量
mixin int32 GetTotalGroupNum(FNeonAIDeliveryWaveConfig WaveConfig, UWorld World)
{
    int32 TotalNum = 0;
    if (WaveConfig.bUseTemplate)
    {
        if (WaveConfig.TemplatePoolConfig.TemplateConfigs.IsEmpty())
        {
            TotalNum = 0;
        }
        else
        {
            TotalNum = 1;
        }
    }
    else
    {
        for (const auto& GroupConfig : WaveConfig.GroupConfigs)
        {
            int32 GroupNum = GroupConfig.GetGroupNum(World);
            TotalNum += GroupNum;
        }
    }
    return TotalNum;
}

// 从波次配置中动态计算获取投放组配置
mixin FNeonAIDeliveryGroupConfig GetGroupConfig(FNeonAIDeliveryWaveConfig WaveConfig, int32 GroupIndex, UWorld World)
{
	if (WaveConfig.bUseTemplate)
	{
		if (!ensure(GroupIndex == 0))
		{
			Error(f"GetGroupConfig: GroupIndex must be 0 when ChooseType is Random");
		}
		if (WaveConfig.TemplatePoolConfig.TemplateConfigs.IsEmpty())
		{
			return FNeonAIDeliveryGroupConfig();
		}
		float TotalWeight = 0.f;
		for (const auto& TemplateConfig : WaveConfig.TemplatePoolConfig.TemplateConfigs)
		{
			if (TemplateConfig.Weight > 0.f)
			{
				TotalWeight += TemplateConfig.Weight;
			}
		}
		if (TotalWeight <= 0.f)
		{
			int32 RandomIndex = Math::RandRange(0, WaveConfig.TemplatePoolConfig.TemplateConfigs.Num() - 1);
			return WaveConfig.TemplatePoolConfig.TemplateConfigs[RandomIndex].ConvertToGroupConfig(World);
		}
		float RandomValue = Math::RandRange(0.f, TotalWeight);
		float CumulativeWeight = 0.f;
		for (const auto& TemplateConfig : WaveConfig.TemplatePoolConfig.TemplateConfigs)
		{
			if (TemplateConfig.Weight <= 0.f)
			{
				continue;
			}
			CumulativeWeight += TemplateConfig.Weight;
			if (RandomValue <= CumulativeWeight)
			{
				return TemplateConfig.ConvertToGroupConfig(World);
			}
		}
		return WaveConfig.TemplatePoolConfig.TemplateConfigs.Last().ConvertToGroupConfig(World);
	}
	else
	{
		int32 TotalGroupNum = 0;
		for (int32 i = 0; i < WaveConfig.GroupConfigs.Num(); i++)
		{
			const auto& GroupConfig = WaveConfig.GroupConfigs[i];
			const int32 GroupNum = GroupConfig.GetGroupNum(World);
			TotalGroupNum += GroupNum;
			if (GroupIndex < TotalGroupNum)
			{
				return GroupConfig.ConvertToGroupConfig();
			}
		}
	}
	return FNeonAIDeliveryGroupConfig();
}

// 投放组待选配置
struct FNeonAIDeliveryGroupCandidateConfig
{
    // 怪物组名
    UPROPERTY(EditAnywhere, meta=(RowType = "/Script/Angelscript.NeonAIProcessMonsterGroupTableRow"))
    FDataTableRowHandle MonsterGroupRow;

    // 投放组数量
    UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="10", UIMax="10"))
    int32 GroupNum = 1;

    // 投放组数修饰因子，与当前玩家数量相关
	UPROPERTY(EditAnywhere, Instanced, meta = (ShowOnlyInnerProperties))
	TObjectPtr<UNeonAIModifierBase> GroupNumModifier;

    // 下个投放组的等待时间
    UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="60", UIMax="30"))
	float NextGroupInterval = 0.f;

    // 怪物最小生成间隔时间
    UPROPERTY(EditAnywhere)
    float MinSpawnInterval = 1.f;

    // 怪物最大生成间隔时间
    UPROPERTY(EditAnywhere)
    float MaxSpawnInterval = 1.f;

    UPROPERTY(EditAnywhere)
    FName Description = n"None";
}

// 投放组模板池配置
struct FNeonAIDeliveryGroupTemplatePoolConfig
{
	// 投放组模板配置
	UPROPERTY(EditAnywhere, meta = (TitleProperty="RowName"))
	TArray<FNeonAIDeliveryGroupTemplateConfig> TemplateConfigs;

    // 投放组模板标签
    // UPROPERTY(EditAnywhere)
    // FGameplayTagContainer TemplateTags;
}

// 投放组模板配置
struct FNeonAIDeliveryGroupTemplateConfig
{
	// 怪物组名
	UPROPERTY(EditAnywhere, meta=(RowType = "/Script/Angelscript.POIGeneralTableRow"))
	FDataTableRowHandle TemplateRow;

	UPROPERTY(EditAnywhere, DisplayName="随机选择权重", meta = (ClampMin="1", UIMin="1"))
	float Weight = 1.f;

	UPROPERTY(VisibleAnywhere, Transient, DisplayName="预估百分比", meta=(Units="%"))
	float WeightPercent = 0.f;

	UPROPERTY(NotVisible)
	bool bDebug = true;

	#if EDITOR
	#if EDITORONLY_DATA
	UPROPERTY(EditAnywhere)
	FString Description = "None";
	#endif
	#endif
}

mixin FNeonAIDeliveryGroupConfig ConvertToGroupConfig(FNeonAIDeliveryGroupTemplateConfig TemplateConfig, UWorld World)
{
    if (!ensure(IsValid(World)))
    {
        Error(f"ConvertToGroupConfig: World is not valid");
        return FNeonAIDeliveryGroupConfig();
    }

    auto _World = FAngelscriptGameThreadScopeWorldContext(World);
    UNeonAISpawnSubsystem AISpawnSubsystem = UNeonAISpawnSubsystem::Get();
    if (!ensure(IsValid(AISpawnSubsystem)))
    {
        Error(f"ConvertToGroupConfig: AISpawnSubsystem is not valid");
        return FNeonAIDeliveryGroupConfig();
    }
    UNeonAIManager AIManager = UNeonAIManager::Get();
    if (!ensure(IsValid(AIManager)))
    {
        Error(f"ConvertToGroupConfig: AIManager is not valid");
        return FNeonAIDeliveryGroupConfig();
    }

	FNeonAIDeliveryGroupConfig GroupConfig;
	FPOIGeneralTableRow MonsterGroup;
	if (TemplateConfig.TemplateRow.GetRow(MonsterGroup))
	{
		GroupConfig.DebugTemplateRowName = TemplateConfig.TemplateRow.RowName;
		for (auto& Entry : MonsterGroup.EntryList)
        {
            if (!Entry.MonsterType.IsValid())
            {
                Error(f"FNeonAIDeliveryGroupTemplateConfig ConvertToGroupConfig: MonsterType is not valid");
                continue;
            }

            ENeonMonsterSizeType MonsterSizeType = AIManager.GetMonsterSizeByTag(Entry.MonsterType);
            FNeonAIDifficultyConfig_GeneralSpawn DifficultyConfig = AISpawnSubsystem.GetGeneralSpawnConfig(MonsterSizeType);

            if (!DifficultyConfig.SpawnLimitInfo.bEnableSpawn)
            {
                Error(f"FNeonAIDeliveryGroupTemplateConfig ConvertToGroupConfig: MonsterType {Entry.MonsterType}  SizeType {MonsterSizeType} is not enabled in spawn config");
                continue;
            }

            FNeonAIDelvieryEntityConfig EntityConfig;
            EntityConfig.EntityTag = Entry.MonsterType;
            EntityConfig.Num = Math::RoundToInt(Entry.NumRange.GetRandomIntValue() * DifficultyConfig.SpawnNumModifyInfo.NumScale);
            EntityConfig.EntitySpawnInterval.Set(EntityConfig.Num > 0 ? Entry.SpawnKeepTime.GetRandomValue() / EntityConfig.Num : 0.f);
            // EntityConfig.NextConfigInterval.Set(Entry.SpawnIntervalTime);
            EntityConfig.InitialSpawnInterval.Set(Entry.SpawnIntervalTime);

            if (TemplateConfig.bDebug)
            {
                float DebugInitialSpawnInterval = EntityConfig.InitialSpawnInterval.IsSet() ? EntityConfig.InitialSpawnInterval.GetValue() : -1.f;
                float DebugSpawnInterval = EntityConfig.EntitySpawnInterval.IsSet() ? EntityConfig.EntitySpawnInterval.GetValue() : -1.f;
                float DebugNextConfigInterval = EntityConfig.NextConfigInterval.IsSet() ? EntityConfig.NextConfigInterval.GetValue() : -1.f;
                Log(f"FNeonAIDeliveryGroupTemplateConfig ConvertToGroupConfig: MonsterType {Entry.MonsterType.GetTagName()}  SizeType {MonsterSizeType} Num {EntityConfig.Num} InitialSpawnInterval {DebugInitialSpawnInterval} SpawnInterval {DebugSpawnInterval} NextConfigInterval {DebugNextConfigInterval}");
            }
            GroupConfig.EntityConfigs.Add(EntityConfig);

            // 使用最后一个配置的Interval
            GroupConfig.NextInterval = Math::Max(0.f, Entry.SpawnIntervalTime);
        }
    }
    return GroupConfig;
}

mixin int32 GetGroupNum(FNeonAIDeliveryGroupCandidateConfig CandidateConfig, UWorld World)
{
    int32 GroupNum = CandidateConfig.GroupNum;
    if (IsValid(World) && IsValid(CandidateConfig.GroupNumModifier.Get()))
    {
        int PlayerNum = World.GetPlayerControllerNum();
        float Num = CandidateConfig.GroupNumModifier.Get().ModifyValue(PlayerNum, GroupNum);
        GroupNum = Math::RoundToInt(Num);
    }
    return GroupNum;
}

mixin FNeonAIDeliveryGroupConfig ConvertToGroupConfig(FNeonAIDeliveryGroupCandidateConfig CandidateConfig)
{
	FNeonAIDeliveryGroupConfig GroupConfig;
	FNeonAIProcessMonsterGroupTableRow MonsterGroup;
	if (CandidateConfig.MonsterGroupRow.GetRow(MonsterGroup))
	{
		GroupConfig.DebugTemplateRowName = CandidateConfig.MonsterGroupRow.RowName;
		for (const auto& MonsterConfig : MonsterGroup.MonsterObjects)
        {
            FNeonAIDelvieryEntityConfig EntityConfig;
            EntityConfig.EntityTag = MonsterConfig.MonsterType;
            EntityConfig.Num = Math::RandRange(MonsterConfig.QuantityRangeMin, MonsterConfig.QuantityRangeMax);
            GroupConfig.EntityConfigs.Add(EntityConfig);
        }
    }
    GroupConfig.NextInterval = CandidateConfig.NextGroupInterval;
    GroupConfig.MinInterval = CandidateConfig.MinSpawnInterval;
    GroupConfig.MaxInterval = CandidateConfig.MaxSpawnInterval;
    return GroupConfig;
}

// 投放组配置
struct FNeonAIDeliveryGroupConfig
{
    UPROPERTY(EditAnywhere)
    TArray<FNeonAIDelvieryEntityConfig> EntityConfigs;

    // 下个投放组的等待时间
    UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0", ClampMax="60", UIMax="30"))
	float NextInterval = 0.f;

    // 最小生成间隔时间
    UPROPERTY(EditAnywhere)
    float MinInterval = 1.f;

    // 最大生成间隔时间
    UPROPERTY(EditAnywhere)
    float MaxInterval = 1.f;

	UPROPERTY(VisibleAnywhere, Transient)
	FName DebugTemplateRowName = NAME_None;
}

mixin int32 GetTotalNum(FNeonAIDeliveryGroupConfig GroupConfig)
{
    int32 TotalNum = 0;
    for (const auto& EntityConfig : GroupConfig.EntityConfigs)
    {
        TotalNum += EntityConfig.Num;
    }
    return TotalNum;
}


// 投放个体配置
struct FNeonAIDelvieryEntityConfig
{
    UPROPERTY(EditAnywhere)
    FGameplayTag EntityTag;

    UPROPERTY(EditAnywhere)
    int32 Num = 1;

    // 初始生成间隔时间
    UPROPERTY(EditAnywhere)
    TOptional<float> InitialSpawnInterval;

    // Entity生成间隔时间
    UPROPERTY(EditAnywhere)
    TOptional<float> EntitySpawnInterval;

    // 下个配置生效间隔时间
    UPROPERTY(EditAnywhere)
    TOptional<float> NextConfigInterval;
}

// 投放波次生成参数
struct FNeonAIDeliveryWaveSpawnParam
{
    int32 WaveIndex = DELIVERY_INDEX_NONE;

    float64 WaveStartTime = -1.f;

    float64 WaveEndTime = -1.f;

    TOptional<FNeonAIDeliveryWaveConfig> WaveConfig;

    int32 GroupNum = 0;
}

mixin void Reset(FNeonAIDeliveryWaveSpawnParam& WaveParam)
{
    WaveParam.WaveIndex = DELIVERY_INDEX_NONE;
    WaveParam.WaveStartTime = -1.f;
    WaveParam.WaveEndTime = -1.f;
    WaveParam.WaveConfig.Reset();
    WaveParam.GroupNum = 0;
}

mixin bool IsValid(FNeonAIDeliveryWaveSpawnParam WaveParam)
{
    return WaveParam.WaveIndex != DELIVERY_INDEX_NONE && WaveParam.WaveStartTime >= 0.f && WaveParam.WaveConfig.IsSet();
}

// 投放组生成参数
struct FNeonAIDeliveryGroupSpawnParam
{
    int32 WaveIndex = DELIVERY_INDEX_NONE;

    int32 GroupIndex = DELIVERY_INDEX_NONE;

    float64 GroupStartTime = -1.f;

    TOptional<FNeonAIDeliveryGroupConfig> GroupConfig;

    int32 LocationGeneratedNum = 0;

    // 当前处理的EntityConfig数组下标
    int32 CurrentProcessEntityArrayIndex = 0;

    // 当前处理的EntityConfig中的Entity下标
    int32 CurrentProcessEntityIndex = 0;

    // 记录每个EntityConfig的开始生成时间
    TArray<float> EntityArrayStartTimeStamps;
}

mixin void SetGroupConfig(FNeonAIDeliveryGroupSpawnParam& GroupParam, FNeonAIDeliveryGroupConfig GroupConfig)
{
    if (GroupParam.GroupConfig.IsSet())
    {
        Error(f"FNeonAIDeliveryGroupSpawnParam::SetGroupConfig: GroupConfig is already set. WaveIndex: {GroupParam.WaveIndex} GroupIndex: {GroupParam.GroupIndex}");
    }
    GroupParam.GroupConfig.Set(GroupConfig);
    GroupParam.EntityArrayStartTimeStamps.Reset();
    GroupParam.EntityArrayStartTimeStamps.SetNumZeroed(GroupParam.GroupConfig.GetValue().EntityConfigs.Num());
    GroupParam.CurrentProcessEntityArrayIndex = 0;
    GroupParam.CurrentProcessEntityIndex = 0;
}

mixin void RestoreTimeStamp(FNeonAIDeliveryGroupSpawnParam& GroupParam, float CurrentTime)
{
    if (!GroupParam.EntityArrayStartTimeStamps.IsValidIndex(GroupParam.CurrentProcessEntityArrayIndex))
    {
        Error(f"FNeonAIDeliveryGroupSpawnParam::RestoreTimeStamp: CurrentProcessEntityArrayIndex is out of range. CurrentProcessEntityArrayIndex: {GroupParam.CurrentProcessEntityArrayIndex}");
        return;
    }

    if (GroupParam.CurrentProcessEntityIndex == 0)
    {
        float StartTimeStamp = CurrentTime;

        if (GroupParam.CurrentProcessEntityArrayIndex > 0)
        {
            int32 LastEntityArrayIndex = GroupParam.CurrentProcessEntityArrayIndex - 1;
            if (GroupParam.EntityArrayStartTimeStamps.IsValidIndex(LastEntityArrayIndex) && GroupParam.GroupConfig.IsSet() &&
                GroupParam.GroupConfig.GetValue().EntityConfigs.IsValidIndex(LastEntityArrayIndex))
            {
                const auto& GroupConfig = GroupParam.GroupConfig.GetValue();

                float LastEntityArrayInitialSpawnInterval = GroupConfig.EntityConfigs[LastEntityArrayIndex].InitialSpawnInterval.IsSet() ? 
                    GroupConfig.EntityConfigs[LastEntityArrayIndex].InitialSpawnInterval.GetValue() : 0.f;

                float LastEntityArryNextSpawnInterval = GroupConfig.EntityConfigs[LastEntityArrayIndex].NextConfigInterval.IsSet() ? 
                    GroupConfig.EntityConfigs[LastEntityArrayIndex].NextConfigInterval.GetValue() : 0.f;
                
                StartTimeStamp = GroupParam.EntityArrayStartTimeStamps[LastEntityArrayIndex] + LastEntityArryNextSpawnInterval + LastEntityArrayInitialSpawnInterval;
            }
            else
            {
                Error(f"FNeonAIDeliveryGroupSpawnParam::RestoreTimeStamp: LastEntityArrayIndex is out of range. LastEntityArrayIndex: {LastEntityArrayIndex}");
            }
        }

        GroupParam.EntityArrayStartTimeStamps[GroupParam.CurrentProcessEntityArrayIndex] = StartTimeStamp;
    }
}

// Advance to the next entity index
mixin void AdvanceEntityIndex(FNeonAIDeliveryGroupSpawnParam& GroupParam)
{
    if (!GroupParam.GroupConfig.IsSet())
    {
        Error(f"FNeonAIDeliveryGroupSpawnParam::AdvanceEntityIndex: GroupConfig is not set. WaveIndex: {GroupParam.WaveIndex} GroupIndex: {GroupParam.GroupIndex}");
        return;
    }
    GroupParam.CurrentProcessEntityIndex++;
    if (GroupParam.CurrentProcessEntityIndex >= GroupParam.GroupConfig.GetValue().EntityConfigs[GroupParam.CurrentProcessEntityArrayIndex].Num)
    {
        GroupParam.CurrentProcessEntityIndex = 0;
        GroupParam.CurrentProcessEntityArrayIndex++;
    }
}

// 获取当前EntityConfig的生成间隔时间
// 该函数用于获取当前EntityConfig的生成间隔时间，会考虑上一次生成间隔、当前时间以及配置中的参数
// @param GroupParam 投放组生成参数，包含当前处理的Entity信息和配置
// @param LastSpawnInterval 上一次的生成间隔时间
// @param CurrentTime 当前时间
mixin float GetEntitySpawnInterval(FNeonAIDeliveryGroupSpawnParam GroupParam, float LastSpawnInterval, float CurrentTime)
{
    // 检查投放组配置是否已设置，若未设置则输出错误信息并返回0
    if (!GroupParam.GroupConfig.IsSet())
    {
        Error(f"FNeonAIDeliveryGroupSpawnParam::GetEntitySpawnInterval: GroupConfig is not set. WaveIndex: {GroupParam.WaveIndex} GroupIndex: {GroupParam.GroupIndex}");
        return 0.f;
    }

    // 初始化生成间隔偏移量，若LastSpawnInterval有效则使用该值，否则为0
    float SpawnIntervalOffset = LastSpawnInterval >= 0.f ? LastSpawnInterval : 0.f;

    // 获取投放组配置
    const auto& GroupConfig = GroupParam.GroupConfig.GetValue();
    // 检查当前处理的EntityConfig数组下标是否越界
    if (GroupParam.CurrentProcessEntityArrayIndex >= GroupConfig.EntityConfigs.Num() || GroupParam.CurrentProcessEntityArrayIndex < 0)
    {
        Error(f"FNeonAIDeliveryGroupSpawnParam::GetEntitySpawnInterval: CurrentProcessEntityArrayIndex is out of range. CurrentProcessEntityArrayIndex: {GroupParam.CurrentProcessEntityArrayIndex}");
        // 若越界，则在最小和最大间隔之间随机生成一个值并加上偏移量返回
        return Math::RandRange(GroupConfig.MinInterval, GroupConfig.MaxInterval) + SpawnIntervalOffset;
    }

    const auto& EntityConfig = GroupConfig.EntityConfigs[GroupParam.CurrentProcessEntityArrayIndex];

    // 检查当前Entity配置是否设置了生成间隔
    if (EntityConfig.EntitySpawnInterval.IsSet())
    {
        float SpawnInterval = EntityConfig.EntitySpawnInterval.GetValue();
        
        // 如果当前是该EntityConfig中的第一个Entity，检查上一个EntityConfig的NextConfigInterval
        if (GroupParam.CurrentProcessEntityIndex == 0)
        {
            int32 LastEntityArrayIndex = GroupParam.CurrentProcessEntityArrayIndex - 1;
            if (LastEntityArrayIndex >= 0)
            {
                const float LastEntityArraySpawnStartTime = GroupParam.EntityArrayStartTimeStamps[LastEntityArrayIndex];
                const auto& LastEntityConfig = GroupConfig.EntityConfigs[LastEntityArrayIndex];

                bool bHasLastEntityInterval = LastEntityConfig.NextConfigInterval.IsSet();
                if (bHasLastEntityInterval)
                {
                    // 获取上一个EntityConfig的开始生成时间
                    if (!GroupParam.EntityArrayStartTimeStamps.IsValidIndex(LastEntityArrayIndex))
                    {
                        Error(f"FNeonAIDeliveryGroupSpawnParam::GetEntitySpawnInterval: EntityArrayStartTimeStamps is not valid. CurrentProcessEntityArrayIndex: {GroupParam.CurrentProcessEntityArrayIndex} LastEntityArrayIndex: {LastEntityArrayIndex}");
                        return Math::RandRange(GroupConfig.MinInterval, GroupConfig.MaxInterval) + SpawnIntervalOffset;
                    }
                    
                    // 计算需要等待上一个EntityConfig生成完成的时间
                    SpawnIntervalOffset = LastEntityConfig.NextConfigInterval.GetValue() - (CurrentTime - LastEntityArraySpawnStartTime);
                    // 确保偏移量不小于0
                    SpawnIntervalOffset = Math::Max(0.f, SpawnIntervalOffset);
                }

                if (EntityConfig.InitialSpawnInterval.IsSet())
                {
                    SpawnIntervalOffset += EntityConfig.InitialSpawnInterval.GetValue() - (CurrentTime - LastEntityArraySpawnStartTime);
                    // 确保偏移量不小于0
                    SpawnIntervalOffset = Math::Max(0.f, SpawnIntervalOffset);
                }
            }
            else
            {
                if (EntityConfig.InitialSpawnInterval.IsSet())
                {
                    SpawnIntervalOffset += EntityConfig.InitialSpawnInterval.GetValue();
                }
            }

        }
        // 返回配置中的生成间隔加上偏移量
        return SpawnInterval + SpawnIntervalOffset;
    }

    // 若当前Entity配置未设置生成间隔，则在最小和最大间隔之间随机生成一个值并加上偏移量返回
    return Math::RandRange(GroupConfig.MinInterval, GroupConfig.MaxInterval) + SpawnIntervalOffset;
}

mixin void Reset(FNeonAIDeliveryGroupSpawnParam& GroupParam)
{
    GroupParam.WaveIndex = DELIVERY_INDEX_NONE;
    GroupParam.GroupIndex = DELIVERY_INDEX_NONE;
    GroupParam.GroupStartTime = -1.f;
    GroupParam.GroupConfig.Reset();
    GroupParam.LocationGeneratedNum = 0;
    GroupParam.CurrentProcessEntityArrayIndex = 0;
    GroupParam.CurrentProcessEntityIndex = 0;
    GroupParam.EntityArrayStartTimeStamps.Reset();
}

mixin bool IsValid(FNeonAIDeliveryGroupSpawnParam GroupParam)
{
    return GroupParam.WaveIndex != DELIVERY_INDEX_NONE && GroupParam.GroupIndex != DELIVERY_INDEX_NONE && GroupParam.GroupStartTime >= 0.f && GroupParam.GroupConfig.IsSet();
}

mixin bool HasGroupGenerated(FNeonAIDeliveryGroupSpawnParam GroupParam)
{
    return GroupParam.LocationGeneratedNum > 0;
}

// 投放生成的延迟时间信息
struct FNeonAIDeliverySpawnTimeInfo
{
    // 所处的波次下标
    int32 WaveIndex = DELIVERY_INDEX_NONE;
    // 所处的生成组下标
    int32 GroupIndex = DELIVERY_INDEX_NONE;
    // 所处的生成参数数组中的下表
    int32 SpawnParamIndex = DELIVERY_INDEX_NONE;
    // 需要等待的时间
    float SpawnTime = -1.f;
    // 所处的Cluster下标
    int32 ClusterIndex = DELIVERY_INDEX_NONE;
}

// 投放结束后的Cluster延迟时间信息，与InvasionEvent配套使用
struct FNeonAIDeliveryClusterRemoveTimeInfo
{
    FNeonAIDeliveryClusterRemoveTimeInfo(int32 InClusterIndex, float InRetentionTime)
    {
        ClusterIndex = InClusterIndex;
        RetentionTime = InRetentionTime;
    }
    
    // Cluster下标
    int32 ClusterIndex = DELIVERY_INDEX_NONE;
    // 剩余时间
    float RetentionTime = 0.f;
}

mixin int32 GetPlayerControllerNum(UWorld World)
{
    int32 PlayerControllerNum = 0;
    if (IsValid(World))
    {
        auto _World = FAngelscriptGameThreadScopeWorldContext(World);
        TArray<AActor> AllPlayerControllers;
        GetAllActorsOfClass(APlayerController, AllPlayerControllers);
        PlayerControllerNum = AllPlayerControllers.Num();
    }

    return PlayerControllerNum;
}
