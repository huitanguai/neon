// MBBoss001进食成功: 护甲怪 (炮弹生成轨迹求解配置)
struct FBoss001ArmorEatingMonsterEffect_ProjectileSolutionConfig
{   
    // 炮弹重力
    UPROPERTY()
    float GravityZ = 981.f;
    // 预计最小速度
    UPROPERTY()
    float MinSpeed = 1.f;
    // 预计最大速度
    UPROPERTY()
    float MaxSpeed = 10000.f;
    // 预计Up最小角度
    UPROPERTY()
    float MinAngleDegrees = 30.f;
    // 预计Up最大角度
    UPROPERTY()
    float MaxAngleDegrees = 70.f;
}

// MBBoss001进食成功: 护甲怪 (炮弹生成配置)
struct FBoss001ArmorEatingMonsterEffect_ProjectileSpawnConfig
{
    // 炮弹最小数量
    UPROPERTY(Category = "Config")
    int32 MinProjectileNumber = 15;
    // 炮弹最大数量
    UPROPERTY(Category = "Config")
    int32 MaxProjectileNumber = 20;
    // 每次炮弹生成间隔
    UPROPERTY(Category = "Config")
    FVector2D SpawnProjectileInterval = FVector2D(0.2f, 0.5f);
    // 每次间隔生成的炮弹最小数量
    UPROPERTY(Category = "Config")
    int32 MinSpawnProjectileNumberPerInterval = 1;
    // 每次间隔生成的炮弹最大数量
    UPROPERTY(Category = "Config")
    int32 MaxSpawnProjectileNumberPerInterval = 4;
}

// MBBoss001进食成功: 护甲怪 (炮弹生成使用的数据)
struct FBoss001ArmorEatingMonsterEffect_ProjectileSpawnData
{
    // 炮弹目标位置点位（前几个点位为玩家锁定点位）
    TArray<FVector> ProjectileTargetsPoint;
}

// MBBoss001进食成功: 护甲怪 (记录下标的结构体)
struct FBoss001ArmorEatingMonsterEffect_Index
{
    int32 Index = 0;
}

UCLASS(Meta = (DisplayName = "MBBoss001进食成功: 护甲怪(进食护甲怪成功技能效果)"))
class UGA_Boss001ArmorEatingMonsterEffect_AS : UNeonAIAbilityMontageBase
{
    // 尝试生成随机点位的上限次数
    UPROPERTY(Category = "Config")
    int32 RandomPointAttemptCount = 50;
    // 忽略炮弹锁定范围
    UPROPERTY(Category = "Config")
    float IgnoreProjectileLockRange = 300.f;
    // 炮弹锁定范围
    UPROPERTY(Category = "Config")
    float ProjectileLockRange = 1500.f;
    // 炮弹锁定角度
    UPROPERTY(Category = "Config")
    float ProjectileLockAngleHalf = 135.f;
    // 生成飞弹配置
    UPROPERTY(Category = "Config")
    TArray<FBoss001ArmorEatingMonsterEffect_ProjectileSpawnConfig> ProjectileSpawnConfigs;
    // 炮弹与炮弹之间位置最小间隔
    UPROPERTY(Category = "Config")
    float MinProjectileLocationInterval = 200.f;
    // 生成炮弹位置所使用的插槽
    UPROPERTY(Category = "Config")
    FName SocketName;
    // 插槽相对位置
    UPROPERTY(Category = "Config")
    FVector SocketRelativeLocation;
    // 插槽相对旋转
    UPROPERTY(Category = "Config")
    FRotator SocketRelativeRotation;
    // 炮弹注册ID
    UPROPERTY(Category = "Config")
    FDataRegistryId ProjectileRegistryId;
    // 检测命中点的高度偏移
    UPROPERTY(Category = "Config")
    float ValidateImpactHeightOffset = 300.f;
    // 使用导航查询炮弹目标点（用射线检测可能会比较耗）
    UPROPERTY(Category = "Config")
    bool bUseNavigationQuery = true;
    // 炮弹生成轨迹求解配置
    UPROPERTY(Category = "Config")
    FBoss001ArmorEatingMonsterEffect_ProjectileSolutionConfig ProjectileSolutionConfig;

#if EDITORONLY_DATA
    // 启用调试
    UPROPERTY(Category = "Config")
    bool bEnableDebug = false;
#endif
    
    UPROPERTY(NotEditable)
    TObjectPtr<UNeonProjectileComponent> NeonProjectileComponent;

    // 生成炮弹的数据
    TArray<FBoss001ArmorEatingMonsterEffect_ProjectileSpawnData> ProjectileSpawnDatas;
    
    // 当前触发生成炮弹的次数
    int32 TriggerSpawnProjectileCount;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        TriggerSpawnProjectileCount = 0;
        NeonProjectileComponent = GetOwningActorFromActorInfo().GetComponentByClass(UNeonProjectileComponent);
    }

    UFUNCTION(BlueprintOverride)
	void OnReceivedGameplayEvent(FGameplayTag EventTag, FGameplayEventData EventData)
    {
        // 是生成炮弹事件
        if (EventTag == GameplayTags::TriggerTag_AI_Agent_MBBoss001_SpawnProjectile)
        {
            OnSpawnProjectileEventNotify();
        }
        // 是锁定玩家位置事件
        else if (EventTag == GameplayTags::TriggerTag_AI_Agent_MBBoss001_LockTarget)
        {
            OnLockPlayerPositioEventNotify();
        }
    }

    // 锁定玩家位置事件通知
    void OnLockPlayerPositioEventNotify()
    {
        // 获取玩家当前位置点位
        FBoss001ArmorEatingMonsterEffect_ProjectileSpawnData TempProjectileSpawnData;
        TempProjectileSpawnData.ProjectileTargetsPoint = GetTargetActorsPoint();
        ProjectileSpawnDatas.Add(TempProjectileSpawnData);
    }

    // 收到生成炮弹事件通知
    void OnSpawnProjectileEventNotify()
    {   
        if (!ProjectileSpawnConfigs.IsValidIndex(TriggerSpawnProjectileCount))
        {
            Warning(f"UGA_Boss001ArmorEatingMonsterEffect_AS::OnSpawnProjectileEventNotify ProjectileSpawnConfigs No configuration available!");
            return;
        }

        if (!ProjectileSpawnDatas.IsValidIndex(TriggerSpawnProjectileCount))
        {
            Warning(f"UGA_Boss001ArmorEatingMonsterEffect_AS::OnSpawnProjectileEventNotify ProjectileSpawnDatas Invliad!");
            return;
        }

        ANeonAICharacter OwnerCharacter = GetNeonAICharacter();

        FBoss001ArmorEatingMonsterEffect_ProjectileSpawnData& SpawnDataRef = ProjectileSpawnDatas[TriggerSpawnProjectileCount];
        FBoss001ArmorEatingMonsterEffect_ProjectileSpawnConfig SpawnConfig = ProjectileSpawnConfigs[TriggerSpawnProjectileCount];

        int32 SpawnNumber = Math::RandRange(SpawnConfig.MinProjectileNumber, SpawnConfig.MaxProjectileNumber);

        // 减去已经锁定玩家目标点数量
        SpawnNumber = SpawnNumber - SpawnDataRef.ProjectileTargetsPoint.Num();
        
        FVector OwneractorLocation;
       
        FVector ProjectilePoint = OwnerCharacter.GetActorLocation() + FVector(0.f, 0.f, ( OwnerCharacter.CapsuleComponent.GetScaledCapsuleHalfHeight() * -1.f));
        if (!UNavigationSystemV1::ProjectPointToNavigation(
            ProjectilePoint, 
            OwneractorLocation, 
            nullptr, 
            nullptr, 
            FVector(5.f, 5.f, 2000.f)))
        {
            OwneractorLocation = ProjectilePoint;
        }

        TArray<FVector> FilteringSpawnPoints;
        // 获取剩余的炮弹生成点位
        for (int32 i = 0; i < SpawnNumber; i++)
        {
            FVector RnadomPoint = GetRandomPoint(
                OwneractorLocation, 
                OwnerCharacter.GetActorForwardVector(), 
                IgnoreProjectileLockRange,
                ProjectileLockRange, 
                (ProjectileLockAngleHalf * 2.f), 
                MinProjectileLocationInterval,
                FilteringSpawnPoints);

            SpawnDataRef.ProjectileTargetsPoint.Add(RnadomPoint);
        }

#if EDITOR
#if EDITORONLY_DATA
        if (bEnableDebug)
        {
            for (FVector TargetPoint : SpawnDataRef.ProjectileTargetsPoint)
            {
                System::DrawDebugSphere(TargetPoint, 30.f, 30, FLinearColor(1.00, 0.00, 0.00), 30.f, 2.f);
            }
        }
#endif
#endif
        ToSpawnProjectileByIndex(TriggerSpawnProjectileCount);
        TriggerSpawnProjectileCount++;
    }

    // 炮弹通过生成配置的下标
    void ToSpawnProjectileByIndex(int32 ConfigIndex)
    {
        FInstancedStruct PassStruct;
        PassStruct.InitializeAs(FBoss001ArmorEatingMonsterEffect_Index);
        PassStruct.GetMutable(FBoss001ArmorEatingMonsterEffect_Index).Index = ConfigIndex;
        SpawnProjectileByIndex(PassStruct);
    }

    // 生成炮弹通过生成配置的下标
    UFUNCTION()
    private void SpawnProjectileByIndex(FInstancedStruct PassStruct)
    {
        int32 ConfigIndex = PassStruct.Get(FBoss001ArmorEatingMonsterEffect_Index).Index;

        if (!ProjectileSpawnConfigs.IsValidIndex(ConfigIndex))
        {
            return;
        }

        if (!ProjectileSpawnDatas.IsValidIndex(ConfigIndex))
        {
            return;
        }

        ANeonAICharacter OwnerCharacter = GetNeonAICharacter();
        
        FBoss001ArmorEatingMonsterEffect_ProjectileSpawnData& SpawnDataRef = ProjectileSpawnDatas[ConfigIndex];
        FBoss001ArmorEatingMonsterEffect_ProjectileSpawnConfig SpawnConfig = ProjectileSpawnConfigs[ConfigIndex];
        
        if (SpawnDataRef.ProjectileTargetsPoint.Num() <= 0)
        {
            return;
        }

        FVector  ProjectileLocation  = OwnerCharacter.Mesh.GetSocketLocation(SocketName);
        FRotator ProjectileRotation = OwnerCharacter.Mesh.GetSocketRotation(SocketName);
        
        ProjectileLocation = ProjectileLocation + ProjectileRotation.RotateVector(SocketRelativeLocation);
        ProjectileRotation = SocketRelativeRotation.Compose(ProjectileRotation);

        int32 SpawnNumber = Math::RandRange(SpawnConfig.MinSpawnProjectileNumberPerInterval, SpawnConfig.MaxSpawnProjectileNumberPerInterval);

        for (int32 i = 0; i < SpawnNumber; i++)
        {
            if (SpawnDataRef.ProjectileTargetsPoint.Num() <= 0)
            {
                break;
            }

            int32 RandomPointIndex = Math::RandRange(0, (SpawnDataRef.ProjectileTargetsPoint.Num() - 1));
            
            float OutAngle;
            FVector OutVelocity;
            bool bSucceed = NeonProjectilePredictorFunction::CalculateProjectileParams(
                ProjectileLocation,
                SpawnDataRef.ProjectileTargetsPoint[RandomPointIndex],
                ProjectileSolutionConfig.GravityZ, 
                ProjectileSolutionConfig.MinSpeed, 
                ProjectileSolutionConfig.MaxSpeed,
                ProjectileSolutionConfig.MinAngleDegrees, 
                ProjectileSolutionConfig.MaxAngleDegrees, 
                OutVelocity,
                OutAngle);

            if (!bSucceed)
            {
                Warning(f"UGA_Boss001ArmorEatingMonsterEffect_AS::SpawnProjectileByIndex No effective projection solution");
                continue;
            }
            
            // 移除已经使用点位
            SpawnDataRef.ProjectileTargetsPoint.RemoveAt(RandomPointIndex);

            // 初始化生成飞弹数据
            FProjectileLaunchParams LaunchParam;
            TArray<FProjectileLaunchDiffParams> DiffParams;
            LaunchParam.SpawnTransform.SetLocation(ProjectileLocation);
            LaunchParam.SpawnTransform.SetRotation(OutVelocity.Rotation());
            LaunchParam.LaunchGravityOverride = ProjectileSolutionConfig.GravityZ;
            LaunchParam.RegistryId = ProjectileRegistryId;
            LaunchParam.LaunchVelocity = OutVelocity.Size();
            
            // 生成飞弹
            NeonProjectileComponent.Get().PredictLaunchProjectilesBatch(LaunchParam, DiffParams);
        }

        // 没有可锁定的点位生成完毕
        if (SpawnDataRef.ProjectileTargetsPoint.Num() <= 0)
        {
            return;
        }

        float SpawnTime = Math::RandRange(SpawnConfig.SpawnProjectileInterval.X, SpawnConfig.SpawnProjectileInterval.Y);

        Neon::SetTimerByNameWithStruct(this, n"SpawnProjectileByIndex", PassStruct, SpawnTime, false);
    }

    // 获取目标Actor
    TArray<FVector> GetTargetActorsPoint()
    {
        TArray<FVector> TargetActorsPoint;

        ANeonAICharacter OwnerCharacter = GetNeonAICharacter();
        FVector SelfLocation = OwnerCharacter.GetActorLocation() + FVector(0.f, 0.f, (OwnerCharacter.CapsuleComponent.GetScaledCapsuleHalfHeight() * -1.f));
        for (APlayerState PlayerState : Gameplay::GetGameState().PlayerArray)
        {
            FVector TargetLocation = PlayerState.GetPawn().GetActorLocation();
            
            float Distance = SelfLocation.Dist2D(TargetLocation);
            // 判断玩家在不在距离内已经在夹角内
            if (Distance < ProjectileLockRange 
                && IsPointInAngleByDegrees(SelfLocation, TargetLocation, OwnerCharacter.GetActorForwardVector(), ProjectileLockAngleHalf))
            {
                TargetActorsPoint.Add(PlayerState.GetPawn().GetActorLocation());    
            }
        }

#if EDITOR
#if EDITORONLY_DATA
        if (bEnableDebug)
        {
            System::DrawDebugConeInDegrees(
                SelfLocation, 
                OwnerCharacter.GetActorForwardVector(), 
                ProjectileLockRange, 
                ProjectileLockAngleHalf, 
                1.f, 
                30, 
                FLinearColor(1.00, 0.85, 0.00), 
                30.f, 
                5.f);
        }
#endif 
#endif

        return TargetActorsPoint;
    }

    // 目标点在角度范围内吗
    bool IsPointInAngleByDegrees(FVector Point, FVector TargetPoint, FVector ForwardDir, float HalfAngleDeg)
    {
        FVector ToTargetPoint = TargetPoint - Point;
        
        FVector ForwardNormal = ForwardDir.GetSafeNormal();
        FVector ToTargetPointNormal = ToTargetPoint.GetSafeNormal();
        
        // 1. 计算点积并夹紧到有效范围（避免浮点误差）
        float Dot = ForwardNormal.DotProduct(ToTargetPointNormal);
        Dot = Math::Clamp(Dot, -1.0f, 1.0f);
        
        // 2. 计算角度（度）
        float AngleDeg = Math::RadiansToDegrees(Math::Acos(Dot));
        
        // 3. 判断
        return AngleDeg <= HalfAngleDeg;
    }

    // 获取随机点位
    FVector GetRandomPoint(
        FVector Origin, 
        FVector ForwardDirection,
        float IgnoreRadius,
        float Radius,
        float AngleRange,
        float SpacingRadius,
        TArray<FVector>& out FilteringSpawnPoints)
    {
        float Spacing = (SpacingRadius * 2);
        FVector FinalPoint = FVector::ZeroVector;
        FVector RandomPoint = FVector::ZeroVector;

        // 查找合适的随机点位
        for (int32 i = 0; i < RandomPointAttemptCount; i++)
        {
            // 规范化前向方向
            FVector NormalizedForward = ForwardDirection.GetSafeNormal();

            // 生成随机角度
            float RandomAngle = Math::RandRange(-AngleRange * 0.5f, AngleRange * 0.5f);
            
            // 使用平方根来获得更均匀的分布
            // float RandomDistance = Math::Sqrt(Math::RandRange(0.25f, 1.0f)) * Radius;

            float RandomDistance = Math::RandRange(IgnoreRadius, Radius);
            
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

            bool bValidPoint = false;

            // 选择是那种方式进行查询点使用
            if (bUseNavigationQuery)
            {
                FVector Point = RandomPoint + FVector(0.f, 0.f, ValidateImpactHeightOffset);
                if (UNavigationSystemV1::ProjectPointToNavigation(Point, FinalPoint, nullptr, nullptr, FVector(5.f, 5.f, 2000.f)))
                {
                    bValidPoint = true;
                }
            }
            else
            {
                TArray<EObjectTypeQuery> ObjectTypes;
                ObjectTypes.Add(EObjectTypeQuery::WorldStatic);
                EDrawDebugTrace DrawDebugType = EDrawDebugTrace::None;
#if EDITOR
#if EDITORONLY_DATA
                if (bEnableDebug)
                {
                    DrawDebugType = EDrawDebugTrace::ForDuration;
                }
#endif
#endif
                FHitResult HitResult;
                FVector StartLocation = RandomPoint + FVector(0.f, 0.f, ValidateImpactHeightOffset);
                FVector EndLocation = RandomPoint + FVector(0.f, 0.f, ValidateImpactHeightOffset * -1.f);

                FCollisionObjectQueryParams(ECollisionChannel::ECC_WorldStatic);
                bool bHit = System::LineTraceSingleForObjects(
                    StartLocation,
                    EndLocation,
                    ObjectTypes,
                    false, 
                    TArray<AActor>(),
                    DrawDebugType,
                    HitResult,
                    true,
                    FLinearColor(1.00, 0.00, 0.00),
                    FLinearColor(0.24, 1.00, 0.00),
                    30.f);

                if (bHit)
                {
                    FinalPoint = HitResult.ImpactPoint;
                    bValidPoint = true;
                }
            }
            
            if (bValidPoint)
            {
                FilteringSpawnPoints.Add(RandomPoint);
                return FinalPoint;
            }
            else
            {
                Log(f"UGA_Boss001ArmorEatingMonsterEffect_AS::GetRandomPoint Failed to attempt to retrieve point!");
            }
        }

        return RandomPoint;
    }
}