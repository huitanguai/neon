//  *   1. 批次调度：
//  *      - 自动管理批次索引、总批数、每批发射数量的计算
//  *      - 支持“余数”分配（前几批可多发 1 个，确保总数准确）
//  *
//  *   2. 发射驱动：
//  *      - 使用 `System::SetTimerByName` 定时调用，每间隔一次发射一个批次
//  *      - 在发射前可动态更新投射物的目标位置（寻的目标可随时移动）
//  *
//  *   3. 扩展接口：
//  *      - `OnBeforeBatchFire(int32 BatchIndex)` ：每批发射前触发（可用于播放相机震动、FX、SFX 等）
//  *      - `OnAllBatchesFinished()` ：所有批次结束时触发
//  *      - `DistributeProjectiles` ：可重写的投射物分配策略
//  * 
//  *   4. 射完会自己结束
class UGameplayAbility_MultiBatchProjectile : UGameplayAbility_Range_AS
{
    // ==== 配置, 暂时木有用到 ====
    // UPROPERTY(EditDefaultsOnly, Category=Config)
    // int32 LaunchNum;

    // UPROPERTY(EditDefaultsOnly, Category=Config)
    // int32 LaunchInterval;

    // UPROPERTY(EditDefaultsOnly, Category=Config)
    // TSubclassOf<UCameraShakeBase> CameraShakeClass;


    // ==== 批次调度的内部状态 ====
    private FProjectileLaunchParams BatchSharedParams;
    private TArray<FProjectileLaunchDiffParams> BatchDiffParams;

    private int32 Batch_CurrentIndex = 0;           // 当前批次下标
    private int32 Batch_TotalBatches = 0;           // 总批次数
    private float Batch_Interval = 0.f;             // 批次间隔时间
    private int32 Batch_BasePerBatch = 0;           // 每批基础发数
    private int32 Batch_ExtraCount = 0;             // 前ExtraCount批要多发1个
    private TArray<FName> Batch_LaunchSockets;   // 发射时的槽位，如果有多槽位，那么需要重构

    private FTimerHandle BatchTimerHandle;

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        
    }

    /**
     * Starts the multi-batch projectile launch process.
     * @param SharedParams - Shared launch parameters for all projectiles.
     * @param DiffParams - Array of per-projectile differential parameters.
     * @param NumBatches - Number of batches to fire.
     * @param BatchInterval - Interval time between batches.
     * @param LaunchSocket - Optional socket name for projectile launch location.
     * Side effects: Initializes batch state, schedules batch firing timer.
     */
    void StartMultiBatchLaunch(const FProjectileLaunchParams& SharedParams, const TArray<FProjectileLaunchDiffParams>& DiffParams, int32 NumBatches, float BatchInterval, const TArray<FName>& LaunchSockets = TArray<FName>())
    {
        auto ProjectileComponent = GetProjectileComponent();
        if (!IsValid(ProjectileComponent) || NumBatches <= 0 || DiffParams.Num() == 0)
            return;

        BatchSharedParams     = SharedParams;
        BatchDiffParams       = DiffParams;
        Batch_TotalBatches    = NumBatches;
        Batch_Interval        = BatchInterval;
        Batch_BasePerBatch    = Math::IntegerDivisionTrunc(DiffParams.Num(), NumBatches);
        Batch_ExtraCount      = DiffParams.Num() % NumBatches;
        Batch_CurrentIndex    = 0;
        Batch_LaunchSockets   = LaunchSockets;

        FireProjectileBatch_Internal();
        if (Batch_CurrentIndex < Batch_TotalBatches)
        {
            BatchTimerHandle = System::SetTimerByName(this, n"FireProjectileBatch_Internal", BatchInterval, true);
        }
    }

    // 以后需要在服务器验证发射，本地预测。目前是本地发射，服务器同步特效
    void ServerStartSimulation(const FProjectileLaunchParams& SharedParams, const TArray<FProjectileLaunchDiffParams>& DiffParams, int32 NumBatches, float BatchInterval, const TArray<FName>& LaunchSockets = TArray<FName>())
    {
        auto ProjectileComponent = GetProjectileComponent();
        if (!IsValid(ProjectileComponent) || NumBatches <= 0 || DiffParams.Num() == 0)
            return;

        BatchSharedParams     = SharedParams;
        BatchDiffParams       = DiffParams;
        Batch_TotalBatches    = NumBatches;
        Batch_Interval        = BatchInterval;
        Batch_BasePerBatch    = Math::IntegerDivisionTrunc(DiffParams.Num(), NumBatches);
        Batch_ExtraCount      = DiffParams.Num() % NumBatches;
        Batch_CurrentIndex    = 0;
        Batch_LaunchSockets   = LaunchSockets;

        // ServerHandleSimulation();
        if (Batch_CurrentIndex < Batch_TotalBatches)
        {
            BatchTimerHandle = System::SetTimerByName(this, n"ServerHandleSimulation", BatchInterval, true);
        }
    }

    /**
    * Hook called before firing a batch.
    * This can be used to play camera shakes, spawn muzzle flash FX, play sounds, etc.
    * BoneNames Could be socket names as well.
    */
    void OnBeforeBatchFire(TArray<FName> BoneNames) {}

    /**
    * Hook called after all batches have been fired.
    * This can be used for clean-up logic, resetting variables, or triggering end-of-ability effects.
    */
    void OnAllBatchesFinished() {}

    /**
    * 可以重写
    * 将总的投射物数量分配给目标数组。
    * 默认策略：
    *   - 尽量均匀分配
    *   - 余数优先分配给前几个目标
    *
    * @param Targets         目标数组
    * @param TotalProjectiles 总投射物数量
    * @param OutDiffParams    输出的差异化发射参数数组
    */
    void DistributeProjectiles(const TArray<AActor>& Targets, int32 TotalProjectiles, TArray<FProjectileLaunchDiffParams>& OutDiffParams) 
    {
        OutDiffParams.Reset();

        // 0发 或 没有目标
        if (TotalProjectiles <= 0)
        {
            return;
        }

        if (Targets.Num() == 0)
        {
            // 没有目标 => 每发生成一个空的 DiffParam
            OutDiffParams.SetNum(TotalProjectiles);
            return;
        }

        // 均匀分配
        int32 BasePerTarget = Math::IntegerDivisionTrunc(TotalProjectiles, Targets.Num());
        int32 ExtraCount    = TotalProjectiles % Targets.Num();

        for (int32 TargetIdx = 0; TargetIdx < Targets.Num(); ++TargetIdx)
        {
            int32 ProjectilesForThisTarget = BasePerTarget + (TargetIdx < ExtraCount ? 1 : 0);

            for (int i = 0; i < ProjectilesForThisTarget; ++i)
            {
                FProjectileLaunchDiffParams Param;
                Param.TargetActor = Targets[TargetIdx];
                OutDiffParams.Add(Param);
            }
        }
    }

    UFUNCTION()
    private void FireProjectileBatch_Internal()
    {
        // 当前批多少发
        int32 BulletsThisBatch = Batch_BasePerBatch + (Batch_CurrentIndex < Batch_ExtraCount ? 1 : 0);

        // 找到当前批对应的 DiffParams 下标范围
        int32 StartIndex = 0;
        for (int i = 0; i < Batch_CurrentIndex; ++i)
            StartIndex += Batch_BasePerBatch + (i < Batch_ExtraCount ? 1 : 0);
        
        int32 EndIndex = StartIndex + BulletsThisBatch;

        TArray<FName> ThisBatchSocketNames;

        // 更新目标位置（如果有目标）
        TArray<FProjectileLaunchDiffParams> ThisBatch;
        for (int32 i = StartIndex; i < EndIndex; i++)
        {

            auto& Param = BatchDiffParams[i];
            if (IsValid(Param.TargetActor))
            {
                Param.HomingLocation = Param.TargetActor.GetActorLocation();
            }
            FName LaunchSocketName = NAME_None;
            // 先安全取 SocketName
            if (Batch_LaunchSockets.Num() > 0)
            {
                LaunchSocketName = Batch_LaunchSockets[i % Batch_LaunchSockets.Num()];
                ThisBatchSocketNames.Add(LaunchSocketName);
            }
            Param.SpawnTransform = CalculateSpawnTransform(LaunchSocketName);
            ThisBatch.Add(Param);
        }

        OnBeforeBatchFire(ThisBatchSocketNames);

        // 发射
        LaunchProjectilesBatch(BatchSharedParams, ThisBatch);

        Batch_CurrentIndex++;

        if (Batch_CurrentIndex >= Batch_TotalBatches)
        {
            System::ClearAndInvalidateTimerHandle(BatchTimerHandle);
            OnAllBatchesFinished();
            EndAbility();
            return;
        }
    }

    void ServerHandleSimulation()
    {
        // 当前批多少发
        int32 BulletsThisBatch = Batch_BasePerBatch + (Batch_CurrentIndex < Batch_ExtraCount ? 1 : 0);

        // 找到当前批对应的 DiffParams 下标范围
        int32 StartIndex = 0;
        for (int i = 0; i < Batch_CurrentIndex; ++i)
            StartIndex += Batch_BasePerBatch + (i < Batch_ExtraCount ? 1 : 0);
        
        int32 EndIndex = StartIndex + BulletsThisBatch;

        TArray<FName> ThisBatchSocketNames;
        for (int32 i = StartIndex; i < EndIndex; i++)
        {
            FName LaunchSocketName = NAME_None;
            // 先安全取 SocketName
            if (Batch_LaunchSockets.Num() > 0)
            {
                LaunchSocketName = Batch_LaunchSockets[i % Batch_LaunchSockets.Num()];
                ThisBatchSocketNames.Add(LaunchSocketName);
            }
        }

        OnBeforeBatchFire(ThisBatchSocketNames);

        Batch_CurrentIndex++;

        if (Batch_CurrentIndex >= Batch_TotalBatches)
        {
            System::ClearAndInvalidateTimerHandle(BatchTimerHandle);
            OnAllBatchesFinished();
            return;
        }
        // 客户端处理结束
    }

    /**
     * Calculates the spawn transform for a projectile batch.
     *
     * Uses the configured socket on the character mesh if valid; otherwise falls back
     * to the avatar actor location offset forward, Rotation is aligned to the avatar's forward vector.
     */
    FTransform CalculateSpawnTransform(FName InSocketName) const
    {
        FTransform SpawnTransform;
        AActor Avatar = GetAvatarActorFromActorInfo();
        auto Character = Cast<ANeonCharacterBase>(Avatar);

        if (IsValid(Character) && InSocketName != NAME_None && Character.Mesh.DoesSocketExist(InSocketName))
        {
            SpawnTransform = Character.Mesh.GetSocketTransform(InSocketName);

            // FVector SocketLocation = SpawnTransform.GetLocation();
            // FVector SocketRotation = SpawnTransform.GetRotation().Vector();
            // if (SocketRotation.Z < -0.2f)
            // {
            //     Print("Pitch < -0.1f, it is: " + SocketRotation.Z);
            //     FRotator Rot = SocketRotation.Rotation();
            //     Rot.Pitch = 0.f;
            //     SpawnTransform.SetRotation(Rot.Quaternion());
            // }
            // System::DrawDebugSphere(SocketLocation, 5.f, 10, Duration = 2.f, Thickness = 0.2f);
        }
        else
        {
            FVector Origin;
            FVector BoxExtent;
            Character.GetActorBounds(true, Origin, BoxExtent);
            SpawnTransform.SetLocation(Origin + Avatar.GetActorForwardVector() * 150.f);
            FRotator SpawnRot = Avatar.GetActorForwardVector().Rotation();
            // if (SpawnRot.Pitch < 0.f)
            // {
            //     SpawnRot.Pitch = 0.f;
            // }
            SpawnTransform.SetRotation(SpawnRot.Quaternion());
        }

        return SpawnTransform;
    }
}

