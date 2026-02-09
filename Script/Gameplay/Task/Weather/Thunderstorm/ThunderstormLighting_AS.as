class AThunderstormLighting_AS : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent Root;
    UNiagaraComponent LightingFX;
    UNiagaraComponent LightingBFX;

//#region REGION Var
    WeatherActorType::FWeatherLightingConfig LightingConfig;
    UPROPERTY(BlueprintReadWrite)
    FVector LightingStartPosition;
    UPROPERTY(Category = "LightingConfig|HitDebug")
    bool bShowDebug = false;
    UPROPERTY(Category = "LightingConfig")
    UCurveTable LightningCT;
    UPROPERTY(Category = "LightingConfig", DisplayName = "相机抖动")
    TSubclassOf<UCameraShakeBase> CameraShake;
    UPROPERTY(EditAnywhere, Category = "LightingConfig")
    TObjectPtr<UAkAudioEvent> HitGroundSound;
    UPROPERTY(Category = "LightingConfig", DisplayName = "忽视怪物Tag")
    TArray<FGameplayTag> IgnoreMonsterTag;
    UPROPERTY(Category = "LightingConfig", DisplayName = "Buff忽视怪物Tag")
    TArray<FGameplayTag> IgnoreBuffMonsterTag;
    UPROPERTY(Category = "LightingConfig",Meta=(units="cm"))
    float FXChangeDistance = 1500;
    UPROPERTY(Category = "LightingConfig",Meta=(units="cm"))
    float FXTransitionDistance = 2000;
    UPROPERTY(Category = "LightingConfig")
    float LightingBrightness = 0.6f;
//#endregion REGION Var
    //是否可使用
    UPROPERTY(BlueprintReadOnly, Replicated, ReplicatedUsing = OnRep_bIsUseing)
    bool bIsUseing = true;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        LightingFX = GetComponent(UNiagaraComponent, n"LightingFX");
        LightingBFX = GetComponent(UNiagaraComponent, n"LightingBFX");
    }

    UFUNCTION()
    void OnRep_bIsUseing()
    {
        if(bIsUseing)
        {
            Recycle();
        }
    }

    //初始化 
    UFUNCTION(Server)
    void Init_Server(WeatherActorType::FWeatherLightingConfig Config, float LightningRandRange = 1.0f)
    {
        LightingConfig = Config;
        bIsUseing = false;
        FVector Start = GetActorLocation();
        Start.Z = 20000;
        FVector End = Start;
        End.Z = -50000;

        //打射线
        if(bShowDebug)
        {
            System::DrawDebugLine(Start, End, FLinearColor::Blue, 3.0f, 1);
        }

        FHitResult Hit;
        //配置只检测的通道
        ECollisionChannel ECCtype = ECollisionChannel::ECC_Camera;
        if (System::LineTraceSingleByChannel(Hit, Start, End, ECCtype))
        {
            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} HitTrace:{Hit.GetActor().GetName()} Net:{GetWorld().GetNetMode()}");
            SetActorLocation(GetLightingPosition(Hit.Location));
        }
        else
        {
            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} NoHitTrace Net:{GetWorld().GetNetMode()}");
        }
        Active_Multi(Math::RandRange(0,LightningRandRange), 
        LightingConfig.CameraShakeIntensity, LightingConfig.CameraShakeRadius, LightingConfig.CameraShakeStartReduceRadius);
    }

    float ShakeIntensity = 1;
    float ShakeRadius = 650.0f;
    float ShakeStartReduceRadius = 450.0f;
    //生效
    UFUNCTION(NetMulticast)
    void Active_Multi(float FXStartTime, float Intensity, float CSRadiu, float CSReduceRadiu)
    {
        UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::Active() Net:{GetWorld().GetNetMode()}");
        if(HasAuthority())
        {
            System::SetTimer(this, f"DelayRecycle", FXStartTime + 7.0f, false);
            System::SetTimer(this, f"StartDamage", FXStartTime + 2, false);
            System::SetTimer(this, f"StartUDSFX", FXStartTime + 1.8f, false);
        }
        else
        {
            if(IsValid(LightingBFX))
            {
                System::SetTimer(this, f"LightFXActive", FXStartTime, false);
                //System::SetTimer(this, f"LightningFXActive", FXStartTime + 1.7, false);
            }
            if(IsValid(CameraShake))
            {
                ShakeIntensity = Intensity;
                ShakeRadius = CSRadiu;
                ShakeStartReduceRadius = CSReduceRadiu;
                System::SetTimer(this, f"StartCameraShake", FXStartTime + 2, false);
            }
        }
    }

    UFUNCTION()
    void StartUDSFX()
    {
        WeatherEffect_UDS();
    }

    //[Server]造成伤害、Buff
    UFUNCTION()
    void StartDamage()
    {
        TArray<AActor> PotentialTargets;
        NeonExplosionSystem::GetTargetsInExplosionRange
        (this, this.GetActorLocation(), LightingConfig.ExplosionParams,
         PotentialTargets,TArray<AActor>());

        if (PotentialTargets.IsEmpty())
        {
            return;
        }

        TArray<AActor> UniqueTargets;
        for(auto TargetActor : PotentialTargets)
        {
            UniqueTargets.AddUnique(TargetActor);
        }

        for (auto TargetActor : UniqueTargets)
        {
            //后续免疫
            // ULyraAbilitySystemComponent LBSC = ULyraAbilitySystemComponent::GetOrCreate(TargetActor);
            // if(IsValid(LBSC))
            // {
            //     if(LBSC.HasGameplayTag(GameplayTags::Monster_MB_MB201))
            //     {
            //         return;
            //     }
            // }
            FHitResult Hit;
            Hit.SetActor(TargetActor);
            Hit.TraceStart = this.GetActorLocation();
            UPrimitiveComponent HitComponent = TargetActor.GetComponentByClass(UPrimitiveComponent);
            if(IsValid(HitComponent))
            {
                Hit.SetComponent(HitComponent);
            }
            // TODO Hit 目前为空
            float Distance = this.GetActorLocation().Distance(TargetActor.GetActorLocation());
            float Ratio = NeonExplosionSystem::CalculateDamageRatio(Distance, LightingConfig.ExplosionParams);
            ///Script/Engine.Blueprint'/Game/Gameplay/Character/BP_NeonHeroCharacter_Base.BP_NeonHeroCharacter_Base'
            if(IsValid(Cast<ANeonAICharacter>(TargetActor)))
            {
                if(IgnoreMonsterTag.Contains(Cast<ANeonAICharacter>(TargetActor).AITag)) return;
                Ratio = Ratio * LightingConfig.MonsterDamageRatio;
            }

            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::StartDamage()[Hit:{TargetActor} Distance:{Distance} Ratio:{Ratio}] Net:{GetWorld().GetNetMode()}");
            NeonExplosionSystem::ApplyExplosionDamage(this, this, TargetActor, Hit, LightingConfig.ExplosionParams, Ratio);
            
            //临时处理 004忽视buff
            if(IsValid(Cast<ANeonAICharacter>(TargetActor)))
            {
                if(IgnoreBuffMonsterTag.Contains(Cast<ANeonAICharacter>(TargetActor).AITag)) return;
            }
            
            AddBuff(TargetActor);
        };
    }

    //[Client]造成伤害、Buff
    UFUNCTION()
    void StartCameraShake()
    {
        // 镜头抖动
        APlayerController TargetPC = Neon::GetLocalPlayerController(this);
        if(!IsValid(TargetPC)) return;
        if (IsValid(TargetPC.PlayerCameraManager))
        {
            APawn Pawn = TargetPC.GetControlledPawn();
            if (IsValid(Pawn))
            {
                FVector PawnLocation = Pawn.GetActorLocation();
                float Distance = GetActorLocation().Distance(PawnLocation);
                if(Distance > ShakeRadius + 50) return;
                float Range = ShakeStartReduceRadius;
                // 计算衰减强度
                float FalloffIntensity = 1;
            
                if (Distance > Range && ShakeRadius > Range)
                {
                    FalloffIntensity = 1.0f - Math::Clamp((Distance - Range) / (ShakeRadius - Range), 0.0f, 1.0f);
                }

                // 指数衰减
                FalloffIntensity = Math::Pow(FalloffIntensity, 2.0f); 

                if (FalloffIntensity > 0.0f)
                {
                    UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::StartCameraShake()[Intensity:{ShakeIntensity * FalloffIntensity} Distance:{Distance} Ratio:{ShakeRadius}] Net:{GetWorld().GetNetMode()}");
                    TargetPC.PlayerCameraManager.StartCameraShake(
                        CameraShake, ShakeIntensity * FalloffIntensity, ECameraShakePlaySpace::CameraLocal, FRotator::ZeroRotator);

                    // //后处理
                    // auto PoatProcessMgrCom = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(Pawn);
                    // if(IsValid(PoatProcessMgrCom))
                    // {
                    //     PoatProcessMgrCom.StartCameraPostProcessByTag(GameplayTags::CameraPostprocess_LightningHit);
                    // }
                }
                
            }
        }
    }

    void AddBuff(AActor Target)
    {
        FBuffContext Context;
        FBuffConfig BuffConfig;
        if(IsValid(Cast<ALyraCharacter>(Target)))
        {
            BuffConfig.BuffClass = LightingConfig.PlayerBuff;
            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::Player_AddBuff()[Hit:{Target}] Net:{GetWorld().GetNetMode()}");
        }
        else
        {
            BuffConfig.BuffClass = LightingConfig.MonsterBuff;
            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} ::Monster_AddBuff()[Hit:{Target}] Net:{GetWorld().GetNetMode()}");
        }
        BuffConfig.BuffType = ENeonBuffType::Elec;
        BuffConfig.Duration = LightingConfig.BuffTime;
        BuffConfig.ValuePerStack = 0;
        //施加Buff
        UNeonBuffManagerSubsystem::Get().AddBuff(Target, BuffConfig, Context);
    }

    //播放特效
    UFUNCTION()
    void LightFXActive()
    {
        float Distance = 0;
        float FXParam = 0.6f;
        APlayerController PC = Neon::GetLocalPlayerController(this);
        APawn Player = PC.GetControlledPawn();
        if(IsValid(Player))
        {
            Distance = this.GetActorLocation().Dist2D(Player.GetActorLocation());
        }
        if(Distance > FXChangeDistance)
        {
            FXParam = Math::Lerp(0.6f, 1.0f, (Distance - FXChangeDistance)/FXTransitionDistance);
            FXParam = Math::Clamp(FXParam, 0.6f, 1.0f);
        }
        LightingBFX.SetNiagaraVariableFloat("LightingBrightness", LightingBrightness);
        LightingBFX.SetActive(true, true);
    }

    FVector CurrentLocation;
    float CountTimer;
    UFUNCTION()
    void LightningFXActive()
    {
        CountTimer = 0;
        CurrentLocation = GetActorLocation() + FVector(0,0,70000);
        LightingFX.SetWorldLocation(CurrentLocation);
        LightingFX.SetNiagaraVariableVec3("TargetPosition", CurrentLocation);
        LightingFX.SetActive(true, true);
        System::SetTimer(this, f"UpdateLightning", 0.01, false);
    }

    UFUNCTION()
    void UpdateLightning()
    {
        CountTimer += 0.01;
        FVector Curr = Math::Lerp(CurrentLocation, GetActorLocation(), CountTimer/0.09f);
        LightingFX.SetNiagaraVariableVec3("TargetPosition", Curr);
        LightingFX.SetActive(true, false);
        if(CountTimer < 0.09f)
        {
            System::SetTimer(this, f"UpdateLightning", 0.01, false);
        }
    }

    UFUNCTION()
    void DelayRecycle()
    {
        Recycle();
    }

    //类回归对象池
    void Recycle()
    {
        bIsUseing = true;
        if(IsValid(LightingBFX))
        {
            LightingBFX.DeactivateImmediate();
            LightingBFX.DeactivateImmediate();
        }
    }

    //雷击开始前的检测（检测范围内玩家、铁质物品）=》判断是否位移
    FVector GetLightingPosition(FVector OriLocation)
    {
        if(bShowDebug)
        {
            System::DrawDebugSphere(OriLocation,20,12, FLinearColor::Red, 3.0f, 1);
        }
        FHitResult Hit;
        ECollisionChannel ECCtype = ECollisionChannel::ECC_Visibility;
        if (System::LineTraceSingleByChannel(Hit, OriLocation + FVector(0,0,20000), OriLocation + FVector(0,0,-1000), ECCtype))
        {
            if(bShowDebug)
            {
                System::DrawDebugSphere(Hit.Location,20,12, FLinearColor::Red, 3.0f, 1);
            }
            UE_LOG(n"LogNeonMapWeather", ELogVerbosity::Log, f"{this.GetName()} HeightHitTrace:{Hit.GetActor().GetName()} Net:{GetWorld().GetNetMode()}");
            if(!IsValid(Cast<APawn>(Hit.GetActor())))
            {
                 float dis = OriLocation.Distance(Hit.Location);
                 if(dis > 200)
                 {
                    return Hit.Location;
                 }
            }
        }
        return OriLocation;
    }

    //检测金属设备等
    void CheckNearby()
    {

    }

    //触发UDS天气效果
    UFUNCTION(BlueprintEvent)
    void WeatherEffect_UDS()
    {

    }

    

};