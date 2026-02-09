UCLASS()
class AScriptNeonStageMissileBase : ANeonStageMissileBase
{
    // 助推尾焰特效
    UPROPERTY()
    UNiagaraComponent TrailEffect;

    // 反推尾焰
	UPROPERTY()
	UNiagaraComponent LandingEffect;

    // 地面烟雾
	UPROPERTY()
	UNiagaraComponent SmokeEffect;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
    }

    // 重载ReceiveTick()函数, 不会覆写C++ Tick()函数
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        // 客户端表现逻辑
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            switch (GetCurrentStage())
            {
            case ENeonMissileStage::Descend:
                break;
            case ENeonMissileStage::ToComplete:
                ScriptToCompleteStageTick(DeltaTime);
                break;
            case ENeonMissileStage::Recycle:
                ScriptRecycleStageTick(DeltaTime);
                break;
            default:
                break;
            }
        }
    }

    // 异步加载特效资产
    UFUNCTION()
    void LoadAysncEffectAsset(TSoftObjectPtr<UNiagaraSystem> Effect)
    {
        if (!(Effect.IsNull()))
        {
            if (Effect.IsPending())
            {
                Effect.LoadAsync(FOnSoftObjectLoaded());
            }
        }
    }

    // 异步加载音频资产
    UFUNCTION()
    void LoadAysncSoundAsset(TSoftObjectPtr<UAkAudioEvent> AkEvent)
    {
        if (!(AkEvent.IsNull()))
        {
            if (AkEvent.IsPending())
            {
                AkEvent.LoadAsync(FOnSoftObjectLoaded());
            }
        }
    }

    // 异步加载动画资产
    UFUNCTION()
    void LoadAysncAnimAsset(TSoftObjectPtr<UAnimMontage> Anim)
    {
        if (!(Anim.IsNull()))
        {
            if (Anim.IsPending())
            {
                Anim.LoadAsync(FOnSoftObjectLoaded());
            }
        }
    }
    // 异步加载动画Seq资产
    UFUNCTION()
    void LoadAysncAnimSeqAsset(TSoftObjectPtr<UAnimationAsset> AnimSeq)
    {
        if (!(AnimSeq.IsNull()))
        {
            if (AnimSeq.IsPending())
            {
                AnimSeq.LoadAsync(FOnSoftObjectLoaded());
            }
        }
    }

    // 播放特定音频事件
    UFUNCTION()
    void PlayAKSoundForActor(TObjectPtr<UAkAudioEvent> AudioEvent, AActor ObjectPtr)
	{
        AkGameplay::PostEvent(AudioEvent, ObjectPtr, 0, FOnAkPostEventCallback());
	}

    // 发射阶段
    UFUNCTION(BlueprintOverride)
    void ScriptSetLaunchStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            // 挂载拖尾特效
            if (IsValid(MissileConfig.TrailNiagara.Get()))
            {
                TrailEffect = Niagara::SpawnSystemAttached(
                                                            MissileConfig.TrailNiagara.Get(), 
                                                            SkeleMeshComponent, 
                                                            FName("Top"), 
                                                            FVector::ZeroVector, 
                                                            FRotator::ZeroRotator, 
                                                            EAttachLocation::SnapToTarget, 
                                                            true);
            }
            
            // 播放发射音效
            if (IsValid(MissileConfig.LaunchAudio.Get()))
            {
                PlayAKSoundForActor(MissileConfig.LaunchAudio.Get(), this);
            }
        }
    }

    // 转向阶段
    UFUNCTION(BlueprintOverride)
    void ScriptSetDiveStage(FVector InPreLocation)
    {
        // 刷新特效
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
        }
    }
    
    // 降落阶段
    UFUNCTION(BlueprintOverride)
    void ScriptSetDescendStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
        }
    }

    // 反推阶段
    UFUNCTION(BlueprintOverride)
    void ScriptSetToCompleteStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            if (MissileConfig.MissileType == EEmitPayload::HellFire)
            {
                // 关闭助推尾焰
                DeactiveEffect(TrailEffect);

                // 停止该导弹所有音效
                AkGameplay::StopActor(this);
            }
        }
    }

    // 完成阶段
    UFUNCTION(BlueprintOverride)
    void ScriptSetCompleteStage()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            // 关闭特效
            DeactiveEffect(LandingEffect, true);
            DeactiveEffect(SmokeEffect);
        }

    }

    // 反推阶段Tick函数
    void ScriptToCompleteStageTick(float DeltaTime)
    {
        // 飞越目标时校正
        if (IsPassedTarget(PrevLocation, HomingPoint, GetActorLocation()))
        {
            StopMissileEngine();
        }
    }

    // 回收阶段Tick函数
    void ScriptRecycleStageTick(float DeltaTime)
    {
    }

    // 关闭指定特效
    void DeactiveEffect(UNiagaraComponent& InEffect, bool bSetInvisible=false)
    {
        if (IsValid(InEffect))
        {
            // 终止特效
            InEffect.Deactivate();

            // 设置特效为隐藏
            if (bSetInvisible)
            {
                InEffect.SetVisibility(false);
            }

            // 释放指针
            InEffect = nullptr;
        }
    }
}