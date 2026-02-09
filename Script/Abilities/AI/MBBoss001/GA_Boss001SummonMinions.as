

// MBBoss001召唤小怪（触发技能条件配置）
UENUM()
enum EBoss001SummonMinions_TriggerConditionType
{
    // 破坏部位个数
    PartNumberDestroyed,
    // 破坏部位百分比
    PartPercentageDestroyed,
    // 破坏所有部位
    PartAllDestroyed
}

// MBBoss001召唤小怪（刷怪优先级配置）
struct FBoss001SummonMinions_OrderSpawnConfig
{
    // 怪物体型类型
    UPROPERTY()
    ENeonMonsterSizeType SizeType;

    // 切换到该体型生成的生成间隔
    UPROPERTY()
    FVector2D SpawnInterval;
}

// MBBoss001召唤小怪（刷新怪物组配置）
struct FBoss001SummonMinions_MonsterSpawnerConfig
{
    // 怪物类型
    UPROPERTY(meta = (GameplayTagFilter = "Monster"))
    FGameplayTag MonsterType;

    // 怪物生成数量
    UPROPERTY()
    int32 Number = 1;
};

// MBBoss001召唤小怪（刷新怪物组配置）
struct FBoss001SummonMinions_MonsterGroupSpawnerConfig
{
    // 怪物与怪物单只随机刷新间隔 （一个时间区间）
    UPROPERTY()
    FVector2D SpawnInterval = FVector2D(1.f, 3.f);
    // 怪物与怪物之间刷新点最小间隔
    UPROPERTY()
    float MinSpawnInterval = 500.f;
    // 怪物类型
    UPROPERTY()
    TArray<FBoss001SummonMinions_MonsterSpawnerConfig> SpawnConfigs;
}

// MBBoss001召唤小怪（刷怪点位配置）
struct FBoss001SummonMinions_MonsterSpawningConfig
{
    // 尝试生成随机点位的上限次数
    UPROPERTY()
    int32 RandomPointAttemptCount = 150;
    // 选点范围的半径
    UPROPERTY()
    float MosnterTargetingRadius = 5000.f;
    // 选点范围的角度
    UPROPERTY()
    float MonsterTargetingAngle = 180.f;
    // 选点数量
    UPROPERTY()
    int32 MonsterGroupPointNumber = 5;
    // 刷怪点范围半径
    UPROPERTY()
    float MonsterSpawnRadius = 500.f;
    // 刷怪点间隔
    UPROPERTY()
    float MonsterSpawnInterval = 200.f;
    // 各个刷新点位开始刷新的随机时间间隔（一个时间区间）
    UPROPERTY()
    FVector2D RandomSpawnGroupIntervalTime = FVector2D(2.f, 5.f);
    // 怪物刷新顺序（按体型排序先刷什么体型后刷什么体型）
    UPROPERTY()
    TArray<FBoss001SummonMinions_OrderSpawnConfig> SpawnOrderConfigs;
    // 肺部名字
    UPROPERTY()
    TArray<FName> LungNames;
    // 生成怪物时要重载行为的Tag
    UPROPERTY(Meta = (GameplayTagFilter = "AI.Behavior"))
    FGameplayTag OverrideBehaviorTag;
    // 刷新怪物组（肺部破坏前)
    UPROPERTY()
    TArray<FBoss001SummonMinions_MonsterGroupSpawnerConfig> PreDestructionOfLung_MonsterGroup;
    // 刷新怪物组（肺部破坏后)
    UPROPERTY()
    TArray<FBoss001SummonMinions_MonsterGroupSpawnerConfig> PostDestructionOfLung_MonsterGroup;
}

// MBBoss001召唤小怪（用于传参的下标的结构体）
USTRUCT()
struct FBoss001SummonMinions_IndexStruct
{
    UPROPERTY()
    int32 Index;
}

// MBBoss001召唤小怪（生成怪物产生的数据）
struct FBoss001SummonMinions_SpawnMosnterDataValue
{
    // 当前要处理的生成怪物组
    int32 CurrentGroupIndex;
    // 当前怪物组的生成点位
    FVector MonsterGroupPoint;
    // 当前怪物组生成怪物配置
    FBoss001SummonMinions_MonsterGroupSpawnerConfig SpawnerConfig;
    // 怪物要生成怪物的点位
    TArray<FVector> FilteringSpawnPoints;

    // 当前使用的生成配置的下标
    int32 IndexOfCurrentSpawnerConfig;
    // 当前生成怪物的数量
    int32 CountOfCurrentSpawner;
}

// MBBoss001召唤小怪（处理生成怪物的数据）
struct FBoss001SummonMinions_SpawnMosnterData
{
    // 完成生成怪物组的数量
    int32 FinishedSpawnGroupCount;
    // 拥有者投射到地面的点位
    FVector OwnerProjectPoint;
    // 拥有者初始向前方向
    FVector OwnerInitForwardDirection;
    // 过滤怪物组的生成点位
    TArray<FVector> GroupFilteringSpawnPoints;
    // 生成怪物的数据
    TArray<FBoss001SummonMinions_SpawnMosnterDataValue> SpawnDatas;

    // 重置数据
    void Reest()
    {
        FinishedSpawnGroupCount = 0;
        OwnerProjectPoint = FVector::ZeroVector;
        OwnerInitForwardDirection = FVector::ZeroVector;
        GroupFilteringSpawnPoints.Empty();
        SpawnDatas.Empty();
    }
}

// MBBoss001 召唤小怪
UCLASS(meta = (DisplayName = "MBBoss001召唤小怪"))
class UGA_Boss001SummonMinions_AS : UNeonAIAbilityPassiveBase
{
    // 激活技能是否恢复部位
    UPROPERTY(Category = "Config")
    bool bRecoverPart = true;
    // 刷怪配置
    UPROPERTY(Category = "Config")
    FBoss001SummonMinions_MonsterSpawningConfig SpawningConfig;
    // 查询导航高度偏移
    UPROPERTY(Category = "Config")
    float NavigationHeightOffsetQuery = 200.f;

    // 是否过滤非主导航面
    UPROPERTY(Category = "Navigation Region Filter")
    bool bFilterByMainRegion = true;

    // 是否允许临时导航面
    UPROPERTY(Category = "Navigation Region Filter", Meta = (EditCondition = "bFilterByMainRegion"))
    bool bAllowTempRegion = false;

#if EDITOR
#if EDITORONLY_DATA
    // 启用绘制调试模式
    UPROPERTY(Category = "Config")
    bool bEnableDebug = false;
#endif
#endif

    default ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;

    UPROPERTY(NotEditable)
    private TObjectPtr<UNeonAIMBBoss001Component> MBBoss001Component;

    UPROPERTY(NotEditable)
    private TObjectPtr<UBoss001BunkerComponent_AS> Boss001BunkerComponent;

    // 生成怪物使用的数据
    FBoss001SummonMinions_SpawnMosnterData SpawnMosnterData;

    UFUNCTION(BlueprintOverride)
    void OnAbilityAdded()
    {
        AActor OwnerActor = GetOwningActorFromActorInfo();

       MBBoss001Component = OwnerActor.GetComponentByClass(UNeonAIMBBoss001Component);
       Boss001BunkerComponent = OwnerActor.GetComponentByClass(UBoss001BunkerComponent_AS);
    }

    UFUNCTION(BlueprintOverride)
    void OnAbilityRemoved()
    {

    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        OnSummonMinions();
    }


    void FinishedSpawn()
    {
        EndAbility();
    }

    // 开始召唤怪物
    UFUNCTION()
    private void OnSummonMinions()
    {
        if (!IsValid(GetLyraAbilitySystemComponentFromActorInfo()))
        {
            return;
        }

        AActor OwnerActor = GetOwningActorFromActorInfo();

        SpawnMosnterData.Reest();

        SpawnMosnterData.OwnerInitForwardDirection = OwnerActor.GetActorForwardVector();
        FVector Point = OwnerActor.GetActorLocation() + FVector(0.f, 0.f, NavigationHeightOffsetQuery);
        // NOTE: 使用 Neon 导航 Region 过滤投射，避免在碎片导航面上选点。
        if (NeonNavigation::NeonProjectPointToNavigation(
            Point,
            SpawnMosnterData.OwnerProjectPoint, 
            nullptr, 
            nullptr, 
            FVector(1.f, 1.f, 2000.f),
            bFilterByMainRegion,
            bAllowTempRegion))
        {
#if EDITOR
#if EDITORONLY_DATA
            if (bEnableDebug)
            {
                System::DrawDebugConeInDegrees(
                    SpawnMosnterData.OwnerProjectPoint, 
                    SpawnMosnterData.OwnerInitForwardDirection, 
                    SpawningConfig.MosnterTargetingRadius, 
                    (SpawningConfig.MonsterTargetingAngle), 
                    0.f, 
                    30, 
                    FLinearColor(1.00, 0.00, 0.00), 
                    180.f, 
                    5.f);
            }
#endif
#endif
        }

        if (bRecoverPart)
        {
            MBBoss001Component.Get().RecoverAllEyesAndNozzle();
        }

        if (IsValid(Boss001BunkerComponent.Get()))
        {
            Boss001BunkerComponent.Get().CheckAndSpawnBunkers();
        }

        FInstancedStruct NextStructData;
        NextStructData.InitializeAs(FBoss001SummonMinions_IndexStruct());
        NextStructData.GetMutable(FBoss001SummonMinions_IndexStruct).Index = 0; 
        ToSpawnGroupMonsterAndToNext(NextStructData);
    }

    // 添加完成生成怪物组的次数
    void AddSpawnMonsterGroupFinishedCount()
    {
        SpawnMosnterData.FinishedSpawnGroupCount++;
        if (SpawnMosnterData.FinishedSpawnGroupCount == SpawningConfig.MonsterGroupPointNumber)
        {
            FinishedSpawn();
        }
    }

    UFUNCTION()
    private void ToSpawnGroupMonsterAndToNext(FInstancedStruct PassStruct)
    {
        SpawnGroupMonsterAndToNext(PassStruct.Get(FBoss001SummonMinions_IndexStruct).Index);
    }

    // 处理生成怪物组并且处理切换到下一个生成怪物组
    UFUNCTION()
    private void SpawnGroupMonsterAndToNext(int32 CurrentGroupIndex)
    {
        if (CurrentGroupIndex >= SpawningConfig.MonsterGroupPointNumber)
        {
            return;
        }

        float Spacing = (SpawningConfig.MonsterSpawnRadius + SpawningConfig.MonsterSpawnInterval);
        
        // 获取生成怪物组的点位
        FVector SpawnMonsterGroupPoint = GetRandomSpawnPoint(
            SpawnMosnterData.OwnerProjectPoint, 
            SpawnMosnterData.OwnerInitForwardDirection, 
            SpawningConfig.MosnterTargetingRadius,
            SpawningConfig.MonsterTargetingAngle,
            Spacing,
            SpawnMosnterData.GroupFilteringSpawnPoints);
    
#if EDITOR
#if EDITORONLY_DATA
        if (bEnableDebug)
        {
            System::DrawDebugCircle(
                SpawnMonsterGroupPoint, 
                SpawningConfig.MonsterSpawnRadius, 
                30, 
                FLinearColor(0.67, 0.00, 0.00), 
                180.f,
                5.f, 
                FVector(0.f, 1.f, 0.f), 
                FVector(1.f, 0.f, 0.f), 
                true);

            System::DrawDebugCircle(
                SpawnMonsterGroupPoint, 
                Spacing, 
                30, 
                FLinearColor(0.42, 0.00, 0.00), 
                180.f,
                5.f, 
                FVector(0.f, 1.f, 0.f), 
                FVector(1.f, 0.f, 0.f), 
                true);
        }
#endif
#endif

        FBoss001SummonMinions_SpawnMosnterDataValue DataValue;
        DataValue.CurrentGroupIndex = CurrentGroupIndex;
        DataValue.MonsterGroupPoint = SpawnMonsterGroupPoint;
        DataValue.SpawnerConfig = GetRandomGroupSpawnerConfig();

        SpawnMosnterData.SpawnDatas.Add(DataValue);
        // 生成怪物组中的怪物
        SpawnMonsterByGroupAndToNext(CurrentGroupIndex);

        // 是否还需要处理生成怪物组逻辑
        if (CurrentGroupIndex < SpawningConfig.MonsterGroupPointNumber)
        {
            FInstancedStruct NextStructData;
            NextStructData.InitializeAs(FBoss001SummonMinions_IndexStruct());
            NextStructData.GetMutable(FBoss001SummonMinions_IndexStruct).Index = CurrentGroupIndex + 1; 
            
            float NextTime = Math::RandRange(SpawningConfig.RandomSpawnGroupIntervalTime.X, SpawningConfig.RandomSpawnGroupIntervalTime.Y);
            // 处理下一个生成怪物组的逻辑
            Neon::SetTimerByNameWithStruct(this, n"ToSpawnGroupMonsterAndToNext", NextStructData, NextTime, false);
        }
    }

    UFUNCTION()
    private void ToSpawnMonsterByGroupAndToNext(FInstancedStruct PassStruct)
    {
        SpawnMonsterByGroupAndToNext(PassStruct.Get(FBoss001SummonMinions_IndexStruct).Index);
    }
    
    // 生成怪物组通过指定使用怪物组下标
    UFUNCTION()
    private void SpawnMonsterByGroupAndToNext(int32 GroupIndex)
    {
        if (!SpawnMosnterData.SpawnDatas.IsValidIndex(GroupIndex))
        {
            Warning(f"UGA_Boss001SummonMinions_AS::SpawnMonsterByGroupAndToNext Invalid Monster Group Generation!");
            return;
        }

        FBoss001SummonMinions_SpawnMosnterDataValue& Data = SpawnMosnterData.SpawnDatas[GroupIndex];

        if (!Data.SpawnerConfig.SpawnConfigs.IsValidIndex(Data.IndexOfCurrentSpawnerConfig))
        {
            return;
        }

        if (!Data.SpawnerConfig.SpawnConfigs[Data.IndexOfCurrentSpawnerConfig].MonsterType.IsValid())
        {
            Warning(f"UGA_Boss001SummonMinions_AS::SpawnMonsterByGroupAndToNext Monster Spawn Configuration Error!");
            return;
        }

        AActor OwnerActor = GetOwningActorFromActorInfo();

        // 获取生成怪物的点位
        FVector SpawnMonsterPoint = GetRandomSpawnPoint(
            Data.MonsterGroupPoint, 
            SpawnMosnterData.OwnerInitForwardDirection, 
            SpawningConfig.MonsterSpawnRadius,
            360.f,
            Data.SpawnerConfig.MinSpawnInterval,
            Data.FilteringSpawnPoints);

#if EDITOR
#if EDITORONLY_DATA
        if (bEnableDebug)
        {
            System::DrawDebugCircle(
                SpawnMonsterPoint, 
                Data.SpawnerConfig.MinSpawnInterval, 
                30, 
                FLinearColor(0.61, 0.40, 0.00), 
                180.f,
                5.f, 
                FVector(0.f, 1.f, 0.f), 
                FVector(1.f, 0.f, 0.f), 
                true);
        }
#endif
#endif

        FTransform SpawnMosnterTransform;
        SpawnMosnterTransform.SetLocation(SpawnMonsterPoint);
        SpawnMosnterTransform.SetRotation(OwnerActor.GetActorForwardVector().Rotation());

        UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();

        FNeonAISpawnRuntimeParameters SpawnRuntimeParameters;
        SpawnRuntimeParameters.SpawnTransform = SpawnMosnterTransform;
        SpawnRuntimeParameters.OverrideBehavior = SpawningConfig.OverrideBehaviorTag;
        SpawnRuntimeParameters.Level = UNeonAIManager::Get().GetDifficultConfigDefaultMonsterLevel();
        FNeonMassAISpawnResult AISpawnResult;
        bool bSucceed = MassAIEntitySubsystem.SpawnEntity(Data.SpawnerConfig.SpawnConfigs[Data.IndexOfCurrentSpawnerConfig].MonsterType, SpawnRuntimeParameters, AISpawnResult);

        if (!bSucceed)
        {
            Warning(f"UGA_Boss001SummonMinions_AS::SpawnMonsterByGroupAndToNext MassAIEntitySubsystem.SpawnEntity Fail!");
        }

        Data.CountOfCurrentSpawner++;

        // 是否是要切换到下个生成怪物类型
        bool bSwitchMonsterSpawnType = false;
        if (Data.CountOfCurrentSpawner >= Data.SpawnerConfig.SpawnConfigs[Data.IndexOfCurrentSpawnerConfig].Number)
        {
            Data.IndexOfCurrentSpawnerConfig++;
            Data.CountOfCurrentSpawner = 0;
            bSwitchMonsterSpawnType = true;
        }

        if (Data.SpawnerConfig.SpawnConfigs.IsValidIndex(Data.IndexOfCurrentSpawnerConfig))
        {
            FInstancedStruct NextStructData;
            NextStructData.InitializeAs(FBoss001SummonMinions_IndexStruct());
            NextStructData.GetMutable(FBoss001SummonMinions_IndexStruct).Index = GroupIndex;

            float NextSawpnTime;
            if (bSwitchMonsterSpawnType)
            {
                FVector2D SpawnInterval = GetOrderSpawnConfig(Data.SpawnerConfig.SpawnConfigs[Data.IndexOfCurrentSpawnerConfig].MonsterType).SpawnInterval;
                NextSawpnTime = Math::RandRange(SpawnInterval.X, SpawnInterval.Y);
            }
            else
            {
                NextSawpnTime = Math::RandRange(Data.SpawnerConfig.SpawnInterval.X, Data.SpawnerConfig.SpawnInterval.Y);
            }

            // 处理下一个生成怪物的逻辑
            Neon::SetTimerByNameWithStruct(this, n"ToSpawnMonsterByGroupAndToNext", NextStructData, NextSawpnTime, false);
        }
        else if (Data.IndexOfCurrentSpawnerConfig >= Data.SpawnerConfig.SpawnConfigs.Num())
        {
            // 已经完成怪物组生成了
            AddSpawnMonsterGroupFinishedCount();
            return;
        }
    }

    // 是被破怪肺部
    bool IsDestructionOfLung()
    {
        bool bDestruction = true;
        for (FName LungBoneName : SpawningConfig.LungNames)
        {
            if (MBBoss001Component.Get().GetPartIsValid(LungBoneName))
            {
                bDestruction = false;
                break;
            }
        }

        return bDestruction;
    }

    // 获取优先级生成配置
    FBoss001SummonMinions_OrderSpawnConfig GetOrderSpawnConfig(FGameplayTag Type)
    {
        int32 ConfigIndex = GetMonsterTypeOrder(Type);
        if (SpawningConfig.SpawnOrderConfigs.IsValidIndex(ConfigIndex))
        {
            return SpawningConfig.SpawnOrderConfigs[ConfigIndex];
        }

        return FBoss001SummonMinions_OrderSpawnConfig();
    }

    // 获取怪物类型的优先级
    int32 GetMonsterTypeOrder(FGameplayTag Type)
    {
        for (int32 i = 0; i < SpawningConfig.SpawnOrderConfigs.Num(); i++)
        {
            if (SpawningConfig.SpawnOrderConfigs[i].SizeType == UNeonAIManager::Get().GetMonsterSizeByTag(Type))
            {
                return i;
            }
        }

        return -1;
    }


    // 获取随机生成怪物组的配置
    FBoss001SummonMinions_MonsterGroupSpawnerConfig GetRandomGroupSpawnerConfig()
    {
        FBoss001SummonMinions_MonsterGroupSpawnerConfig Config;

        if (IsDestructionOfLung())
        {
            if (SpawningConfig.PostDestructionOfLung_MonsterGroup.Num() == 0)
            {
                return Config;
            }

            int32 RandomIndex = Math::RandRange(0, SpawningConfig.PostDestructionOfLung_MonsterGroup.Num() - 1);
            Config = SpawningConfig.PostDestructionOfLung_MonsterGroup[RandomIndex];
        }
        else
        {
            if (SpawningConfig.PreDestructionOfLung_MonsterGroup.Num() == 0)
            {
                return Config;
            }

            int32 RandomIndex = Math::RandRange(0, SpawningConfig.PreDestructionOfLung_MonsterGroup.Num() - 1);
            Config = SpawningConfig.PreDestructionOfLung_MonsterGroup[RandomIndex];
        }

        // 排序生成怪物的顺序
        TArray<FInstancedStruct> SortStructs;
        for (FBoss001SummonMinions_MonsterSpawnerConfig TempConfig : Config.SpawnConfigs)
        {
            FInstancedStruct TemStruct;
            TemStruct.InitializeAs(FBoss001SummonMinions_MonsterSpawnerConfig);
            TemStruct.GetMutable(FBoss001SummonMinions_MonsterSpawnerConfig) = TempConfig;
            SortStructs.Add(TemStruct);
        }

        // 使用实例化结构体进行排序
        FOnNeonSortInstancedStructEvent SortEvent;
        SortEvent.BindUFunction(this, n"SortInstancedStructEvent");
        Neon::SortInstancedStruct(SortStructs, SortEvent);

        Config.SpawnConfigs.Empty();
        for (FInstancedStruct TempStruct : SortStructs)
        {
            Config.SpawnConfigs.Add(TempStruct.Get(FBoss001SummonMinions_MonsterSpawnerConfig));
        }

        return Config;
    }

    UFUNCTION()
    private bool SortInstancedStructEvent(const FInstancedStruct& in A, const FInstancedStruct& in B)
    {
        int32 AIndex = GetMonsterTypeOrder(A.Get(FBoss001SummonMinions_MonsterSpawnerConfig).MonsterType);
        int32 BIndex = GetMonsterTypeOrder(B.Get(FBoss001SummonMinions_MonsterSpawnerConfig).MonsterType);
        return AIndex < BIndex;
    }

    // 获取随机生成点
    FVector GetRandomSpawnPoint(
        FVector Origin, 
        FVector ForwardDirection,
        float Radius,
        float AngleRange,
        float SpacingRadius,
        TArray<FVector>& out FilteringSpawnPoints,
        FVector QueryExtent = FVector(5.f, 5.f, 2000.f))
    {
        float Spacing = (SpacingRadius * 2);
        FVector FinalPoint = FVector::ZeroVector;
        FVector RandomPoint = FVector::ZeroVector;


        for (int32 i = 0; i < SpawningConfig.RandomPointAttemptCount; i++)
        {
            // 规范化前向方向
            FVector NormalizedForward = ForwardDirection.GetSafeNormal();

            // 生成随机角度
            float RandomAngle = Math::RandRange(-AngleRange * 0.5f, AngleRange * 0.5f);
            
            // 使用平方根来获得更均匀的分布
            float RandomDistance = Math::Sqrt(Math::RandRange(0.0f, 1.0f)) * Radius;
            
            // 将角度转换为弧度
            float AngleInRadians = Math::DegreesToRadians(RandomAngle);
            
            // 创建旋转（使用上向量作为旋转轴）
            FQuat RotationQuat = FQuat(FVector::UpVector, AngleInRadians);
            
            // 旋转前向方向
            FVector RandomDirection = RotationQuat.RotateVector(NormalizedForward);
            
            // 计算随机位置
            RandomPoint = Origin + RandomDirection * RandomDistance;

            bool bValid = true;
            for (FVector SpawnPoint : FilteringSpawnPoints)
            {   
                if (SpawnPoint.Dist2D(RandomPoint) < Spacing)
                {
                    bValid = false;
                    break;
                }
            }

            if (!bValid)
            {
                continue;
            }

            FVector Point = RandomPoint + FVector(0.f, 0.f, NavigationHeightOffsetQuery);
            // NOTE: 使用 Neon 导航 Region 过滤投射，避免在碎片导航面上选点。
            if (NeonNavigation::NeonProjectPointToNavigation(
                Point,
                FinalPoint,
                nullptr,
                nullptr,
                QueryExtent,
                bFilterByMainRegion,
                bAllowTempRegion))
            {
                FilteringSpawnPoints.Add(RandomPoint);
                return FinalPoint;
            }
            else
            {
                Warning(f"UGA_Boss001SummonMinions_AS::GetRandomSpawnPoint ProjectPointToNavigation It failed!");
            }
        }

        return RandomPoint;
    }
}
