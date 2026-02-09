UCLASS()
class ANeonScriptElecMissile : AScriptNeonStageMissileBase
{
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

        // 音效
        LoadAysncSoundAsset(MissileConfig.LaunchAudio);
        LoadAysncSoundAsset(MissileConfig.ToDiveAudio);
        LoadAysncSoundAsset(MissileConfig.LandingAudio);
        LoadAysncSoundAsset(MissileConfig.LandedAudio);
        LoadAysncSoundAsset(MissileConfig.RecycleAudio);

        // 动画
        LoadAysncAnimSeqAsset(MissileConfig.MissileOpenAnimSeq);
        LoadAysncAnimSeqAsset(MissileConfig.MissileCloseAnimSeq);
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
        if (CurrentStage<=ENeonMissileStage::ToComplete)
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
            //落地强制对齐到 HomingPoint
            SetActorLocation(HomingPoint);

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

    // 回收阶段Tick函数
    void ScriptRecycleStageTick(float DeltaTime) override
    {
        // Call Super Function
        Super::ScriptRecycleStageTick(DeltaTime);

        if (StageProgress >= 1.0f)
        {
            OnMissileRecycle();
        }

        // 计算当前距离地面的高度
        float Dist = GetActorLocation().Distance(PrevLocation);
        if (Dist >= MissileConfig.DistanceToTarget)
        {
            if (IsValid(SmokeEffect) && SmokeEffect.IsActive())
            {
                // 关闭地面烟雾效果
                DeactiveEffect(SmokeEffect);
            }
        }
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
            //落地强制对齐到 HomingPoint
            SetActorLocation(HomingPoint);
            // 关闭特效
            DeactiveEffect(LandingEffect, true);
            DeactiveEffect(SmokeEffect);
            PlayMissileAnimSeq(MissileConfig.MissileOpenAnimSeq.Get());
        }
    }

    // 回收阶段
    UFUNCTION(BlueprintOverride, Meta=(NoSuperCall))
    void ScriptSetRecycleStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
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

            // 播放烟地面雾效果
            if (IsValid(MissileConfig.SmokeNiagara.Get()))
            {
                SmokeEffect = Niagara::SpawnSystemAtLocation(MissileConfig.SmokeNiagara.Get(), PrevLocation);
            }

            // 播放回收音效
            if (IsValid(MissileConfig.RecycleAudio.Get()))
            {
                PlayAKSoundForActor(MissileConfig.RecycleAudio.Get(), this);
            }
        }
    }

    UFUNCTION()
    void PlayMissileAnimSeq(UAnimationAsset AnimSeq)
    {
        if (IsValid(AnimSeq) && IsValid(SkeleMeshComponent))
        {
            SkeleMeshComponent.PlayAnimation(AnimSeq, false);
        }
    }

}