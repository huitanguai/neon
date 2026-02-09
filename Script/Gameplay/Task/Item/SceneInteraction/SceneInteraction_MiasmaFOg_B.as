
class ASceneInteraction_MiasmaFog_B : ANeonDamageableActorBase
{
    UPROPERTY(DefaultComponent,RootComponent)
    USceneComponent SceneRoot;

    UPROPERTY(DefaultComponent,BlueprintReadOnly)
    UBoxComponent BoxCollision;

    UPROPERTY(DefaultComponent, Attach = SceneRoot)
    UBoxComponent FogCollision;

    UPROPERTY(DefaultComponent,BlueprintReadOnly)
    UMiasmaPoisonFogComponent MiasmaPoisonFog;

    UPROPERTY(BlueprintReadWrite)
    UNiagaraComponent FogEffect;

    UPROPERTY(BlueprintReadWrite,EditAnywhere,Category="Config|Health")
    FNeonUnifiedDamageConfig CommonDamageConfig;

    UPROPERTY(BlueprintReadWrite,EditAnywhere,Category="Config|Health")
    FDamageCauserExtendInfo DamageCauserExtendInfo;

    UPROPERTY(BlueprintReadWrite,EditAnywhere,Category="Config|BoxOverlap")
    FVector BoxExtent = FVector(400.f,400.f,400.f);

    UPROPERTY(EditAnywhere,Replicated,Category="Config|NiagaraEffect")
    float LifeTime = 10.0f;//10.f

    UPROPERTY(EditAnywhere,Replicated,Category="Config|NiagaraEffect")
    float Scale = 1.0f;//1.0f
    
    UPROPERTY(EditAnywhere,Replicated,Category="Config|NiagaraEffect")
    float Translucency = 0.5f;//0.5f   

    UPROPERTY(BlueprintReadWrite)
    UStaticMeshComponent SM_Interactive_Grass_Root;
    
    UPROPERTY(BlueprintReadWrite)
    UStaticMeshComponent SM_Interactive_Grass_A;
    
    UPROPERTY(BlueprintReadWrite)
    UStaticMeshComponent SM_Interactive_Grass_B;
    
    UPROPERTY(BlueprintReadWrite)
    UStaticMeshComponent SM_Interactive_Grass_C;

    UPROPERTY(EditAnywhere)
    bool bHasOverlap = false;

    UPROPERTY(BlueprintReadWrite,EditAnywhere,Category="Config|Network")
    float ConfigNetUpdateFrequency;// 配置为5.0f 默认通常是10.0f
    
    UPROPERTY(BlueprintReadWrite,EditAnywhere,Category="Config|Network")
    float ConfigMinNetUpdateFrequency;// = 2.0f;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Config|Perf")
    float FogUpdateInterval = 0.1f;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Config|Perf")
    float FogUpdateInterval_DedicatedServer = 0.2f;

    private float CurrentFogUpdateInterval = 0.1f;
    private FTimerHandle FogUpdateTimerHandle;
    private TArray<APawn> ServerOverlappingPawns;
    private bool bForceNextFogTick = false;

    private FVector GetScaledBoxExtent() const
    {
        float EffectiveScale = Scale;
        if (EffectiveScale <= 0.0f)
        {
            EffectiveScale = 0.01f;
        }
        return FVector(BoxExtent.X * EffectiveScale, BoxExtent.Y * EffectiveScale, BoxExtent.Z * EffectiveScale);
    }

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
        SetActorTickEnabled(false);
        SetBPVariable();

        BoxCollision.OnComponentBeginOverlap.AddUFunction(this,n"TriggeredOnBeginOverlap");
        SetupFogCollision();
        
        // 设置网络更新频率
        SetNetUpdateFrequency(ConfigNetUpdateFrequency);
        SetMinNetUpdateFrequency(ConfigMinNetUpdateFrequency);
        SetNetDormancy(ENetDormancy::DORM_DormantAll);
	}

    UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
        SetActorTickEnabled(false);
	}

    UFUNCTION(BlueprintEvent)
	void SetBPVariable()
	{

	}

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        StopFogUpdateTimer();
        ServerOverlappingPawns.Empty();
        System::ClearTimer(this, f"CloseTimer");
    }

    UFUNCTION()
    void SetupFogCollision()
    {
        if (!IsValid(FogCollision))
        {
            return;
        }

        FogCollision.SetGenerateOverlapEvents(true);
        FogCollision.SetCollisionProfileName(n"OverlapAllDynamic");
        FogCollision.OnComponentBeginOverlap.AddUFunction(this, n"OnFogBeginOverlap");
        FogCollision.OnComponentEndOverlap.AddUFunction(this, n"OnFogEndOverlap");
        FogCollision.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        FogCollision.SetBoxExtent(GetScaledBoxExtent(), true);
    }

    UFUNCTION()
    void TriggeredOnBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComponent, int OtherBodyIndex, bool bFromSweep, const FHitResult&in Hit)
    {
        if (!IsValid(Cast<APawn>(OtherActor)))
        {
            return;
        }
        TriggerExplosion();
    }
    
    UFUNCTION()
    void TriggerExplosion()
    {
        if(HasAuthority())
        {
            if(bHasOverlap == false)
            {
                bHasOverlap = true;
                System::SetTimerByName(this, n"CloseTimer", LifeTime, false);
                SetNetDormancy(ENetDormancy::DORM_Awake);
                FlushNetDormancy();

                if (IsValid(BoxCollision))
                {
                    BoxCollision.SetCollisionEnabled(ECollisionEnabled::NoCollision);
                }

                if (IsValid(FogCollision))
                {
                    FogCollision.SetBoxExtent(GetScaledBoxExtent(), true);
                    FogCollision.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                }

                TArray<EObjectTypeQuery> ObjectTypes;
                TArray<AActor> OverlappingActors;
                TArray<AActor> IgnoredActors;
                IgnoredActors.Add(this);
                ObjectTypes.AddUnique(EObjectTypeQuery::Pawn);
                ObjectTypes.AddUnique(EObjectTypeQuery::NeonAIPawn);

                System::BoxOverlapActorsWithOrientation(
                    SceneRoot.GetWorldLocation(),
                    GetScaledBoxExtent(),
                    GetActorRotation(),
                    ObjectTypes,
                    ACharacter,
                    IgnoredActors,
                    OverlappingActors
                );

                MiasmaPoisonFog.OpenFog();
                MiasmaPoisonFog.SetUseExternalOverlap(true);

                for (AActor Target : OverlappingActors)
                {
                    if(IsValid(Target))
                    {
                        CauseDamage(Target);
                    }
                    APawn PawnTarget = Cast<APawn>(Target);
                    if (IsValid(PawnTarget))
                    {
                        ServerOverlappingPawns.AddUnique(PawnTarget);
                        MiasmaPoisonFog.ExternalEnterMiasma(PawnTarget);
                    }
                }

                if (!System::IsDedicatedServer())
                {
                    StartFogUpdateTimer(FogUpdateInterval);
                }
                else if (!ServerOverlappingPawns.IsEmpty())
                {
                    StartFogUpdateTimer(FogUpdateInterval_DedicatedServer);
                }

                TriggerExplosion_Client();
            }
        }
    }

    UFUNCTION(NetMulticast)
    void TriggerExplosion_Client()
    {
        if (System::IsDedicatedServer())
        {
            return;
        }

        if (!HasAuthority())
        {
            MiasmaPoisonFog.OpenFog();
            System::SetTimerByName(this, n"CloseTimer", LifeTime, false);
        }

        ActiveNiagaraEffect();

        if (IsValid(BoxCollision))
        {
            BoxCollision.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }

        StartFogUpdateTimer(FogUpdateInterval);
    }

    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(const FNeonDamageContext& DamageContext)
    {
        FNeonDamageResult Result;
        TriggerExplosion();
        return Result;
    }

    UFUNCTION()
    void OnFogBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComponent, int OtherBodyIndex, bool bFromSweep, const FHitResult&in Hit)
    {
        if (!HasAuthority() || !bHasOverlap || System::IsDedicatedServer() == false)
        {
            return;
        }

        APawn PawnTarget = Cast<APawn>(OtherActor);
        if (!IsValid(PawnTarget))
        {
            return;
        }

        if (ServerOverlappingPawns.AddUnique(PawnTarget))
        {
            if (ServerOverlappingPawns.Num() >= 1)
            {
                StartFogUpdateTimer(FogUpdateInterval_DedicatedServer);
            }
        }

        MiasmaPoisonFog.ExternalEnterMiasma(PawnTarget);
    }

    UFUNCTION()
    void OnFogEndOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComponent, int OtherBodyIndex)
    {
        if (!HasAuthority() || !bHasOverlap || System::IsDedicatedServer() == false)
        {
            return;
        }

        APawn PawnTarget = Cast<APawn>(OtherActor);
        if (!IsValid(PawnTarget))
        {
            return;
        }

        ServerOverlappingPawns.Remove(PawnTarget);
        MiasmaPoisonFog.ExternalExitMiasma(PawnTarget);
        if (ServerOverlappingPawns.IsEmpty())
        {
            if (IsValid(MiasmaPoisonFog))
            {
                MiasmaPoisonFog.MiasmaPoisonFogTick(CurrentFogUpdateInterval);
            }
            StopFogUpdateTimer();
        }
    }

    UFUNCTION()
    void StartFogUpdateTimer(float Interval)
    {
        CurrentFogUpdateInterval = Interval;
        bForceNextFogTick = true;
        System::ClearAndInvalidateTimerHandle(FogUpdateTimerHandle);
        FogUpdateTimerHandle = System::SetTimerByName(this, n"FogUpdateTick", Interval, true);
    }

    UFUNCTION()
    void StopFogUpdateTimer()
    {
        System::ClearAndInvalidateTimerHandle(FogUpdateTimerHandle);
    }

    UFUNCTION()
    void FogUpdateTick()
    {
        if (!IsValid(MiasmaPoisonFog))
        {
            StopFogUpdateTimer();
            return;
        }

        if (System::IsDedicatedServer() && HasAuthority() && ServerOverlappingPawns.IsEmpty())
        {
            StopFogUpdateTimer();
            return;
        }

        if (bForceNextFogTick)
        {
            bForceNextFogTick = false;
            MiasmaPoisonFog.MiasmaPoisonFogTick(9999.0f);
            return;
        }

        MiasmaPoisonFog.MiasmaPoisonFogTick(CurrentFogUpdateInterval);
    }

    UFUNCTION()
    void ActiveNiagaraEffect()
    {
        if(IsValid(FogEffect))
        {
            FogEffect.SetNiagaraVariableFloat("LifeTime",LifeTime);
            FogEffect.SetNiagaraVariableFloat("Scale",Scale);
            FogEffect.SetNiagaraVariableFloat("Translucency",Translucency);
            FogEffect.SetActive(true);
            SM_Interactive_Grass_A.SetVisibility(false,true);
            SM_Interactive_Grass_B.SetVisibility(true,true);
        }

        if (IsValid(FogCollision))
        {
            FogCollision.SetBoxExtent(GetScaledBoxExtent(), true);
        }
    }

    UFUNCTION()
    void CloseTimer()
    {
        if(IsValid(MiasmaPoisonFog))
        {
            MiasmaPoisonFog.CloseFog();
            MiasmaPoisonFog.MiasmaPoisonFogTick(9999.0f);
        }

        StopFogUpdateTimer();
        ServerOverlappingPawns.Empty();

        if(IsValid(BoxCollision))
        {
            BoxCollision.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }

        if (IsValid(FogCollision))
        {
            FogCollision.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }

        SetNetDormancy(ENetDormancy::DORM_DormantAll);
    }

    UFUNCTION()
    void CauseDamage(AActor Target)
    {
        if(IsValid(Target))
        {
            FNeonDamageContext DamageContext;
            DamageContext.Damage = CommonDamageConfig.Damage;
            DamageContext.DamageTypeTag = CommonDamageConfig.DamageTypeTag;
            DamageContext.Instigator = this;
            DamageContext.DamageCauser = this;
            DamageContext.CommonDamageInfo = CommonDamageConfig.CommonDamageInfo;
            DamageCauserExtendInfo.CauserOrigin = SceneRoot.GetWorldLocation();
            DamageContext.DamageCauserExtendInfo = DamageCauserExtendInfo;
            UNeonHitCommon::ApplyDamage(Target, DamageContext);
        }
    }
};
