

UCLASS()
class AScriptNeonAISpawnHiveActor : ANeonAISpawnHiveActor
{
    default PrimaryActorTick.bStartWithTickEnabled = false;

    float32 _SpawnIntervalRangeMin, _SpawnIntervalRangeMax;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
    bool bIsDebug;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    UScriptNeonAISpawnHiveBodyData BodyData;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", Replicated, ReplicatedUsing=OnRep_RepNotifyLifecycleType)
    ELifecycleType LifecycleType = ELifecycleType::Active;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
    UNiagaraSystem FX_Explosion;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta=(MakeEditWidget))
    FTransform FX_ExplosionOffset;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    UAnimMontage HiveAnimMontage;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    FNeonAIPercentTime ShrinkBodyTime = FNeonAIPercentTime(5);

    UPROPERTY(EditAnywhere, Category = "Spawn")
    FName ShrinkMaterialParamName = NAME_None;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    FName ShrinkMorphTargetName = NAME_None;

	// 是否启用根据本体剩余生命百分比驱动材质 Mask 阶段
	UPROPERTY(EditAnywhere, Category = "Spawn|Mask")
	bool bEnableBodyMaskByHealth = false;

	// 材质中用于控制本体破损阶段的参数名（常量，使用 MaskID）
	const FName BodyMaskParameterName = n"MaskID";

	// 当前本体使用的 Mask 阶段（运行时）
	int32 BodyMaskId = 0;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    float32 MontageSpawnIntervalRangeSafe = 2.0f;

    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Spawn")
    float32 Heath = 1000;
    
    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
    int32 TotalCapacity;

    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
    int32 TotalCapacityNow;

    UPROPERTY(BlueprintReadWrite, Category = "Spawn")
    FHiveBodyExplosionEvent OnHiveBodyExplosionEvent;

    UPROPERTY(BlueprintReadWrite, Category = "Spawn")
    FHiveEyeExplosionEvent OnHiveEyeExplosionEvent;

    UPROPERTY(DefaultComponent, Attach = DefaultsRootSceneComponent)
    USkeletalMeshComponent HiveSkeletalMesh;

    UPROPERTY(BlueprintReadWrite, Category = "Spawn|Skelot")
    bool bUseSkelot = false;

    UPROPERTY(BlueprintReadWrite, Category = "Spawn|Skelot")
    USkelotRenderParams RenderParams;

    UPROPERTY(BlueprintReadWrite, Category = "Spawn|Skelot")
    USkeletalMesh SKM;

    UPROPERTY(BlueprintReadWrite, Category = "Spawn|Skelot")
    FSkelotAnimPlayParams AnimPlayParams;
    
    // UPROPERTY(BlueprintReadWrite, Category = "Spawn|Skelot")
    // TObjectPtr<UAnimSequenceBase> AnimAtrophy = nullptr;

    // UPROPERTY(BlueprintReadWrite, Category = "Spawn|Skelot")
    // float32 AnimAtrophyLastTime = 1.f;

	FSkelotInstanceHandle InstanceHandle;

    ENetMode NetMode;

    // //xc Skelot设置眼球显隐
    float32 discolor = 0;
    int32 EyeMaskBits = 0;   // 1=显示, 0=隐藏
    
    UPROPERTY(BlueprintReadWrite, Category = "Spawn|Niagara", DisplayName = "初始特效")
	TSoftObjectPtr<UNiagaraSystem> Niagara = nullptr;

    UPROPERTY(BlueprintReadWrite, Category = "Spawn|Niagara", DisplayName = "特效Transform")
	FTransform NiagaraTransform;

    UPROPERTY()
    UNiagaraComponent NiagaraComponent = nullptr;

    UPROPERTY(DefaultComponent)
    UNeonProjectileComponent ProjectileComponent;
    default ProjectileComponent.bReplicates = true;

    UPROPERTY(VisibleInstanceOnly, Transient)
    EGameDifficultyLevel CurrentDifficultyLevel;

    UScriptNeonAISpawnEggComponent CurrentSpawnEggComponent;

    ECollisionEnabled BackupCollisionEnabled;
    
    float32 SpawnIntervalRangeNow;
    int32 SpawnFirstCountNow;

    FNeonAIDifficultyConfig_Hive HiveConfig;
    
    UPROPERTY(EditAnywhere, Category = "Spawn",DisplayName = "出怪检测间隔")
    float32 SpawnInterval = 0.2f;
    UPROPERTY(EditAnywhere, Category = "Spawn",DisplayName = "距离眼球检测间隔")
    float32 ActiveCheckInterval = 0.8f;
    UPROPERTY(EditAnywhere, Category = "Spawn",DisplayName = "材质变化检测间隔")
    float32 ShrinkBodyInterval = 0.016f;
    FTimerHandle SpawnTimerHandle;        // 出怪逻辑
    FTimerHandle ActiveCheckTimerHandle;  // 激活/关闭检测
    FTimerHandle ShrinkBodyTimerHandle;   // 本体渐隐

    FHitWeakPointShakeTickState HitWeakPointShakeTickState;

    FNeonDamageContext LastDamageContext;

    AScriptNeonAISpawnHiveActor()
    {
    #if EDITOR
    
    #endif
    }

    void LoadHiveConfigs()
    {
        Log("AScriptNeonAISpawnHiveActor.LoadHiveConfigs Begin");

        UNeonAISpawnSubsystem AISpawnSubsystem = UNeonAISpawnSubsystem::Get();
        if (IsValid(AISpawnSubsystem))
        {
            HiveConfig = AISpawnSubsystem.GetHiveSpawnConfig(BodyData.HiveType);
            Log("AScriptNeonAISpawnHiveActor.LoadHiveConfigs HiveType=" + BodyData.HiveType);
        }
        else
        {
            Log("AScriptNeonAISpawnHiveActor.LoadHiveConfigs Failed Difficulty=" + CurrentDifficultyLevel);
        }
    }

	void PlayStartNiagara()
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            if(Niagara.IsNull()) return;
            UNiagaraSystem Temp = Cast<UNiagaraSystem>(Niagara.ToSoftObjectPath().TryLoad());
            if (IsValid(Temp))
            {
                NiagaraComponent = Niagara::SpawnSystemAttached(Temp, GetRootComponent(), NAME_None, NiagaraTransform.GetLocation(), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
                Log("AScriptNeonAISpawnHiveActor.PlayStartNiagara Niagara " + Niagara.ToString() + " NiagaraComponent:"+ NiagaraComponent.GetName());
            }
        }
    }

    void InitSkelot()
    {
        if(!bUseSkelot) 
        {
            Log("AScriptNeonAISpawnHiveActor.InitSkelot bUseSkelot:" + bUseSkelot); 
            return;
        }
        if (!Neon::IsClientOrStandalone(GetWorld())) return;
        if(RenderParams.IsNull_() || SKM.IsNull_()) return;
        ASkelotWorld SkelotWorld = USkelotWorldSubsystem::GetSingleton();
        if(!IsValid(SkelotWorld)) return;
        FVector SpawnPoint = GetActorLocation();
        // InstanceHandle = USkelotWorldSubsystem::Skelot_CreateInstance(FTransform(SpawnPoint),RenderParams,GetWorld());
        InstanceHandle = UNeonSkelotInitSubsystem::Get().CreateInstance(FTransform(SpawnPoint),RenderParams,this);
        USkelotWorldSubsystem::Skelot_AttachMesh(InstanceHandle,SKM,NAME_None);
        if(!AnimPlayParams.Animation.IsNull_())
        {
            USkelotWorldSubsystem::Skelot_PlayAnimation(InstanceHandle,AnimPlayParams);
        }
        if(IsValid(HiveSkeletalMesh))
        {
            HiveSkeletalMesh.SetVisibility(false);
        }
    }

    //xc Skelot设置眼球显隐
    void ApplySkelotEyeMaskAndDiscolor()
    {
        if(!bUseSkelot) return;
        if(!Neon::IsClientOrStandalone(GetWorld())) return;
        float32 f_EyeMaskBits=EyeMaskBits+discolor;
        // Offset=2 -> 写入 float[2..5]，只用 x（float[2]）
        USkelotWorldSubsystem::Skelot_SetCustomDataFloat4(
            InstanceHandle, 0, FVector4f(float32(EyeMaskBits), discolor, 0.0, 0.0)
        );
    }

    UFUNCTION()
    void RemoveSkelot()
    {
        Log("AScriptNeonAISpawnHiveActor.RemoveSkelot" + " NetMode:" + NetMode);
        ASkelotWorld SkelotWorld = USkelotWorldSubsystem::GetSingleton();
        if(!IsValid(SkelotWorld)) return;

        UNeonSkelotInitSubsystem::Get().DestroyInstance(InstanceHandle,this);
        // SkelotWorld.DestroyInstance(InstanceHandle);
        if(IsValid(HiveSkeletalMesh))
        {
            HiveSkeletalMesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }
    
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if(IsValid(GetWorld()))
        {
           NetMode = GetWorld().GetNetMode(); 
        }
        PlayStartNiagara();
        InitSkelot();
        CurrentDifficultyLevel = Neon::GetGameDifficultyLevel();
        Log("AScriptNeonAISpawnHiveActor.BeginPlay DifficultyLevel=" + CurrentDifficultyLevel);
        //xc
        // 这里假设最多 5 个眼 
        //默认混合为0
        discolor =0.f;
        EyeMaskBits = (1 << 5) - 1; // 0b11111 = 31，全显示
        
        ApplySkelotEyeMaskAndDiscolor();
        //xc end
        LastDamageContext = FNeonDamageContext();

        if(IsValid(BodyData))
        {
            LoadHiveConfigs();
            
            Heath = BodyData.Heath;
			UpdateBodyMaskByHealth();
            TotalCapacity = Math::RoundToInt(BodyData.TotalCapacity * HiveConfig.SpawnNumThresholdInfo.ThresholdScale);

            SpawnFirstCountNow = Math::RoundToInt(BodyData.SpawnFirstCount * HiveConfig.FirstSpawnNumThresholdInfo.ThresholdScale);
            SpawnFirstCountNow = Math::Min(SpawnFirstCountNow, TotalCapacity);
            Log("AScriptNeonAISpawnHiveActor.BeginPlay SpawnFirstCountNow=" + SpawnFirstCountNow);
            if(SpawnFirstCountNow > 0)
            {
                ComputeSpawnFirstRange();
            }
            else
            {
                ComputeSpawnFirstIntervalRange();
            }
                
            if(IsValid(BodyData.EyeData))
            {
                BodyData.EyeData.InitSpawnHiveData();
            }
        }

        if(IsValid(HiveSkeletalMesh))
        {
            BackupCollisionEnabled = HiveSkeletalMesh.GetCollisionEnabled();
        } 

        if(HasAuthority())
        {
            SetLifecycleType(LifecycleType, true);

            // 定时检查玩家距离和眼睛状态
            ActiveCheckTimerHandle = System::SetTimerByName(this, n"OnActiveCheckTimer", ActiveCheckInterval, true);

            // 定时驱动刷怪逻辑，用一个内部倒计时时间 SpawnIntervalRangeNow
            SpawnTimerHandle = System::SetTimerByName(this, n"OnSpawnTimer", SpawnInterval, true);
        }
        else
        {
            OnRep_RepNotifyLifecycleType();
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        RemoveSkelot();
        System::ClearAndInvalidateTimerHandle(SpawnTimerHandle);
        System::ClearAndInvalidateTimerHandle(ActiveCheckTimerHandle);
        System::ClearAndInvalidateTimerHandle(ShrinkBodyTimerHandle);

        HitWeakPointShakeTickState.Reset();
        SetActorTickEnabled(false);

        TotalCapacityNow = 0;
        SetLifecycleType(ELifecycleType::Idle);
        NiagaraComponent = nullptr;
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if (HitWeakPointShakeTickState.IsPlaying())
        {
            UWorld World = GetWorld();
            if (IsValid(World))
            {
                float32 CurrentTime = float32(World.GetTimeSeconds());
                float32 ElapsedTime = CurrentTime - HitWeakPointShakeTickState.StartTime;
                if (ElapsedTime >= HitWeakPointShakeTickState.Duration)
                {
                    HitWeakPointShakeTickState.Reset();
                    SetActorTickEnabled(false);
                }
            }
        }
    }

    void ComputeSpawnFirstRange()
    {
        if(!IsValid(BodyData))
        {
            return;
        }
        if(BodyData.SpawnFirstDelayTime > 0)
        {
            float32 LocalSpawnIntervalRange = BodyData.SpawnFirstDelayTime * HiveConfig.SpawnIntervalInfo.IntervalScale + Math::FRand();
            //LocalSpawnIntervalRange = Math::Max(MontageSpawnIntervalRangeSafe, LocalSpawnIntervalRange);
            SpawnIntervalRangeNow = LocalSpawnIntervalRange;
        }
        else
        {
            ComputeSpawnFirstIntervalRange();
        }
    }
    
    void ComputeSpawnFirstIntervalRange()
    {
        if(!IsValid(BodyData))
        {
            return;
        }
        if(BodyData.SpawnFirstIntervalDelayTime > 0)
        {
            float32 LocalSpawnIntervalRange = BodyData.SpawnFirstIntervalDelayTime * HiveConfig.SpawnIntervalInfo.IntervalScale;
            LocalSpawnIntervalRange = Math::Max(MontageSpawnIntervalRangeSafe, LocalSpawnIntervalRange);
            SpawnIntervalRangeNow = LocalSpawnIntervalRange;
        }
        else
        {
            RandomSpawnIntervalRange();
        }
    }

    void RandomSpawnIntervalRange()
    {
        if(!IsValid(BodyData))
        {
            return;
        }
        float32 LocalSpawnIntervalRange = Math::RandRange(BodyData.SpawnIntervalRangeMin, BodyData.SpawnIntervalRangeMax) * HiveConfig.SpawnIntervalInfo.IntervalScale;
        LocalSpawnIntervalRange = Math::Max(MontageSpawnIntervalRangeSafe, LocalSpawnIntervalRange);
        SpawnIntervalRangeNow = LocalSpawnIntervalRange;
    }

    // 定时检查玩家距离和眼睛爆炸状态
    UFUNCTION()
    void OnActiveCheckTimer()
    {
        if(!HasAuthority())
        {
            return;
        }
        if(!IsValid(BodyData))
        {
            return;
        }
        if(LifecycleType == ELifecycleType::Destroyed)
        {
            return;
        }

        UWorld World = GetWorld();
        if(!IsValid(World))
        {
            return;
        }

        // 检查所有眼睛是否都爆炸
        TArray<UActorComponent> OutComponents;
        GetAllComponents(UScriptNeonAISpawnEggComponent.Get(), OutComponents);
        bool bAllEyeIsExplode = true;
        for(UActorComponent LocalComponent : OutComponents)
        {
            UScriptNeonAISpawnEggComponent LocalNewComponent = Cast<UScriptNeonAISpawnEggComponent>(LocalComponent);
            if(IsValid(LocalNewComponent))
            {
                bAllEyeIsExplode = LocalNewComponent.bIsExplode && bAllEyeIsExplode;
            }
        }

        if(bAllEyeIsExplode)
        {
            SetLifecycleType(ELifecycleType::Destroyed);
            return;
        }

        int32 NumControllers = Gameplay::GetNumPlayerControllers();
        if(NumControllers <= 0)
        {
            return;
        }

        float NearestDistance = BIG_NUMBER;
        for(int32 Index = 0; Index < NumControllers; Index++)
        {
            ACharacter LocalPlayer = Gameplay::GetPlayerCharacter(Index);
            if(IsValid(LocalPlayer))
            {
                float Distance = (GetActorLocation() - LocalPlayer.GetActorLocation()).Size();
                if (Distance < NearestDistance)
                {
                    NearestDistance = Distance;
                }
            }
        }

        if(LifecycleType != ELifecycleType::Active && NearestDistance < BodyData.ActivationRadius)
        {
            SetLifecycleType(ELifecycleType::Active);
        }
        else if(LifecycleType == ELifecycleType::Active && NearestDistance > BodyData.DeactivationRadius)
        {
            SetLifecycleType(ELifecycleType::Idle);
        }
    }

    // 定时刷怪，使用 SpawnIntervalRangeNow 做倒计时
    UFUNCTION()
    void OnSpawnTimer()
    {
        if(!HasAuthority())
        {
            return;
        }
        if(!IsValid(BodyData))
        {
            return;
        }
        if(LifecycleType == ELifecycleType::Destroyed)
        {
            return;
        }

        bool bIsSpawnFirst = SpawnFirstCountNow > 0;
        if(!(LifecycleType == ELifecycleType::Active || 
            (LifecycleType == ELifecycleType::Idle && bIsSpawnFirst)))
        {
            return;
        }

        // 收集可出蛋的眼组件
        TArray<UScriptNeonAISpawnEggComponent> OutSpawnEggComponents;
        TArray<UActorComponent> OutComponents;
        GetAllComponents(UScriptNeonAISpawnEggComponent.Get(), OutComponents);

        bool bAllEyeIsExplode = true;
        for(UActorComponent LocalComponent : OutComponents)
        {
            UScriptNeonAISpawnEggComponent LocalNewComponent = Cast<UScriptNeonAISpawnEggComponent>(LocalComponent);
            if(IsValid(LocalNewComponent))
            {
                bAllEyeIsExplode = LocalNewComponent.bIsExplode && bAllEyeIsExplode;
                if(LocalNewComponent.IsCanBornEgg())
                {
                    OutSpawnEggComponents.Add(LocalNewComponent);
                }
            }
        }

        if(OutSpawnEggComponents.IsEmpty())
        {
            if(bAllEyeIsExplode)
            {
                SetLifecycleType(ELifecycleType::Destroyed);
            }
            return;
        }

        // 用SpawnInterval 作为 DeltaTime，自己减 SpawnIntervalRangeNow
        float32 StepDeltaTime = SpawnInterval;
        if (SpawnIntervalRangeNow >= 0)
        {
            SpawnIntervalRangeNow -= StepDeltaTime;
        }
        if (SpawnIntervalRangeNow < 0)
        {
            int32 LocalSpawnEggIndex = Math::RandHelper(OutSpawnEggComponents.Num());
            UScriptNeonAISpawnEggComponent LocalNewComponent = OutSpawnEggComponents[LocalSpawnEggIndex];
            if(IsValid(LocalNewComponent))
            {         
                LocalNewComponent.CheckPlaySpawnEggAnim(bIsSpawnFirst);
            }

            if(bIsSpawnFirst)
            {
                SpawnIntervalRangeNow = Math::RandRange(0.4f, 0.6f);
                SpawnFirstCountNow--;
                if(SpawnFirstCountNow <= 0)
                {
                    ComputeSpawnFirstIntervalRange();
                }
            }
            else
            {
                RandomSpawnIntervalRange();
            }
        }
    }

    bool TestUpdateTotalCapacity(int32 MonsterWeigth, bool bUpdateValue)
    {
        if(!IsValid(BodyData))
        {
            return false;
        }
        int32 LocalTotalCapacity = TotalCapacityNow + MonsterWeigth;
        if (LocalTotalCapacity <= TotalCapacity)
        {
            // Log("AScriptNeonAISpawnHiveActor.TestUpdateTotalCapacity Name=" + GetName() + " MonsterWeigth=" + MonsterWeigth + " TotalCapacityNow=" + TotalCapacityNow + " TotalCapacity=" + TotalCapacity + " bUpdateValue=" + bUpdateValue + " LocalTotalCapacity=" + LocalTotalCapacity);
            if (bUpdateValue)
            {
                TotalCapacityNow = LocalTotalCapacity;
            }
            return true;
        }
        return false;
    }

    UFUNCTION(BlueprintOverride, BlueprintAuthorityOnly)
    FNeonDamageResult OnReceiveDamage(FNeonDamageContext DamageContext)
    {
        FNeonDamageResult Result;
        if(HasAuthority() && LifecycleType != ELifecycleType::Destroyed)
        {
            LastDamageContext = DamageContext;

            UScriptNeonAISpawnEggComponent LocalNewComponent = Cast<UScriptNeonAISpawnEggComponent>(DamageContext.DamageHitResult.GetComponent());
            if(!IsValid(LocalNewComponent) && DamageContext.DamageHitResult.GetbBlockingHit())
            {
                LocalNewComponent = FindEggComponentContainingPoint(DamageContext.DamageHitResult.Location);
            }
            if(IsValid(LocalNewComponent))
            {
                LocalNewComponent.OnReceiveDamage(Result, DamageContext);

                if(IsValid(BodyData))
                {
                    int32 DirIdx = ComputeHitShakeDirectionIndex(DamageContext);
                    if(DirIdx >= 0 && IsValid(GetHitShakeAnimationForDirection(DirIdx).Get()))
                    {
                        MulticastPlayHitWeakPointShake(DirIdx);
                    }
                    else if(DirIdx >= 0)
                    {
                        Verbose("HitWeakPointShake: DirIdx=" + DirIdx + " but no anim for this direction, skip shake.");
                    }
                }
                else
                {
                    Verbose("HitWeakPointShake: BodyData invalid, skip shake.");
                }
            }
            if(Heath > 0)
            { 
                float32 LocalDamage = DamageContext.Damage;
                if(IsValid(BodyData))
                {
                    for(const FScriptNeonAISpawnHiveDamageType& LocalDamageTypeCoefficient : BodyData.DamageTypeCoefficients)
                    {
                        if(DamageContext.DamageTypeTag.MatchesAny(LocalDamageTypeCoefficient.DamageTypeContainer))
                        {
                            LocalDamage = LocalDamage * LocalDamageTypeCoefficient.DamageScale;
                        }
                    }
                }
                Heath -= LocalDamage;
                Result.ActualDamage += LocalDamage;
				UpdateBodyMaskByHealth();
                if (Heath <= 0)
                {
                    SetLifecycleType(ELifecycleType::Destroyed);
                }
            }
            Log("AScriptNeonAISpawnHiveActor.OnReceiveDamage Heath=" + Heath + " Damage=" + DamageContext.Damage);
        }
        return Result;
    }

	void UpdateBodyMaskByHealth()
	{
		if (!bEnableBodyMaskByHealth)
		{
			return;
		}
		if (!IsValid(BodyData))
		{
			return;
		}
		if (BodyData.BodyMaskStages.IsEmpty())
		{
			return;
		}
		if (!IsValid(HiveSkeletalMesh))
		{
			return;
		}
		if (BodyData.Heath <= 0.0f)
		{
			return;
		}

		float32 HealthPercent = Heath / BodyData.Heath;
		HealthPercent = Math::Clamp(HealthPercent, 0.0f, 1.0f);

		int32 NewMaskId = BodyMaskId;
		for (FHiveBodyMaskStage Stage : BodyData.BodyMaskStages)
		{
			if (HealthPercent <= Stage.HealthPercentThreshold)
			{
				NewMaskId = Stage.MaskId;
			}
		}

		if (!BodyData.bAllowMaskStageUpgradeOnHeal && NewMaskId < BodyMaskId)
		{
			NewMaskId = BodyMaskId;
		}

		if (NewMaskId == BodyMaskId)
		{
			return;
		}

		BodyMaskId = NewMaskId;
		HiveSkeletalMesh.SetScalarParameterValueOnMaterials(BodyMaskParameterName, float(BodyMaskId));
	}

    void OnComponentEventSpawnEgg(UScriptNeonAISpawnEggComponent LocalNewComponent)
    {
        if(IsValid(LocalNewComponent))
        {
            Log("AScriptNeonAISpawnHiveActor.OnComponentEventSpawnEgg UScriptNeonAnimNotify_SpawnEgg HasAuthority=" + HasAuthority() + " LocalNewComponent=" + LocalNewComponent.GetName() );
            if(bUseSkelot)
            {
                PlayEggAnimation(LocalNewComponent);
                float32 BornToIdleTime = LocalNewComponent.BornToIdle;
                if (BornToIdleTime > 0.f)
                {
                    System::SetTimer(this,"ResumeIdle",BornToIdleTime,false);
                }
                else
                {
                    ResumeIdle();
                }
            }
            else
            {
                PlayMotage(LocalNewComponent, LocalNewComponent.MontageStartSectionName);
            }
        }
    }

    UFUNCTION()
    void OnAnimNotify_SpawnHiveEgg()
    {
        Log("AScriptNeonAISpawnHiveActor.OnAnimNotify_SpawnHiveEgg UScriptNeonAnimNotify_SpawnEgg HasAuthority=" + HasAuthority() + " EyeComponent=" + CurrentSpawnEggComponent);
        if(IsValid(CurrentSpawnEggComponent))
        {
            CurrentSpawnEggComponent.GiveBornEgg();
            CurrentSpawnEggComponent = nullptr;
        }
    }

    void RepNotifyExplodeActor()
    {
        Log("AScriptNeonAISpawnHiveActor.RepNotifyExplodeActor Body=" + this);
        OnHiveBodyExplosionEvent.Broadcast(this);
    }



void RepNotifyExplodeComponent(UScriptNeonAISpawnEggComponent LocalNewComponent)
{
    // 检查传入的眼球组件是否有效
    if(!IsValid(LocalNewComponent))
    {
        Warning("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: Invalid LocalNewComponent");
        return;
    }

    // 广播爆炸事件（其它系统/组件可以监听这个事件）
    OnHiveEyeExplosionEvent.Broadcast(LocalNewComponent);
    // Log("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: Exploding Eye Component");

    // 获取当前所有的眼球组件（假设它们都挂载在当前 Actor 上）
    TArray<UActorComponent> OutComponents;
    GetAllComponents(UScriptNeonAISpawnEggComponent.Get(), OutComponents);

    // Log("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: Found " + OutComponents.Num() + " Eye Components");

    // 遍历所有眼球组件，查找当前爆炸的组件的索引
    int32 EyeIdx = -1;
    int32 Cnt = 0;
    for(UActorComponent C : OutComponents)
    {
        // 检查组件是否有效
        UScriptNeonAISpawnEggComponent E = Cast<UScriptNeonAISpawnEggComponent>(C);
        if(!IsValid(E))
        {
            // Log("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: Skipping Invalid Component " + C);
            continue;
        }

        // 找到和传入组件匹配的眼球组件
        if(E == LocalNewComponent)
        {
            EyeIdx = Cnt;
            Log("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: Found LocalNewComponent at Index " + EyeIdx);
            break;
        }
        Cnt++;
    }

    // 如果没找到对应眼球组件，直接返回
    if (EyeIdx == -1)
    {
        Log("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: Eye Component not found in the list");
        return;
    }

    // 打印当前匹配到的 EyeIdx（用于调试）
    // Log("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: Matched EyeIdx = " + EyeIdx);

    // 由于材质 EyeBitIndex 用 1..4 来表示，所以我们加 1 映射
    // EyeIdx=0 -> bit1, EyeIdx=1 -> bit2 ...
    int32 BitIndex = EyeIdx + 1;

    // 打印当前映射到的位索引
    // Log("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: Calculated BitIndex = " + BitIndex);

    // 判断 bit 位是否有效，确保在 31 位范围内（位掩码大小限制）
    if(BitIndex >= 0 && BitIndex < 31)
    {
        // 隐藏对应眼球的位，设置为 0
        EyeMaskBits = EyeMaskBits & (~(1 << BitIndex));

        // 打印修改后的 EyeMaskBits（调试用）
        Log("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: Updated EyeMaskBits = " + EyeMaskBits + " BitIndex=" + BitIndex);

        // 应用眼球显示/隐藏状态到材质
        ApplySkelotEyeMaskAndDiscolor();
    }
    else
    {
        Log("AScriptNeonAISpawnHiveActor RepNotifyExplodeComponent: BitIndex out of range, skipping");
    }
}


    void SetLifecycleType(ELifecycleType LocalNewLifecycleType, bool bNotSpread = false)
    {
        Log("AScriptNeonAISpawnHiveActor.SetLifecycleType NewType=" + LocalNewLifecycleType + " Name=" + GetName() + " bNotSpread=" + bNotSpread + " OldType=" + LifecycleType + " TotalCapacityNow=" + TotalCapacityNow);
        bool LocalIsChangeLifecycleType = LifecycleType != LocalNewLifecycleType;
        LifecycleType = LocalNewLifecycleType;
        
        if(LocalNewLifecycleType == ELifecycleType::Active)
        {
            if(!bNotSpread && LocalIsChangeLifecycleType && IsValid(BodyData))
            {
                TArray<EObjectTypeQuery> ObjectTypes;
                TArray<AActor> IgnoreActors, OutActors;
                IgnoreActors.Add(this);
                if(System::SphereOverlapActors(
                    GetActorLocation(), 
                    BodyData.SpreadRadius,
                    ObjectTypes, 
                    AScriptNeonAISpawnHiveActor.Get(),
                    IgnoreActors,
                    OutActors
                ))
                {
                    for(AActor LocalActor : OutActors)
                    {
                        AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(LocalActor);
                        if(LocalSpawnHiveActor != this && IsValid(LocalSpawnHiveActor))
                        {
                            LocalSpawnHiveActor.BySpreadable(this);
                        }
                    }
                }
            }
        }
        else if(LocalNewLifecycleType == ELifecycleType::Destroyed)
        {
            if(!bNotSpread && LocalIsChangeLifecycleType)
            {
                FLyraLocationActorBaseParam ParamData;
                ParamData.DamageContext = LastDamageContext;
                ParamData.Target = this;
                UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_KillSceneDestroyable,ParamData);

                FTaskMessageStruct TaskMsgParamData;
                TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
                TaskMsgParamData.ItemActorId = ActorId;
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_KillSceneDestroyable, TaskMsgParamData);
            }

            if(IsValid(HiveSkeletalMesh))
            {
                HiveSkeletalMesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
            }

            TArray<UActorComponent> OutComponents;
            GetAllComponents(UScriptNeonAISpawnEggComponent.Get(), OutComponents);
            for(UActorComponent LocalComponent : OutComponents)
            {
                UScriptNeonAISpawnEggComponent LocalNewComponent = Cast<UScriptNeonAISpawnEggComponent>(LocalComponent);
                if(IsValid(LocalNewComponent))
                {
                    LocalNewComponent.SetExplode(true);
                }
            }
            if(IsNetMode(ENetMode::NM_DedicatedServer))
            {
                RepNotifyExplodeActor();//服务器直接通知爆了
                
                SetLifeSpan(1.0f);
                TearOff();
                ForceNetUpdate();//最后一次同步了，剩下客户端决定
            }
        }
        else
        {
            if(IsValid(HiveSkeletalMesh))
            {
                HiveSkeletalMesh.SetCollisionEnabled(BackupCollisionEnabled);
            }
        }
        
        if(!IsNetMode(ENetMode::NM_DedicatedServer) && (LocalIsChangeLifecycleType || bNotSpread))
        {
            OnRep_RepNotifyLifecycleType();
        }
    }

    void BySpreadable(AScriptNeonAISpawnHiveActor LocalSpawnHiveActor)
    {
        Log("AScriptNeonAISpawnHiveActor.BySpreadable Other=" + LocalSpawnHiveActor + " ThisType=" + LifecycleType);
        if(LifecycleType == ELifecycleType::Idle)
        {
            if(IsValid(BodyData) && BodyData.IsSpreadable)
            {
                SetLifecycleType(ELifecycleType::Active, true);
            }
        }
    }

    UFUNCTION()
    void OnRep_RepNotifyLifecycleType()
    {
        ELifecycleType LocalNewLifecycleType = LifecycleType;
        Log("AScriptNeonAISpawnHiveActor.OnRep_RepNotifyLifecycleType Type=" + LocalNewLifecycleType);
        if(LocalNewLifecycleType == ELifecycleType::Destroyed)
        {
            RepNotifyExplodeActor();//客户端通知开始爆炸

            ShrinkBodyTime.Reset();
            ShrinkBodyTimerHandle = System::SetTimerByName(this, n"OnTickShrinkBodyTime", ShrinkBodyInterval, true);
            Log("AScriptNeonAISpawnHiveActor.OnTickShrinkBodyTime Start=" + ShrinkBodyTime.TimeMax);
        }

        if(LocalNewLifecycleType == ELifecycleType::Destroyed)
        {
            if(bUseSkelot)
            {
                // if(AnimAtrophy.Get().IsNull_())
                // {
                //     RemoveSkelot();
                // }
                // else
                // {
                //     System::SetTimer(this,"RemoveSkelot",AnimAtrophyLastTime,false);
                //     PlayAnimation(AnimAtrophy);
                // }
            }
            else
            {
                if(IsValid(HiveSkeletalMesh))
                {
                    HiveSkeletalMesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
                }
            }
        }
        else
        {
            if(!bUseSkelot && IsValid(HiveSkeletalMesh))
            {
                HiveSkeletalMesh.SetCollisionEnabled(BackupCollisionEnabled);
                HiveSkeletalMesh.SetVisibility(true);
            }
        }
    
        if(IsValid(NiagaraComponent))
        {
            if(LocalNewLifecycleType == ELifecycleType::Active)
            {
                NiagaraComponent.Activate();
            }
            else
            {
                NiagaraComponent.Deactivate();
            }
            NiagaraComponent.SetVisibility(LocalNewLifecycleType == ELifecycleType::Active);
        }
    }

    UFUNCTION()
    void OnTickShrinkBodyTime()
    {
        if(ShrinkBodyTime.IsVaild())
        {
            
            const float32 LocalPercent = ShrinkBodyTime.GetPercentClamp();
            Log("AScriptNeonAISpawnHiveActor.OnTickShrinkBodyTime Loop TimeMax=" + ShrinkBodyTime.TimeMax + " ShrinkMaterialParamName:" + ShrinkMaterialParamName + " LocalPercent:" + LocalPercent +  " NetMode:" + NetMode);
            if(bUseSkelot)
            {
                discolor = Math::Clamp(LocalPercent, 0.0f, 1.0f);
                ApplySkelotEyeMaskAndDiscolor();
            }
            else
            {
                if(IsValid(HiveSkeletalMesh))
                {
                    HiveSkeletalMesh.SetScalarParameterValueOnMaterials(ShrinkMaterialParamName, LocalPercent);
                    HiveSkeletalMesh.SetMorphTarget(ShrinkMorphTargetName, LocalPercent);
                }
            }
                    
            ShrinkBodyTime.TickInc(ShrinkBodyTimerHandle);
        }  
        if(!ShrinkBodyTime.IsVaild())
        {
            System::ClearAndInvalidateTimerHandle(ShrinkBodyTimerHandle);

            FVector SpawnLocation = GetActorLocation() + FX_ExplosionOffset.GetLocation();
            FRotator SpawnRotation = GetActorRotation() + FX_ExplosionOffset.GetRotation().Rotator();
            FVector SpawnScale3D = GetActorScale3D() * FX_ExplosionOffset.GetScale3D();

            Log("AScriptNeonAISpawnHiveActor.OnTickShrinkBodyTime Stop TimeMax=" + ShrinkBodyTime.TimeMax + " SpawnLocation=" + SpawnLocation.ToString() + " SpawnRotation=" + SpawnRotation.ToString() +" SpawnScale3D=" + SpawnScale3D.ToString());

            Neon::SpawnNiagaraFXAtLocation(FX_Explosion, SpawnLocation, SpawnRotation, SpawnScale3D);

            if(IsValid(HiveSkeletalMesh) && !bUseSkelot)
            {
                HiveSkeletalMesh.SetVisibility(false);
            }

            RemoveSkelot();

            Log("AScriptNeonAISpawnHiveActor.OnTickShrinkBodyTime DestroyActor" + " NetMode:" + NetMode);
            DestroyActor();
        }
    }

    
    UFUNCTION()
    void ResumeIdle()
    {
        if(!AnimPlayParams.Animation.IsNull_())
        {
            USkelotWorldSubsystem::Skelot_PlayAnimation(InstanceHandle,AnimPlayParams);
        }
    }

    //#region REGION 命中弱点颤抖动画
    // 根据受击方向计算八方向索引 0~7（前/前右/右/后右/后/后左/左/前左），无效返回 -1
    int32 ComputeHitShakeDirectionIndex(const FNeonDamageContext& DamageContext)
    {
        FHitResult Hit = DamageContext.DamageHitResult;

        // 受击方向：从命中点指向伤害来源（射线起点），世界空间
        FVector IncomingDir = Hit.TraceStart - Hit.TraceEnd;
        if(IncomingDir.SizeSquared() < 0.0001f)
        {
            IncomingDir = -Hit.ImpactNormal;
        }

        IncomingDir.Z = 0.0f;
        if(!IncomingDir.Normalize())
        {
            return -1;
        }

        // 虫巢朝向：水平面投影并归一化
        FVector Forward = GetActorForwardVector();
        Forward.Z = 0.0f;
        if(!Forward.Normalize())
        {
            return 0;
        }

        FVector Right = GetActorRightVector();
        Right.Z = 0.0f;
        if(!Right.Normalize())
        {
            return 0;
        }

        // 将受击方向分解到虫巢前/右基矢，用 atan2 得到相对角度 [-PI, PI]
        // 再线性映射到 [0, 8) 区间，每 45° 一档对应一个方向索引
        float32 DotF = float32(IncomingDir.DotProduct(Forward));
        float32 DotR = float32(IncomingDir.DotProduct(Right));

        float32 Angle = Math::Atan2(DotR, DotF);
        const float32 PiVal = 3.14159265f;
        int32 Idx = Math::FloorToInt((Angle + PiVal) * 4.0f / PiVal) % 8;

        if(Idx < 0)
        {
            Idx += 8;
        }
        if(Idx >= 8)
        {
            Idx = 0;
        }
        return Idx;
    }

    // 当射线命中点未直接命中眼珠组件时，用命中点位置查找包含该点的眼珠（备用判定）
    const float32 HitWeakPointFallbackRadius = 200.0f;
    UScriptNeonAISpawnEggComponent FindEggComponentContainingPoint(FVector WorldLocation)
    {
        TArray<UActorComponent> OutComponents;
        GetAllComponents(UScriptNeonAISpawnEggComponent.Get(), OutComponents);
        UScriptNeonAISpawnEggComponent Closest = nullptr;
        float32 ClosestDistSq = HitWeakPointFallbackRadius * HitWeakPointFallbackRadius;
        for (UActorComponent LocalComponent : OutComponents)
        {
            UScriptNeonAISpawnEggComponent Egg = Cast<UScriptNeonAISpawnEggComponent>(LocalComponent);
            if (!IsValid(Egg)) continue;
            float32 DistSq = float32((WorldLocation - Egg.GetWorldLocation()).SizeSquared());
            if (DistSq < ClosestDistSq)
            {
                ClosestDistSq = DistSq;
                Closest = Egg;
            }
        }
        return Closest;
    }

    // 解析当前应使用的动画集索引：先匹配 HiveActorClass == GetClass()，否则用首个 HiveActorClass 为空的默认集；无则返回 -1
    int32 FindCurrentHitShakeAnimSetIndex()
    {
        if (!IsValid(BodyData) || BodyData.HitShakeAnimSets.Num() == 0)
        {
            return -1;
        }
        UClass ActorClass = GetClass();
        int32 DefaultIdx = -1;
        for (int32 i = 0; i < BodyData.HitShakeAnimSets.Num(); i++)
        {
            TSubclassOf<ANeonAISpawnHiveActor> SetClass = BodyData.HitShakeAnimSets[i].HiveActorClass;
            if (SetClass == nullptr)
            {
                if (DefaultIdx < 0) DefaultIdx = i;
            }
            else if (ActorClass == SetClass)
            {
                return i;
            }
        }
        return DefaultIdx;
    }

    TObjectPtr<UAnimSequenceBase> GetHitShakeAnimationFromSet(int32 SetIdx, int32 DirectionIndex)
    {
        if (!IsValid(BodyData) || SetIdx < 0 || SetIdx >= BodyData.HitShakeAnimSets.Num() || DirectionIndex < 0 || DirectionIndex >= 8)
        {
            return nullptr;
        }
        FHitWeakPointShakeAnimSet Set = BodyData.HitShakeAnimSets[SetIdx];
        if(DirectionIndex == 0) return Set.HitWeakPointShakeAnim_Front;
        if(DirectionIndex == 1) return Set.HitWeakPointShakeAnim_FrontRight;
        if(DirectionIndex == 2) return Set.HitWeakPointShakeAnim_Right;
        if(DirectionIndex == 3) return Set.HitWeakPointShakeAnim_BackRight;
        if(DirectionIndex == 4) return Set.HitWeakPointShakeAnim_Back;
        if(DirectionIndex == 5) return Set.HitWeakPointShakeAnim_BackLeft;
        if(DirectionIndex == 6) return Set.HitWeakPointShakeAnim_Left;
        if(DirectionIndex == 7) return Set.HitWeakPointShakeAnim_FrontLeft;
        return nullptr;
    }

    TObjectPtr<UAnimSequenceBase> GetHitShakeAnimationForDirection(int32 DirectionIndex)
    {
        if(!IsValid(BodyData) || DirectionIndex < 0 || DirectionIndex >= 8)
        {
            return nullptr;
        }
        int32 SetIdx = FindCurrentHitShakeAnimSetIndex();
        return GetHitShakeAnimationFromSet(SetIdx, DirectionIndex);
    }

    bool GetHitShakeUseSkelotAnim(int32 SetIndex)
    {
        if (SetIndex < 0)
        {
            return true;
        }
        return BodyData.HitShakeAnimSets[SetIndex].bUseSkelotAnim;
    }

    UFUNCTION(NetMulticast)
    void MulticastPlayHitWeakPointShake(int32 DirectionIndex)
    {
        if (HitWeakPointShakeTickState.IsPlaying())
        {
            return;
        }
        if(!IsValid(BodyData) || DirectionIndex < 0 || DirectionIndex >= 8)
        {
            return;
        }
        int32 SetIdx = FindCurrentHitShakeAnimSetIndex();
        TObjectPtr<UAnimSequenceBase> Anim = GetHitShakeAnimationFromSet(SetIdx, DirectionIndex);
        if(!IsValid(Anim.Get()))
        {
            return;
        }

        if (GetHitShakeUseSkelotAnim(SetIdx))
        {
            PlayAnimationSkelot(Anim);
        }
        else
        {
            PlayAnimationTraditional(Anim);
        }

        float32 Duration = Anim.Get().GetPlayLength();
        if (Duration <= 0.0f)
        {
            Duration = 0.5f;
        }
        UWorld World = GetWorld();
        if (IsValid(World))
        {
            HitWeakPointShakeTickState.SetPlaying(float32(World.GetTimeSeconds()), Duration);
            SetActorTickEnabled(true);
        }
    }
    //#endregion REGION 命中弱点颤抖动画

    void PlayAnimationSkelot(TObjectPtr<UAnimSequenceBase> Animation)
    {
        if (!IsValid(Animation.Get())) return;
        FSkelotAnimPlayParams AnimParams;
        AnimParams.Animation = Animation;
        USkelotWorldSubsystem::Skelot_PlayAnimation(InstanceHandle,AnimParams);
    }

    void PlayAnimationTraditional(TObjectPtr<UAnimSequenceBase> Animation)
    {
        if (!IsValid(Animation.Get()) || !IsValid(HiveSkeletalMesh)) return;
        HiveSkeletalMesh.PlayAnimation(Animation.Get(), false);
    }

    void PlayAnimation(TObjectPtr<UAnimSequenceBase> Animation)
    {
        PlayAnimationSkelot(Animation);
    }

    void PlayEggAnimation(UScriptNeonAISpawnEggComponent LocalNewComponent)
    {
        if(!IsValid(LocalNewComponent)) return;
        if (!IsValid(LocalNewComponent.Animation.Get()))
        {
            System::SetTimer(this,"OnAnimNotify_SpawnHiveEgg",LocalNewComponent.BornTime,false);
            return;
        }
        // Log("AScriptNeonAISpawnHiveActor.PlayAnimation UScriptNeonAnimNotify_SpawnEgg bUseSkelot=" + bUseSkelot + " HasAuthority=" + HasAuthority() +" LocalNewComponent=" + LocalNewComponent.GetName() + " Animation=" + LocalNewComponent.Animation.Get().GetName());

        CurrentSpawnEggComponent = LocalNewComponent;
        if(HasAuthority())
        {
            System::SetTimer(this,"OnAnimNotify_SpawnHiveEgg",LocalNewComponent.BornTime,false);
        }
        else
        {
            PlayAnimation(LocalNewComponent.Animation);
        }
    }

    void PlayMotage(UScriptNeonAISpawnEggComponent LocalNewComponent,FName StartSectionName)
    {
        Log("AScriptNeonAISpawnHiveActor.PlayMotage EyeComponent=" + LocalNewComponent + " Section=" + StartSectionName);
        CurrentSpawnEggComponent = LocalNewComponent;
        if(!IsValid(HiveSkeletalMesh))
        {
            return;
        }
        UAnimInstance LocalInstance = HiveSkeletalMesh.GetAnimInstance();
        if(IsValid(LocalInstance) && IsValid(HiveAnimMontage))
        {
            bool bLocalPlayFailed = true;
            if(HiveSkeletalMesh.AnimationMode == EAnimationMode::AnimationBlueprint)
            {
                float32 Duration = LocalInstance.Montage_Play(HiveAnimMontage, 1.0f);
                if (Duration > 0.f)
                {
                    if(StartSectionName != NAME_None)
                    {
                        LocalInstance.Montage_JumpToSection(StartSectionName, HiveAnimMontage);
                        bLocalPlayFailed = false;
                    }
                }
            }
            if(bLocalPlayFailed)
            {
                OnAnimNotify_SpawnHiveEgg();
            }
        }
    }

    UFUNCTION(BlueprintOverride, BlueprintCallable)
    bool IsActive() const
    {
        return LifecycleType == ELifecycleType::Active;
    }
    
    UFUNCTION(BlueprintOverride, BlueprintCallable)
    void SetActive(bool bActive)
    {
        //判断一下防止广播事件调用setactive导致递归
        if(LifecycleType != ELifecycleType::Destroyed)
        {
            if(bActive)
            {
                SetLifecycleType(ELifecycleType::Active);
            }
            else
            {
                SetLifecycleType(ELifecycleType::Destroyed);
            }
        }
    }
}

UCLASS()
class UScriptNeonAnimNotify_SpawnHiveEgg : UAnimNotify_PlayMontageNotify
{
    UFUNCTION(BlueprintOverride)
    bool Notify(USkeletalMeshComponent MeshComp, UAnimSequenceBase Animation, FAnimNotifyEventReference EventReference) const
    {
        AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(MeshComp.GetOwner());
        if(IsValid(LocalSpawnHiveActor))
        {
            LocalSpawnHiveActor.OnAnimNotify_SpawnHiveEgg();
            Log("UScriptNeonAnimNotify_SpawnHiveEgg.Notify AScriptNeonAISpawnHiveActor Owner=" + LocalSpawnHiveActor + " HasAuthority=" + LocalSpawnHiveActor.HasAuthority());
        }
        return false;
    }
}

UCLASS(Blueprintable)
class UScriptNeonAnimNotify_SpawnEgg : UAnimNotify_SkelotBP
{
    UFUNCTION(BlueprintOverride)
    void OnNotify(ASkelotWorld SKWorld, FSkelotInstanceHandle Handle, UAnimSequenceBase Animation) const
    {
        if (!IsValid(SKWorld))
        {
            Warning("AScriptNeonAISpawnHiveActor SkelotWorld is invalid");
            return;
        }
        // Log("UScriptNeonAnimNotify_SpawnEgg.Notify AScriptNeonAISpawnHiveActor Animation:" + Animation.GetName() + " HasAuthority:" + SKWorld.HasAuthority());

        UNeonSkelotInitSubsystem SkelotInitSubsystem = UNeonSkelotInitSubsystem::GetSkelotInitSubsystem(SKWorld);
        if (!IsValid(SkelotInitSubsystem))
        {
            Warning("AScriptNeonAISpawnHiveActor Failed to get SkelotInitSubsystem from SkelotWorld");
            return;
        }

        ANeonAISpawnHiveActor HiveActor = SkelotInitSubsystem.GetHiveActorByHandle(SKWorld,Handle);
        if(IsValid(HiveActor))
        {
            AScriptNeonAISpawnHiveActor ScriptHiveActor = Cast<AScriptNeonAISpawnHiveActor>(HiveActor);
            if(IsValid(ScriptHiveActor))
            {
                ScriptHiveActor.OnAnimNotify_SpawnHiveEgg();
                // Log("UScriptNeonAnimNotify_SpawnEgg.Notify AScriptNeonAISpawnHiveActor Owner=" + ScriptHiveActor + " HasAuthority=" + ScriptHiveActor.HasAuthority());
            }
        }
    }
}