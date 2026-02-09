//终点固定的激光
UCLASS(meta = (DisplayName = "终点固定的激光"))
class AScriptNeonAISkill_LaserShoot_AS : AActor
{

    default bReplicates = true;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光特效资源")
    TSoftObjectPtr<UNiagaraSystem> Laser;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光特效大小")
    FVector LaserScale = FVector::OneVector;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光飞行速度")
    float FlySpeed = 6000.0f;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光最大生命周期")
    float LaserLifeSpan = 3.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Config", DisplayName = "激光伤害配置")
	FNeonUnifiedDamageConfig LaserDamageConfig;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光射线检查目标碰撞类型")
    ETraceTypeQuery TraceType;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光命中地面特效")
    TSoftObjectPtr<UNiagaraSystem> LaserHitGround;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光命中目标点的爆炸特效")
    TSoftObjectPtr<UNiagaraSystem> LaserHit;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光爆炸音效")
    TSoftObjectPtr<UAkAudioEvent> ExplodeSound;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光爆炸范围")
    float ExplodeRadius = 300.0f;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "激光拖尾时长")
    float TailTime = 2.0f;

    UPROPERTY(BlueprintReadWrite,Category = "Config", DisplayName = "射线检测Debug类型")
    EDrawDebugTrace DebugTraceType = EDrawDebugTrace::None;

    //激光恒定的终点
    UPROPERTY(Replicated)
    FVector FocusPoint;

    //激光特效
    UPROPERTY()
    UNiagaraComponent LaserComponent = nullptr;

    //激光命中地面的特效
    UPROPERTY()
    UNiagaraComponent HitGroundComponent = nullptr;

    UPROPERTY()
    const AActor TargetActor = nullptr;

    //记录激光时间
    float CurLaserTime = .0f;

    //服务器已经命中目标
    bool bIsServerHit = false;

    //客户端已经命中目标
    bool bIsClientHit = false;

    float LifeSpan = .0f;

    AScriptNeonAISkill_LaserShoot_AS()
    {
        
    }

    void InitData(AActor Owner, const AActor AimActor, FVector FocusLocation)
    {
        SetOwner(Owner);
        TargetActor = AimActor;
        FocusPoint = FocusLocation;
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            UNiagaraSystem Temp = Cast<UNiagaraSystem>(Laser.ToSoftObjectPath().TryLoad());
            if (IsValid(Temp))
            {
                LaserComponent = Niagara::SpawnSystemAttached(Temp, GetRootComponent(), FName("Root"), FVector(), FRotator(), EAttachLocation::SnapToTarget, false);
                if (!IsValid(LaserComponent))
                {
                    DestroyActor();
                    return;
                }
                LaserComponent.SetWorldScale3D(LaserScale);
            }
        }

        if (Neon::IsDedicatedServerOrStandalone(GetWorld()))
        {
            SetLifeSpan(LaserLifeSpan);
        }
    }   

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        //计算激光的EndPoint
        if (Neon::IsDedicatedServerOrStandalone(GetWorld()))
        {
            //服务器上控制 筛选框范围目标 施加效果
            if (!IsValid(GetOwner()))
            {
                return;
            }

            UpdateServerTrace(DeltaSeconds);
        }
        
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
           UpdateClientTrace(DeltaSeconds);
        }

    }

    void UpdateServerTrace(float DeltaSeconds)
    {
        //更新服务器激光检测目标
        if (bIsServerHit)
        {
            return;
        }

        FVector Dir = FocusPoint - GetActorLocation();

        CurLaserTime += DeltaSeconds;
        float CurLength = CurLaserTime * FlySpeed;
        bIsServerHit = CurLength * CurLength >= Dir.SizeSquared();

        if (bIsServerHit)
        {
            //爆炸范围
            TArray<AActor> IgnoreTargets;
            TArray<FHitResult> HitResults;
            System::SphereTraceMulti(FocusPoint, FocusPoint, ExplodeRadius, TraceType, false, IgnoreTargets, DebugTraceType, HitResults, true);

            TSet<AActor> HitTargets;
            for (FHitResult Ele : HitResults)
            {
                HitTargets.Add(Ele.GetActor());
            }

            for (AActor HitTarget : HitTargets)
            {
                //命中了玩家 附加伤害
                FNeonDamageContext DamageContext;
                DamageContext.Damage = LaserDamageConfig.Damage;
	            DamageContext.DamageTypeTag = LaserDamageConfig.DamageTypeTag;
	            DamageContext.Instigator = GetOwner();
	            DamageContext.DamageCauser = GetOwner();
	            DamageContext.CommonDamageInfo = LaserDamageConfig.CommonDamageInfo;
                UNeonHitCommon::ApplyDamage(HitTarget, DamageContext);
            }

            //留点弱网延迟时间给Client播放完表现
            if (TailTime > .0f)
            {
                SetLifeSpan(TailTime);
            }
            else
            {
                SetLifeSpan(2.0f);
            }
        }
    }

    void UpdateClientTrace(float DeltaSeconds)
    {
        //更新客户端激光表现
        if (bIsClientHit)
        {
            //客户端渐变消失
            LifeSpan += DeltaSeconds;
            LifeSpan = Math::Min(LifeSpan, TailTime);
            LaserComponent.SetVariableFloat(FName("Width"), 1.0f - LifeSpan / TailTime);
            LaserComponent.SetVariableVec3(FName("LaserHitPosition"), FocusPoint);  
            return;
        }

        FVector Dir = FocusPoint - GetActorLocation();

        CurLaserTime += DeltaSeconds;
        float CurLength = CurLaserTime * FlySpeed;
        bIsClientHit = CurLength * CurLength >= Dir.SizeSquared();

        if (bIsClientHit)
        {
            //命中位置生成特效
            UNiagaraSystem Temp = Cast<UNiagaraSystem>(LaserHit.ToSoftObjectPath().TryLoad());
            if (IsValid(Temp))
            {
                Niagara::SpawnSystemAtLocation(Temp, FocusPoint);
            }

            //命中目标爆炸音效
            UAkAudioEvent Sound = Cast<UAkAudioEvent>(ExplodeSound.ToSoftObjectPath().TryLoad());
            if (IsValid(Sound))
            {
                AkGameplay::PostEventAtLocation(Sound, FocusPoint, FRotator::ZeroRotator);
            }

            //命中位置生成特效
            if(!IsValid(HitGroundComponent))
            {
                Temp = Cast<UNiagaraSystem>(LaserHitGround.ToSoftObjectPath().TryLoad());
                if (IsValid(Temp))
                {
                    HitGroundComponent = Niagara::SpawnSystemAtLocation(Temp, FocusPoint, FRotator(), FVector::OneVector, false);
                }
            }
            
            LifeSpan = .0f;
            LaserComponent.SetVariableVec3(FName("LaserHitPosition"), FocusPoint);
        }
        else
        {
            FVector EndPoint = GetActorLocation() + Dir.GetSafeNormal() * CurLength;
            LaserComponent.SetVariableVec3(FName("LaserHitPosition"), EndPoint);
        }

    }


    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        if (IsValid(LaserComponent))
        {
            LaserComponent.DestroyComponent();
        }

        if (IsValid(HitGroundComponent))
        {
            HitGroundComponent.DestroyComponent();
        }
    }

};