UCLASS()
class ANeonScriptAutoHomingMissile : AScriptNeonStageMissileBase
{
    // 无人机特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Drones")
    TSoftObjectPtr<UNiagaraSystem> DronesNiagara;

    // 无人机展开动画
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Drones")
    TSoftObjectPtr<UAnimMontage> OpenAndLoopAnim;
    
    // 无人机关闭动画
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Drones")
    TSoftObjectPtr<UAnimMontage> CloseAnim;

	UPROPERTY()
	UNiagaraComponent DronesEffect;

    // 导弹接近地面标记
    bool bNearToLanded = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        // 仅在客户端加载特效资产
        if (Neon::IsClientOrStandalone(GetWorld()) && IsValid(MissileConfig))
        {
            LoadAsyncAsset();
        }
    }

    // 加载软引用资产
    UFUNCTION()
    void LoadAsyncAsset()
    {
        // 特效
        LoadAysncEffectAsset(MissileConfig.TrailNiagara);
        LoadAysncEffectAsset(MissileConfig.SmokeNiagara);
        LoadAysncEffectAsset(DronesNiagara);

        // 音效
        LoadAysncSoundAsset(MissileConfig.LaunchAudio);
        LoadAysncSoundAsset(MissileConfig.ToDiveAudio);
        LoadAysncSoundAsset(MissileConfig.LandingAudio);
        LoadAysncSoundAsset(MissileConfig.LandedAudio);
        LoadAysncSoundAsset(MissileConfig.RecycleAudio);

        // 动画
        LoadAysncAnimAsset(OpenAndLoopAnim);
        LoadAysncAnimAsset(CloseAnim);
    }

    // 在子类Tick中执行特殊业务逻辑, 无需通过if-else判断
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        Super::Tick(DeltaTime);

        // 设置缓降
        if (CurrentStage==ENeonMissileStage::Descend || CurrentStage==ENeonMissileStage::ToComplete)
        {
            ProjectileMovement.MaxSpeed = MissileConfig.DescendSpeed*GetRatioFromCurve(MissileConfig.DescendSpeedCurve, StageProgress);    
        }

        // 设置SkeleMesh朝向
        if (CurrentStage <= ENeonMissileStage::ToComplete)
        {
            SetSkeleMeshFaceToVelocity(EAxis::Z); 
        } 
    }

    // 反推阶段Tick函数
    void ScriptToCompleteStageTick(float DeltaTime) override
    {
        // Call Super Function
        Super::ScriptToCompleteStageTick(DeltaTime);

        if (!bNearToLanded && StageProgress>=MissileConfig.LandedThreshold)
        {
            // 停止该导弹所有音效
            AkGameplay::StopActor(this);

            // 播放落地碰撞音效
            if (IsValid(MissileConfig.LandedAudio.Get()))
            {
                PlayAKSoundForActor(MissileConfig.LandedAudio.Get(), this);
            }
            
            bNearToLanded = true;
        }
    }

    // 回收阶段
    void ScriptRecycleStageTick(float DeltaTime) override
    {
        // Call Super Function
        Super::ScriptRecycleStageTick(DeltaTime);
    }

    // 转向阶段
    UFUNCTION(BlueprintOverride, Meta=(NoSuperCall))
    void ScriptSetDiveStage(FVector InPreLocation)
    {
        // 刷新特效
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            // 播放变轨音效
            if (IsValid(MissileConfig.ToDiveAudio.Get()))
            {
                PlayAKSoundForActor(MissileConfig.ToDiveAudio.Get(), this);
            }
        }
    }
    
    // 降落阶段
    UFUNCTION(BlueprintOverride, Meta=(NoSuperCall))
    void ScriptSetDescendStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            // 关闭助推尾焰
            DeactiveEffect(TrailEffect);

            // 启动反推效果
            if (IsValid(MissileConfig.LandingNiagara.Get()))
            {
                LandingEffect = Niagara::SpawnSystemAttached(
                                        MissileConfig.LandingNiagara.Get(), 
                                        SkeleMeshComponent, 
                                        FName("Trail"), 
                                        FVector::ZeroVector, 
                                        FRotator(-90.0f, 0.0f, 0.0f), 
                                        EAttachLocation::KeepRelativeOffset, 
                                        true);
            }

            // 播放反推音效
            if (IsValid(MissileConfig.LandingAudio.Get()))
            {
                PlayAKSoundForActor(MissileConfig.LandingAudio.Get(), this);
            }
        }
    }

    // 反推阶段
    UFUNCTION(BlueprintOverride, Meta=(NoSuperCall))
    void ScriptSetToCompleteStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            // 播放烟地面雾效果
            if (IsValid(MissileConfig.SmokeNiagara.Get()))
            {
                SmokeEffect = Niagara::SpawnSystemAtLocation(MissileConfig.SmokeNiagara.Get(), HomingPoint);
            }
        }
    }

    // 完成阶段
    UFUNCTION(BlueprintOverride, Meta=(NoSuperCall))
    void ScriptSetCompleteStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            // 关闭特效
            DeactiveEffect(LandingEffect, true);
            DeactiveEffect(SmokeEffect);

            if (IsValid(SkeleMeshComponent))
            {
                // 播放动画
                if (IsValid(OpenAndLoopAnim.Get()))
                {
                    SkeleMeshComponent.PlayAnimation(OpenAndLoopAnim.Get(), false);
                }

                // 挂载无人机特效
                if (IsValid(DronesNiagara.Get()))
                {
                    // DronesEffect = Niagara::SpawnSystemAttached(DronesNiagara.Get(), 
                    //                                 SkeleMeshComponent, 
                    //                                 n"ScanSocket", 
                    //                                 FVector::ZeroVector, 
                    //                                 FRotator(-90.0f,0.0f, 0.0f), 
                    //                                 EAttachLocation::KeepRelativeOffset, 
                    //                                 true);
                    FVector SocketLocation = SkeleMeshComponent.GetSocketLocation(n"ScanSocket");
                    DronesEffect = Niagara::SpawnSystemAtLocation(DronesNiagara.Get(), SocketLocation);
                }
            }

        }
    }

    // 回收阶段
    UFUNCTION(BlueprintOverride, Meta=(NoSuperCall))
    void ScriptSetRecycleStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            if (IsValid(SkeleMeshComponent) && IsValid(CloseAnim.Get()))
            {
                SkeleMeshComponent.PlayAnimation(CloseAnim.Get(), false);
            }

            // 销毁特效
            if (IsValid(DronesEffect))
            {
                DronesEffect.SetVisibility(false);
                DronesEffect.DestroyComponent();
            }
        }
    }

    // 覆盖C++的实现
    UFUNCTION(BlueprintOverride)
    FVector CalculateLaunchVelocity()
    {
        FVector LaunchVelocity = FVector::ZeroVector;

        // 1. 获取当前Actor【已经正确设置好】的旋转
        const FRotator CurrentRotation = GetActorRotation();

        // 2. 获取Actor的逻辑前方（+X轴）的方向
        const FVector LogicalForward = CurrentRotation.Vector();

        // 3. *** 关键修正！***
        // 因为我们的模型头部是-X轴，所以真正的“视觉前方”是逻辑前方的反方向。
        const FVector LaunchDirection = -LogicalForward;

        // 4. 用这个【正确】的方向向量和期望的速度大小，来构建最终的速度
        LaunchVelocity = LaunchDirection * MissileConfig.LaunchdSpeed;
        
        return LaunchVelocity;
    }
}