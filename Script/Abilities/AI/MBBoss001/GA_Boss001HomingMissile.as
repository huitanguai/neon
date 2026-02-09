// MBBoss001跟踪飞弹（喷口选择方式）
enum EBoss001HomingMissile_NozzleSelectionMode
{
    // 顺时针
    Clockwise,
    // 逆时针
    Counterclockwise,
    // 随机
    Rnadom
}

// MBBoss001跟踪飞弹（喷口挂点配置）
struct FBoss001HomingMissile_NozzlePylonConfig
{
    // 喷口插槽名字
    UPROPERTY()
    FName ZozzleSocket;
    // 喷口部位名字
    UPROPERTY()
    FName ZozzlePartName;
    // 喷口插槽的相对位置
    UPROPERTY()
    FVector RelativeNozzleLocation;
    // 喷口插槽的相对旋转
    UPROPERTY()
    FRotator RelativeNozzleRotation;
}

// MBBoss001跟踪飞弹（配置）
struct FBoss001HomingMissile_Config
{
    // 跟踪飞弹之前需要等待时间
    UPROPERTY()
    float WaitTimeSpawnTime = 2.f;
    // 喷口生成的随机方向最大Yaw范围
    UPROPERTY()
    float NozzleSpawnRandomDegress_MaxYaw = 30.f;
    // 喷口生成的随机方向最大Pitch范围
    UPROPERTY()
    float NozzleSpawnRandomDegress_MaxPitch = 30.f;
    // 喷口挂点配置
    UPROPERTY()
    TArray<FBoss001HomingMissile_NozzlePylonConfig> NozzlePylonConfigs;
    // 喷口选择的方式
    UPROPERTY()
    EBoss001HomingMissile_NozzleSelectionMode NozzleSelectionMode;
    // 喷口和喷口发射飞弹的间隔
    UPROPERTY()
    float NozzleMissileLaunchInterval = 1.f;
    // 飞弹数量
    UPROPERTY()
    int32 MissileCount = 3;
    // 飞弹发射间隔
    UPROPERTY()
    float MissileLaunchInterval = 2.5f;
    // 是否启用一个喷口发射完所有飞弹再去激活下一个喷口
    UPROPERTY()
    bool bNozzleWwitchAfterLaunchCompletion = false;
    // 飞弹注册ID
    UPROPERTY()
    FDataRegistryId MissileRegistryId;
#if EDITORONLY_DATA
    // 启用调试
    UPROPERTY()
    bool bEnableDebug = false;
#endif
}

// MBBoss001跟踪飞弹（用于传参的下标的结构体）
USTRUCT()
struct FBoss001HomingMissile_IndexStruct
{
    UPROPERTY()
    int32 Index;
}

// MBBoss001跟踪飞弹（生成数据）
struct FBoss001HomingMissile_SpawnData
{    
    // 当前处理喷口逻辑的下标
    int32 CurrentNozzleIndex = 0;

    // 最大喷口数量
    int32 MaxNozzleNumber = 0;

    // 喷口生成飞弹的计数
    int32 SpawnNozzleCount = 0;

    // 记录生成逻辑的完成喷口
    TArray<FName> FinishedNozzleArray;

    // 记录喷口发射飞弹的计数 <int32（喷口下标），int32（生成数量）>
    TMap<int32, int32> MissileSpawnCounts;

    // 随机喷口下标数组
    TArray<int32> RnadomNozzleIndexes;

    // 处理生成结束了
    bool bIsEnd = false;

    void Reset()
    {
        CurrentNozzleIndex = 0;
        MaxNozzleNumber = 0;
        SpawnNozzleCount = 0;
        FinishedNozzleArray.Empty();
        MissileSpawnCounts.Empty();
        RnadomNozzleIndexes.Empty();
    }
}

// MBBoss001跟踪飞弹
UCLASS(Meta = (DisplayName = "MBBoss001跟踪飞弹"))
class UGA_Boss001HomingMissile_AS : UNeonAIAbilityBase
{
    
    // 跟踪飞弹的配置
    UPROPERTY(Category = "Config")
    FBoss001HomingMissile_Config HomingMissileConfg;

    default ActivationPolicy = ELyraAbilityActivationPolicy::OnInputTriggered;

    // 跟踪飞弹生成的数据
    FBoss001HomingMissile_SpawnData SpawnData;

    // 锁定目标的Actor
    UPROPERTY(NotEditable)
    TObjectPtr<AActor> TargetLockActor;

    UPROPERTY(NotEditable)
    TObjectPtr<UNeonProjectileComponent> NeonProjectileComponent;

    UPROPERTY(NotEditable)
    TObjectPtr<UNeonAIMBBoss001Component> MBBoss001Component;

    UFUNCTION(BlueprintOverride)
    void OnAbilityAdded()
    {
        NeonProjectileComponent = GetOwningActorFromActorInfo().GetComponentByClass(UNeonProjectileComponent);
        MBBoss001Component = GetOwningActorFromActorInfo().GetComponentByClass(UNeonAIMBBoss001Component);
    }

    UFUNCTION(BlueprintOverride)
    void OnAbilityRemoved()
    {
    }

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        OnTriggerSkill();
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {

    }

    // 添加喷口逻辑处理完成的计数
    void AddFinishedNozzleCount(int32 NozzleIndex)
    {
        if (!HomingMissileConfg.NozzlePylonConfigs.IsValidIndex(NozzleIndex))
        {
            return;
        }

        // 获取可用喷口
        TArray<FName> EnabledNozzles;

        for (const FBoss001HomingMissile_NozzlePylonConfig& PylonConfg : HomingMissileConfg.NozzlePylonConfigs)
        {
            if (MBBoss001Component.Get().GetPartIsValid(PylonConfg.ZozzlePartName))
            {
                EnabledNozzles.Add(PylonConfg.ZozzlePartName);
            }
        }

        if (EnabledNozzles.Num() == 0)
        {
            EndAbility();
            return;
        }

        // 添加已经完成的喷口
        SpawnData.FinishedNozzleArray.Add(HomingMissileConfg.NozzlePylonConfigs[NozzleIndex].ZozzlePartName);

        bool bCanEnded = true;
        // 判断是否已经完成喷口逻辑
        for (FName TempEnabledNozzle : EnabledNozzles)
        {
            if (!SpawnData.FinishedNozzleArray.Contains(TempEnabledNozzle))
            {
                bCanEnded = false;
                break;
            }
        }

        if (bCanEnded)
        {
            // 完成所有喷口生成逻辑
            SpawnData.bIsEnd = true;
            SpawnData.Reset();
            EndAbility();
        }
    }

    void OnTriggerSkill()
    {
        ANeonAIController NeonAIController = GetNeonAIController();

        if (!IsValid(NeonAIController))
        {
            return;
        }

        TArray<AActor> IdentifiedActors = NeonAIController.GetAIHatredComponent().GetAllIdentifiedActors();

        if (IdentifiedActors.Num() == 0)
        {
            Warning(f"UGA_Boss001HomingMissile_AS::OnTriggerSkill No target locked.");
            return;
        }

        // 随机获取锁定目标
        int32 RandomIndex = Math::RandRange(0, (IdentifiedActors.Num() - 1));
        TargetLockActor = IdentifiedActors[RandomIndex];

        if (!IsValid(TargetLockActor.Get()))
        {
            return;
        }

        SpawnData.bIsEnd = false;

        // 处理喷口生成飞弹的逻辑
        if (HomingMissileConfg.WaitTimeSpawnTime > 0.f)
        {
            System::SetTimerByName(this, n"ToHandleMissileSpawn", HomingMissileConfg.WaitTimeSpawnTime, false);
        }
        else
        {
            ToHandleMissileSpawn();
        }
    }

    // 通知喷口逻辑处理完成了
    void NotifyNozzleFinished(int32 NozzleIndex)
    {
        if (HomingMissileConfg.bNozzleWwitchAfterLaunchCompletion)
        {
            WaitToHandleMissileSpawnAndToNext();
        }

        AddFinishedNozzleCount(NozzleIndex);
    }

    // 获取有效的部位
    bool GetPartIsValid(FName PartName)
    {   
        if (PartName.IsNone())
        {
            return false;
        }

        if (!IsValid(MBBoss001Component.Get()))
        {
            return false;
        }

        return MBBoss001Component.Get().GetPartIsValid(PartName);
    }

    // 计算喷口的使用的下标
    int32 CalNozzleIndex()
    {
        if (HomingMissileConfg.NozzleSelectionMode == EBoss001HomingMissile_NozzleSelectionMode::Clockwise)
        {
            if (SpawnData.CurrentNozzleIndex >= SpawnData.MaxNozzleNumber)
            {
                return -1;
            }
            
            int32 NozzleIndex = SpawnData.CurrentNozzleIndex;

            // 获取有效的喷口
            while (NozzleIndex < SpawnData.MaxNozzleNumber)
            {
                NozzleIndex = NozzleIndex + 1;
                if (HomingMissileConfg.NozzlePylonConfigs.IsValidIndex(NozzleIndex))
                {
                    if (GetPartIsValid(HomingMissileConfg.NozzlePylonConfigs[NozzleIndex].ZozzlePartName))
                    {
                       return NozzleIndex;
                    }
                }
            }

            return -1;
        }
        else if (HomingMissileConfg.NozzleSelectionMode == EBoss001HomingMissile_NozzleSelectionMode::Counterclockwise)
        {   
            if (SpawnData.CurrentNozzleIndex < 0)
            {
                return -1;
            }

            int32 NozzleIndex = SpawnData.CurrentNozzleIndex;

            // 获取有效的喷口
            while (NozzleIndex > 0)
            {
                NozzleIndex = NozzleIndex - 1;
                if (HomingMissileConfg.NozzlePylonConfigs.IsValidIndex(NozzleIndex))
                {
                    if (GetPartIsValid(HomingMissileConfg.NozzlePylonConfigs[NozzleIndex].ZozzlePartName))
                    {
                       return NozzleIndex;
                    }
                }
            }

            return -1;
        }
        else if (HomingMissileConfg.NozzleSelectionMode == EBoss001HomingMissile_NozzleSelectionMode::Rnadom)
        {
            if (SpawnData.RnadomNozzleIndexes.Num() == 0)
            {
                return -1;
            }
            
            // 获取有效的喷口
            while (SpawnData.RnadomNozzleIndexes.Num() > 0)
            {
                int32 RandomIndex = Math::RandRange(0, (SpawnData.RnadomNozzleIndexes.Num() - 1));
                int32 NozzleIndex = SpawnData.RnadomNozzleIndexes[RandomIndex];
                SpawnData.RnadomNozzleIndexes.RemoveAt(RandomIndex);
                if (HomingMissileConfg.NozzlePylonConfigs.IsValidIndex(NozzleIndex))
                {
                    if (GetPartIsValid(HomingMissileConfg.NozzlePylonConfigs[NozzleIndex].ZozzlePartName))
                    {
                       return NozzleIndex;
                    }
                }
            }

            return -1;
        }

        return -1;
    }

    // 前往处理喷口的生成
    UFUNCTION()
    private void ToHandleMissileSpawn()
    {
        SpawnData.MaxNozzleNumber = HomingMissileConfg.NozzlePylonConfigs.Num();

        if (HomingMissileConfg.NozzleSelectionMode == EBoss001HomingMissile_NozzleSelectionMode::Clockwise)
        {
            SpawnData.CurrentNozzleIndex = -1;
        }
        else if (HomingMissileConfg.NozzleSelectionMode == EBoss001HomingMissile_NozzleSelectionMode::Counterclockwise)
        {
            SpawnData.CurrentNozzleIndex = SpawnData.MaxNozzleNumber;
        }
        else if (HomingMissileConfg.NozzleSelectionMode == EBoss001HomingMissile_NozzleSelectionMode::Rnadom)
        {
            for (int32 i = 0; i < SpawnData.MaxNozzleNumber; i++)
            {
                SpawnData.RnadomNozzleIndexes.Add(i);
            }

        }

        SpawnData.CurrentNozzleIndex = CalNozzleIndex();
        HandleMissileSpawnAndToNext();
    }

    // 处理喷口的生成飞弹逻辑
    UFUNCTION()
    private void HandleMissileSpawnAndToNext()
    {
        if (SpawnData.SpawnNozzleCount >= SpawnData.MaxNozzleNumber)
        {
            return;
        }

        if (SpawnData.CurrentNozzleIndex == -1)
        {
            EndAbility();
            return;
        }
        
        // 处理生成飞弹的逻辑
        HandleSpawnMissileAndToNext(SpawnData.CurrentNozzleIndex);

        // 提前完成了喷口的飞弹生成，无需在处理后续逻辑
        if (SpawnData.bIsEnd)
        {
            return;
        }

        SpawnData.SpawnNozzleCount++;

        // 判断是否已经完成所有喷口的生成逻辑
        if (SpawnData.SpawnNozzleCount >= SpawnData.MaxNozzleNumber)
        {
            return;
        }

        if (!HomingMissileConfg.bNozzleWwitchAfterLaunchCompletion)
        {
            WaitToHandleMissileSpawnAndToNext();
        }   
    }

    void WaitToHandleMissileSpawnAndToNext()
    {
        // 获取下一个喷口使用的下标
        SpawnData.CurrentNozzleIndex = CalNozzleIndex();
        if (SpawnData.CurrentNozzleIndex == -1)
        {
            return;
        }

        System::SetTimerByName(this, n"HandleMissileSpawnAndToNext", HomingMissileConfg.NozzleMissileLaunchInterval, false);
    }

    // 处理生成飞弹的逻辑
    void HandleSpawnMissileAndToNext(int32 NozzleIndex)
    {
        ANeonAICharacter OwnerCharacter = GetNeonAICharacter();

        if (!IsValid(OwnerCharacter))
        {
            return;
        }

        if (!IsValid(NeonProjectileComponent.Get()))
        {
            return;
        }

        if (!HomingMissileConfg.NozzlePylonConfigs.IsValidIndex(NozzleIndex))
        {
            return;
        }

        // 获取当前喷口生成飞弹的数量
        int32 SpawnCount = 0;

        if (SpawnData.MissileSpawnCounts.Contains(NozzleIndex))
        {
            SpawnCount = SpawnData.MissileSpawnCounts[NozzleIndex];
        }

        if (SpawnCount >= HomingMissileConfg.MissileCount)
        {
            return;
        }

        FBoss001HomingMissile_NozzlePylonConfig PylonConfg = HomingMissileConfg.NozzlePylonConfigs[NozzleIndex];

        FVector PylonLocation = OwnerCharacter.Mesh.GetSocketLocation(PylonConfg.ZozzleSocket);
        FRotator PylonRotation = OwnerCharacter.Mesh.GetSocketRotation(PylonConfg.ZozzleSocket);
        
        PylonLocation = PylonLocation + PylonRotation.RotateVector(PylonConfg.RelativeNozzleLocation);
        PylonRotation = PylonConfg.RelativeNozzleRotation.Compose(PylonRotation);


        // 计算随机方向
        FRotator NewPylonRotation = Math::VRandCone(PylonRotation.Vector(),
            Math::DegreesToRadians(HomingMissileConfg.NozzleSpawnRandomDegress_MaxYaw), 
            Math::DegreesToRadians(HomingMissileConfg.NozzleSpawnRandomDegress_MaxPitch)).Rotation();

#if EDITOR
#if EDITORONLY_DATA
        if (HomingMissileConfg.bEnableDebug)
        {
            System::DrawDebugConeInDegrees(
                PylonLocation, 
                PylonRotation.Vector(), 
                500.f,
                HomingMissileConfg.NozzleSpawnRandomDegress_MaxYaw,
                HomingMissileConfg.NozzleSpawnRandomDegress_MaxPitch, 
                30, 
                FLinearColor(1.00, 0.00, 0.00), 
                30.f, 
                5.f);

            FVector LineEnd = PylonLocation + (NewPylonRotation.Vector() * 1000.f);
            System::DrawDebugLine(PylonLocation, LineEnd, FLinearColor(0.00, 1.00, 0.05), 30.f, 5.f);
        }
#endif
#endif

        FProjectileLaunchParams LaunchParam;
        TArray<FProjectileLaunchDiffParams> DiffParams;
        // 初始化生成飞弹数据
        LaunchParam.SpawnTransform.SetLocation(PylonLocation);
        LaunchParam.SpawnTransform.SetRotation(NewPylonRotation);
        LaunchParam.TargetActor = TargetLockActor;
        LaunchParam.LaunchVelocity = 100.f;
        LaunchParam.RegistryId = HomingMissileConfg.MissileRegistryId;

        // 生成飞弹
        NeonProjectileComponent.Get().PredictLaunchProjectilesBatch(LaunchParam, DiffParams);

        // 判断是否已经完成生成够数量的飞弹
        SpawnCount++;

        if (SpawnCount >= HomingMissileConfg.MissileCount)
        {
            NotifyNozzleFinished(NozzleIndex);
            return;
        }

        SpawnData.MissileSpawnCounts.FindOrAdd(NozzleIndex) = SpawnCount;

        FInstancedStruct PassStruct;
        PassStruct.InitializeAs(FBoss001HomingMissile_IndexStruct());
        PassStruct.GetMutable(FBoss001HomingMissile_IndexStruct).Index = NozzleIndex;
        Neon::SetTimerByNameWithStruct(this, n"ToHandleSpawnMissileAndToNext", PassStruct, HomingMissileConfg.MissileLaunchInterval, false);
    }

    UFUNCTION()
    private void ToHandleSpawnMissileAndToNext(FInstancedStruct PassStruct)
    {
        HandleSpawnMissileAndToNext(PassStruct.Get(FBoss001HomingMissile_IndexStruct).Index);
    }
}