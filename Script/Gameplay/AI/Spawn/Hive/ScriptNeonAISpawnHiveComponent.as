const float32 EggFlightCurveTickInterval = 0.03f;

USTRUCT()
struct FSpawnEggFlightRuntime
{
    double StartTime = 0.f;
    double BaseSpeed = 0.f;
    float BaseGravityScale = 1.f;
    UCurveFloat SpeedScaleCurve;
    UCurveFloat GravityScaleCurve;
}

UCLASS(Abstract)
class UScriptNeonAISpawnEggComponent : UNeonAISpawnHiveComponent
{
    default SetGenerateOverlapEvents(false);

    UScriptNeonAISpawnHiveBodyData BodyData;
    UScriptNeonAISpawnHiveEyeData EyeData;

    TArray<FHiveBornEggData> WillBeBornEggDatas;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
    bool bIsDebug;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
    float32 SpawnOffsetLength = 100;
    
    UPROPERTY(EditAnywhere, Category = "Spawn")
    FName MontageStartSectionName = NAME_None;

    UPROPERTY(EditAnywhere, Category = "Spawn|Skelot")
    TObjectPtr<UAnimSequenceBase> Animation = nullptr;

    UPROPERTY(BlueprintReadWrite, Category = "Spawn|Skelot")
    float32 BornTime = 0.4f;

    UPROPERTY(BlueprintReadWrite, Category = "Spawn|Skelot")
    float BornToIdle = 2.f;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    FName EyeMaterialSlotName = NAME_None;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    UMaterialInterface EyeNotVisibleMaterial;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    FName ShrinkMaterialParamName = NAME_None;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    FName ShrinkMorphTargetName = NAME_None;

    UPROPERTY(EditAnywhere, Category = "Spawn")
    FNeonAIPercentTime ShrinkEyeTime = FNeonAIPercentTime(0);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
    UNiagaraSystem FX_Explosion;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", Replicated, ReplicatedUsing=OnRep_RepNotifyExplode)
    bool bIsExplode;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta=(ClampMin = 1))
    int32 BornRetryCount = 10;

    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
    int32 TotalCapacityNow;

    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Spawn")
    float32 Heath = 10;
    
    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
    TMap<ACharacter, FOnHiveCharacterDeathParam> DeadTotalCapacity;
    
    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadWrite, Category = "Spawn", Meta = (EditCondition = bIsDebug, EditConditionHides))
    TMap<FMassEntityHandle, UScriptNeonAISpawnHiveEggData> MassEntityHandleDates;

    ECollisionEnabled BackupCollisionEnabled;

    AScriptNeonAISpawnHiveActor ParentSpawnHiveActor;

    TArray<FVector> TargetPoints;
    
    FTimerHandle ShrinkEyeTimerHandle;
    FTimerHandle FlightCurveTimerHandle;

    TMap<ANeonProjectileBase, FSpawnEggFlightRuntime> ActiveFlightRuntimes;
    TArray<UScriptNeonAISpawnHiveEggData> PendingLaunchEggDatas;

    UScriptNeonAISpawnEggComponent()
    {
    #if EDITOR
        UAnimSequenceBase AnimSequence = Animation.Get();
        if(!Animation.Get().IsNull_())
        {
            BornToIdle = AnimSequence.GetPlayLength();
            Log("UScriptNeonAISpawnEggComponent.construct BornToIdle:" + BornToIdle); 
        }
    #endif
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        BackupCollisionEnabled = GetCollisionEnabled();
        
        TotalCapacityNow = 0;
        WillBeBornEggDatas.Reset();

        if(MontageStartSectionName == NAME_None)
        {
            MontageStartSectionName = GetAttachSocketName();
        }

        InitDatas();

        if(bIsExplode)
        {
            if(GetOwner().HasAuthority())
            {
                SetExplode(bIsExplode);
            }
            else
            {
                OnRep_RepNotifyExplode();
            }
        }
    }

    void InitDatas()
    {
        AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
        ParentSpawnHiveActor = LocalSpawnHiveActor;
        if(IsValid(LocalSpawnHiveActor))
        {
            BodyData = LocalSpawnHiveActor.BodyData;
            if(IsValid(BodyData))
            {
                EyeData = BodyData.EyeData;
            }
            if(IsValid(EyeData))
            {
                Heath = EyeData.Heath;
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        ActiveFlightRuntimes.Empty();
        System::ClearAndInvalidateTimerHandle(FlightCurveTimerHandle);
        PendingLaunchEggDatas.Empty();

        ResetCurrentState();

        if(IsValid(BodyData) && IsValid(BodyData.EyeData))
        {
            BodyData.EyeData.InitSpawnHiveData();
        }
    }

    UFUNCTION()
    void ResetCurrentState()
    {
        DeadTotalCapacity.Empty();
        PendingLaunchEggDatas.Empty();
        SetExplode(false);
    }

    UScriptNeonAISpawnHiveEggData PopPendingLaunchEggData()
    {
        if (!PendingLaunchEggDatas.IsEmpty())
        {
            UScriptNeonAISpawnHiveEggData EggData = PendingLaunchEggDatas[0];
            PendingLaunchEggDatas.RemoveAt(0);
            return EggData;
        }

        return nullptr;
    }

    void RegisterGrenadeFlightRuntime(ANeonProjectileBase Grenade, UScriptNeonAISpawnHiveEggData EggData)
    {
        
        if (!IsValid(Grenade) || !IsValid(Grenade.ProjectileMovement) || !IsValid(EggData))
        {
            return;
        }

        const bool bHasSpeedCurve = IsValid(EggData.EggFlySpeedScaleCurve);
        const bool bHasGravityCurve = IsValid(EggData.EggFlyGravityScaleCurve);
        if (!bHasSpeedCurve && !bHasGravityCurve)
        {
            return;
        }

        FSpawnEggFlightRuntime Runtime;
        Runtime.StartTime = System::GetGameTimeInSeconds();
        Runtime.BaseSpeed = Grenade.ProjectileMovement.Velocity.Size();
        if (Runtime.BaseSpeed <= 0.f)
        {
            Runtime.BaseSpeed = Grenade.ProjectileMovement.InitialSpeed;
        }
        Runtime.BaseGravityScale = Grenade.ProjectileMovement.ProjectileGravityScale;
        Runtime.SpeedScaleCurve = EggData.EggFlySpeedScaleCurve;
        Runtime.GravityScaleCurve = EggData.EggFlyGravityScaleCurve;
        ActiveFlightRuntimes.Add(Grenade, Runtime);

        if (!System::IsTimerActiveHandle(FlightCurveTimerHandle))
        {
            FlightCurveTimerHandle = System::SetTimerByName(this, n"UpdateEggFlightCurves", EggFlightCurveTickInterval, true);
        }
    }

    void RemoveGrenadeFlightRuntime(ANeonProjectileBase Grenade)
    {
        ActiveFlightRuntimes.Remove(Grenade);
        if (ActiveFlightRuntimes.IsEmpty())
        {
            System::ClearAndInvalidateTimerHandle(FlightCurveTimerHandle);
        }
    }

    UFUNCTION()
    void UpdateEggFlightCurves()
    {
        

        if (ActiveFlightRuntimes.IsEmpty())
        {
            System::ClearAndInvalidateTimerHandle(FlightCurveTimerHandle);
            return;
        }

        double CurrentTime = System::GetGameTimeInSeconds();
        TArray<ANeonProjectileBase> Grenades;
        ActiveFlightRuntimes.GetKeys(Grenades);
        for (ANeonProjectileBase Grenade : Grenades)
        {
            if (!IsValid(Grenade) || !IsValid(Grenade.ProjectileMovement))
            {
                ActiveFlightRuntimes.Remove(Grenade);
                continue;
            }

            FSpawnEggFlightRuntime Runtime;
            if (!ActiveFlightRuntimes.Find(Grenade, Runtime))
            {
                continue;
            }

            double ElapsedTime = CurrentTime - Runtime.StartTime;
            float32 SpeedScale = 1.f;
            if (IsValid(Runtime.SpeedScaleCurve))
            {
                SpeedScale = Runtime.SpeedScaleCurve.GetFloatValue(ElapsedTime);
            }
            float32 GravityScale = 1.f;
            if (IsValid(Runtime.GravityScaleCurve))
            {
                GravityScale = Runtime.GravityScaleCurve.GetFloatValue(ElapsedTime);
            }

            FVector CurrentVelocity = Grenade.ProjectileMovement.Velocity;
            double NewSpeed = Runtime.BaseSpeed * SpeedScale;
            if (!CurrentVelocity.IsNearlyZero())
            {
                Grenade.ProjectileMovement.Velocity = CurrentVelocity.GetSafeNormal() * NewSpeed;
            }
            else if (NewSpeed > 0.f)
            {
                Grenade.ProjectileMovement.Velocity = Grenade.GetActorForwardVector() * NewSpeed;
            }
            Grenade.ProjectileMovement.MaxSpeed = Math::Max(Runtime.BaseSpeed, NewSpeed);
            Grenade.ProjectileMovement.ProjectileGravityScale = Runtime.BaseGravityScale * GravityScale;
        }

        if (ActiveFlightRuntimes.IsEmpty())
        {
            System::ClearAndInvalidateTimerHandle(FlightCurveTimerHandle);
        }
    }

    bool IsCanBornEgg()
    {
        if(!bIsExplode && IsValid(EyeData))
        {
            for(UScriptNeonAISpawnHiveEggData LocalEggData : EyeData.SpawnHiveEggDatas)
            {
                if(IsValid(LocalEggData))
                {
                    if(TestUpdateTotalCapacityAll(LocalEggData.MonsterWeigth, false))
                    {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    UFUNCTION(BlueprintOverride)
    void OnGrenadeLaunched(ANeonProjectileBase Grenade, FProjectileLaunchParams LaunchParams)
    {
        if(IsValid(EyeData))
        {
            FRotator LocalRotation = LaunchParams.SpawnTransform.GetRotation().Rotator();
            FVector LocalStartPos = LaunchParams.SpawnTransform.GetLocation();
            FVector LocalEndPos = GetOwner().GetActorLocation();
            if(!TargetPoints.IsEmpty())
            {
                LocalEndPos = TargetPoints.Last();
                TargetPoints.RemoveAtSwap(0);
            }
            
            if(!WillBeBornEggDatas.IsEmpty())
            {
                // 当前最后一个待出生数据
            }
            UScriptNeonAISpawnEggComponent OtherEggComponent = Cast<UScriptNeonAISpawnEggComponent>(LaunchParams.UserData);
            if(OtherEggComponent != this && IsValid(OtherEggComponent))
            {
                LocalEndPos = OtherEggComponent.GetOwner().GetActorLocation();
                if(!OtherEggComponent.TargetPoints.IsEmpty())
                {
                    LocalEndPos = OtherEggComponent.TargetPoints.Last();
                    OtherEggComponent.TargetPoints.RemoveAt(0);
                }
            }

            FVector OutLaunchVelocity;
            if (Gameplay::SuggestProjectileVelocity_CustomArc(OutLaunchVelocity, LocalStartPos, LocalEndPos, 
                EyeData.EggBornOverrideGravityZ, EyeData.EggBornArcParam))
            {
                Grenade.ProjectileMovement.Velocity = OutLaunchVelocity;
            }

            UScriptNeonAISpawnHiveEggData LaunchEggData = PopPendingLaunchEggData();
            if (!IsValid(LaunchEggData) && !WillBeBornEggDatas.IsEmpty())
            {
                LaunchEggData = WillBeBornEggDatas.Last().WillBeBornEggData;
            }
            RegisterGrenadeFlightRuntime(Grenade, LaunchEggData);
            
            bool HasAuthority = GetOwner().HasAuthority();
            Log("UScriptNeonAISpawnEggComponent.OnGrenadeLaunched HasAuthority=" + HasAuthority + " StartPos=" + LocalStartPos + " EndPos=" + LocalEndPos + " Grenade=" + Grenade);
        }
    }

    UFUNCTION()
    void CheckPlaySpawnEggAnim(bool bIsSpawnFirst)
    {
        if(bIsExplode)
        {
            Log("UScriptNeonAISpawnEggComponent.CheckPlaySpawnEggAnim EyeExplodeWaiting");
            return;
        }

        if (IsValid(EyeData) && !EyeData.SpawnHiveEggDatas.IsEmpty())
        {
            float32 TestGeneratingWeight = Math::FRand();
            Log("UScriptNeonAISpawnEggComponent.CheckPlaySpawnEggAnim Random=" + TestGeneratingWeight);
            for(UScriptNeonAISpawnHiveEggData LocalEggData : EyeData.SpawnHiveEggDatas)
            {
                if(IsValid(LocalEggData))
                {
                    float32 LocalGeneratingWeight = LocalEggData.GeneratingWeightPercent;
                    if (LocalGeneratingWeight > 1)
                    {
                        Error("UScriptNeonAISpawnEggComponent.CheckPlaySpawnEggAnim LocalGeneratingWeight>1 LocalGeneratingWeight=" + LocalGeneratingWeight);
                    }
                    
                    if (LocalGeneratingWeight >= TestGeneratingWeight && TestUpdateTotalCapacityAll(LocalEggData.MonsterWeigth, false))
                    {
                        Log("UScriptNeonAISpawnEggComponent.CheckPlaySpawnEggAnim Selected Egg=" + LocalEggData.GetName() + " IsSpawnFirst=" + bIsSpawnFirst + " Random=" + TestGeneratingWeight + " Weight=" + LocalGeneratingWeight);
                        WillBeBornEggDatas.Add(FHiveBornEggData(LocalEggData, bIsSpawnFirst));
                        break;
                    }
                    else
                    {
                        TestGeneratingWeight = TestGeneratingWeight - LocalGeneratingWeight;
                        Log("UScriptNeonAISpawnEggComponent.CheckPlaySpawnEggAnim ReduceRandom Random=" + TestGeneratingWeight + " Weight=" + LocalGeneratingWeight);
                    }
                }
            }
        }

        if(!WillBeBornEggDatas.IsEmpty())
        {
            if(bIsSpawnFirst)
            {
                GiveBornEgg();
            }
            else
            {
                MulticastPlaySpawnEggAnim();
            }
        }
        else
        {
            Log("UScriptNeonAISpawnEggComponent.CheckPlaySpawnEggAnim NoEggSelected");
        }
    }

    UFUNCTION(NetMulticast)
    void MulticastPlaySpawnEggAnim()
    {
        ENetMode LocalNetMode = GetWorld().GetNetMode();
        Log("UScriptNeonAISpawnEggComponent.MulticastPlaySpawnEggAnim NetMode=" + LocalNetMode);

        AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
        if(IsValid(LocalSpawnHiveActor))
        {
            LocalSpawnHiveActor.OnComponentEventSpawnEgg(this);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnGrenadeExploded(ANeonProjectileBase Grenade)
    {   
        RemoveGrenadeFlightRuntime(Grenade);
        if(!WillBeBornEggDatas.IsEmpty())
        {
            FHiveBornEggData& LocalHiveBornEggData = WillBeBornEggDatas.Last();
            LocalHiveBornEggData.GrenadeTransform = FTransform(Grenade.GetActorTransform());
            if(LocalHiveBornEggData.bIsSpawnFirst)
            {
                // 首次出怪不延迟
                SpawnMonsterWithDelay();
            }
            else
            {
                if(IsValid(EyeData))
                {
                    LocalHiveBornEggData.EggBornDelayTimeNow = EyeData.EggBornDelayTime;
                }

                float32 DelayTime = Math::Max(LocalHiveBornEggData.EggBornDelayTimeNow, 0.f);
                if(DelayTime > 0.f)
                    System::SetTimerByName(this, n"OnSpawnEggDelayTimer", DelayTime, false);
                else
                    OnSpawnEggDelayTimer();
            }
        }
    }

    UFUNCTION()
    void OnSpawnEggDelayTimer()
    {
        SpawnMonsterWithDelay();
    }

    UFUNCTION()
    void SpawnMonsterWithDelay()
    {
        AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
        if(IsValid(LocalSpawnHiveActor) && !LocalSpawnHiveActor.HasAuthority())
        {
            Log("UScriptNeonAISpawnEggComponent.SpawnMonsterWithDelay ClientIgnore");
            return;
        }    
        if(bIsExplode)
        {
            Log("UScriptNeonAISpawnEggComponent.SpawnMonsterWithDelay EyeExplodeSkip");
            return;
        }
        
        if(!WillBeBornEggDatas.IsEmpty())
        {
            const FHiveBornEggData LocalHiveBornEggData = WillBeBornEggDatas.Last();
            WillBeBornEggDatas.RemoveAt(WillBeBornEggDatas.Num() - 1);
            UScriptNeonAISpawnHiveEggData LocalEggData = LocalHiveBornEggData.WillBeBornEggData;

            Log("UScriptNeonAISpawnEggComponent.SpawnMonsterWithDelay Start Egg=" + LocalEggData.GetName() +
                " SpawnCount=" + LocalEggData.SpawnCount +
                " MonsterWeight=" + LocalEggData.MonsterWeigth +
                " EyeCapNow=" + TotalCapacityNow +
                " HiveCapNow=" + (IsValid(LocalSpawnHiveActor) ? LocalSpawnHiveActor.TotalCapacityNow : -1));

            UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
            if(IsValid(MassAIEntitySubsystem))
            {
                int32 Level = UNeonAIManager::Get().GetDifficultConfigDefaultMonsterLevel();
                for(int32 Index = 0; Index < LocalEggData.SpawnCount; ++Index)
                {
                    FTransform LocalTransform;
                    LocalTransform.SetLocation(LocalHiveBornEggData.GrenadeTransform.GetLocation());

                    FGameplayTag OverrideTag;
                    if (!LocalHiveBornEggData.bIsSpawnFirst)
                    {
                        const UNeonAIBehaviorSettings BehaviorSettings = UNeonAIBehaviorSettings.GetDefaultObject();
                        if(IsValid(BehaviorSettings))
                        {
                            if (LocalEggData.Behavior == EBehavior::MoveToArea)
                            {
                                OverrideTag = BehaviorSettings.BehaviorPatrolToAreaTag;
                            }
                            else
                            {
                                OverrideTag = BehaviorSettings.BehaviorForceCombatTag;
                            }
                        }
                    }

                    FNeonAISpawnRuntimeParameters SpawnRuntimeParameters;
                    SpawnRuntimeParameters.SpawnTransform = LocalTransform;
                    SpawnRuntimeParameters.SpawnType = ENeonAISpawnType::Default;
                    SpawnRuntimeParameters.OverrideBehavior = OverrideTag;
                    SpawnRuntimeParameters.Level = Level;
                    FNeonMassAISpawnResult MassAISpawnResult;
                    Log("UScriptNeonAISpawnEggComponent.SpawnMonsterWithDelay SpawnEntity EyeCapNow=" + TotalCapacityNow + " Transform=" + LocalTransform.ToString() + " HiveCapNow=" + (IsValid(LocalSpawnHiveActor) ? LocalSpawnHiveActor.TotalCapacityNow : -1));						
                    if (MassAIEntitySubsystem.SpawnEntity(LocalEggData.SpawnTag, SpawnRuntimeParameters, MassAISpawnResult))
                    {
                        MassEntityHandleDates.Add(MassAISpawnResult.EntityHandle, LocalEggData);
                        MassAIEntitySubsystem.BindEntityActorSpawnedDelegate(MassAISpawnResult.EntityHandle, this, n"OnMassEntitySpawnedComplete");
                    }
                    Log("UScriptNeonAISpawnEggComponent.SpawnMonsterWithDelay SpawnEntity bSpawnSuccess=" + MassAISpawnResult.bSpawnSuccess);
                }
            }
            else
            {
                Log("UScriptNeonAISpawnEggComponent.SpawnMonsterWithDelay AISpawnSubsystemInvalid");
            }
        }
        else
        {
            Log("UScriptNeonAISpawnEggComponent.SpawnMonsterWithDelay NoEggData");
        }
    }

    UFUNCTION()
    void OnMassEntitySpawnedComplete(FMassEntityHandle EntityHandle, AActor Actor)
    {
        if(!IsValid(Actor))
        {
            MassEntityHandleDates.Remove(EntityHandle);
            Log("UScriptNeonAISpawnEggComponent.OnMassEntitySpawnedComplete NoActor");
            return;
        }
        if(!GetOwner().HasAuthority())
        {
            MassEntityHandleDates.Remove(EntityHandle);
            Log("UScriptNeonAISpawnEggComponent.OnMassEntitySpawnedComplete NoAuthority");
            return;
        }

        UScriptNeonAISpawnHiveEggData LocalEggData;
        if(!MassEntityHandleDates.Find(EntityHandle, LocalEggData))
        {
            Log("UScriptNeonAISpawnEggComponent.OnMassEntitySpawnedComplete NotFoundEntityHandle");
            return;
        }
        Log("UScriptNeonAISpawnEggComponent.OnMassEntitySpawnedComplete EggData=" + LocalEggData + " MonsterWeigth=" + LocalEggData.MonsterWeigth);
        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Actor);
        if (AICharacter != nullptr)
        {
            FOnHiveCharacterDeathParam DeathParam;
            DeathParam.SelectMonsterWeigth = LocalEggData.MonsterWeigth;
            DeadTotalCapacity.Add(AICharacter, DeathParam);

            AICharacter.OnCharacterDeath.AddUFunction(this, n"OnSpawnedAIDeadUpdateTotalCapacity");
            AICharacter.OnDestroyed.AddUFunction(this, n"OnAICharacterDestroy");

            Log("UScriptNeonAISpawnEggComponent.OnMassEntitySpawnedComplete BindDeathEvent Char=" + AICharacter.GetName() + " Weight=" + DeathParam.SelectMonsterWeigth);
        }
        if(!TestUpdateTotalCapacityAll(LocalEggData.MonsterWeigth, true))
        {
            Log("UScriptNeonAISpawnEggComponent.OnMassEntitySpawnedComplete CapacityOverflowBreak");
        }
        MassEntityHandleDates.Remove(EntityHandle);
    }

    bool TestUpdateTotalCapacityAll(int32 MonsterWeigth, bool bUpdateValue)
    {
        AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
        if(!IsValid(LocalSpawnHiveActor))
        {
            return false;
        }
        bool bIsChange = true;
        if(bUpdateValue)
        {
            bIsChange = LocalSpawnHiveActor.TestUpdateTotalCapacity(MonsterWeigth, false);
        }
        if(bIsChange)
        {
            return LocalSpawnHiveActor.TestUpdateTotalCapacity(MonsterWeigth, bUpdateValue);
        }
        return false;
    }

    UFUNCTION()
    void OnSpawnedAIDeadUpdateTotalCapacity(ACharacter Character)
    {
        if (!IsValid(Character))
        {
            return;
        }
        FOnHiveCharacterDeathParam LocalValue;
        if(DeadTotalCapacity.RemoveAndCopyValue(Character, LocalValue))
        {
            int32 LocalMonsterWeigth = LocalValue.SelectMonsterWeigth;

            TotalCapacityNow = Math::Max(TotalCapacityNow - LocalMonsterWeigth, 0);
            AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
            if(IsValid(LocalSpawnHiveActor))
            {
                LocalSpawnHiveActor.TotalCapacityNow = Math::Max(LocalSpawnHiveActor.TotalCapacityNow - LocalMonsterWeigth, 0);

                Log("UScriptNeonAISpawnEggComponent.OnSpawnedAIDeadUpdateTotalCapacity Char=" + Character.GetName() + " EyeCapNow=" + TotalCapacityNow + " EyeTotalCap=" + (IsValid(EyeData)?EyeData.TotalCapacity:0) +" HiveCapNow=" + LocalSpawnHiveActor.TotalCapacityNow + " HiveTotalCap=" + (IsValid(BodyData)?BodyData.TotalCapacity:0));
            }
        }
    }

    UFUNCTION()
    void OnAICharacterDestroy(AActor Character)
    {
        Log("UScriptNeonAISpawnEggComponent.OnAICharacterDestroy");
        OnSpawnedAIDeadUpdateTotalCapacity(Cast<ACharacter>(Character));
    }

    UFUNCTION(BlueprintAuthorityOnly)
    void GiveBornEgg()
    {
        AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
        if(IsValid(LocalSpawnHiveActor) && LocalSpawnHiveActor.HasAuthority())
        {
            if(bIsExplode)
            {
                Log("UScriptNeonAISpawnEggComponent.GiveBornEgg EyeExplodeSkip");
                return;
            }
            UNeonAISpawnSubsystem AISpawnSubsystem = UNeonAISpawnSubsystem::Get();
            if(!(IsValid(EyeData) && IsValid(AISpawnSubsystem) && !WillBeBornEggDatas.IsEmpty()))
            {
                Log("UScriptNeonAISpawnEggComponent.GiveBornEgg InvalidEyeOrSubsystem");
                return;
            }
            UNavigationSystemV1 NavSystem = NeonAI::GetCurrentNavigationSystem(GetWorld());
            if (!IsValid(NavSystem))
            {
                Log("UScriptNeonAISpawnEggComponent.GiveBornEgg NavSystemInvalid");
                return;
            }
            
            FVector LocalStartPos = GetWorldLocation();
            FVector LocalEndPos = LocalStartPos;
            FVector LocalScale3D = GetOwner().GetActorScale3D();
            FRotator LocalRotation = GetWorldRotation();
            const FHiveBornEggData LocalHiveBornEggData = WillBeBornEggDatas.Last();
            for (int Index = 0; Index < BornRetryCount; Index++)
            {
                float32 EggBornAngle = Math::RandRange(EyeData.EggBornAngleMin, EyeData.EggBornAngleMax);
                float32 EggBornRange = Math::RandRange(EyeData.EggBornRangeMin, EyeData.EggBornRangeMax);

                LocalRotation = GetWorldRotation();
                LocalRotation.Yaw += EggBornAngle;
                FVector LocalSpawnOffset = GetForwardVector();
                FVector LocalDirect = LocalRotation.Vector();
                LocalStartPos = GetWorldLocation();
                LocalStartPos = LocalStartPos + LocalSpawnOffset * SpawnOffsetLength;

                FVector LocalRandomPos = LocalDirect * EggBornRange;
                LocalEndPos = LocalStartPos + LocalRandomPos;
                FVector LocalEndPosCheck = LocalEndPos;
                LocalEndPosCheck.Z -= 10000;

                LocalScale3D = GetOwner().GetActorScale3D();
                LocalScale3D = LocalScale3D * LocalHiveBornEggData.WillBeBornEggData.MonsterEggScale;

                FHitResult LocalHitResult;
                if(Neon::TraceLine(GetWorld(), LocalHitResult, LocalEndPos, LocalEndPosCheck, ECollisionChannel::ECC_WorldStatic, LocalSpawnHiveActor))
                {
                    LocalEndPos = LocalHitResult.ImpactPoint;
                }
                
                FNavAgentProperties AgentProperties = AISpawnSubsystem.GetNavAgentPropertiesRefBySpawnTag(LocalHiveBornEggData.WillBeBornEggData.SpawnTag);
                
                if(CheckPointIsVaild(LocalEndPos, AgentProperties))
                {
                    Log("UScriptNeonAISpawnEggComponent.GiveBornEgg CheckPointValid Index=" + Index + " BornRetryCount=" + BornRetryCount);
                    break;
                }
                else
                {
                    Warning("UScriptNeonAISpawnEggComponent.GiveBornEgg CheckPointInvalid Index=" + Index + " BornRetryCount=" + BornRetryCount);
                }
            }
            NetMulticastGiveBornEgg(LocalStartPos, LocalScale3D, LocalEndPos, LocalHiveBornEggData.WillBeBornEggData);
        }
    }

    UFUNCTION(NetMulticast)
    void NetMulticastGiveBornEgg(FVector LocalStartPos, FVector LocalScale3D, FVector LocalEndPos, UScriptNeonAISpawnHiveEggData LaunchEggData)
    { 
        AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
        if (IsValid(LaunchEggData))
        {
            PendingLaunchEggDatas.Add(LaunchEggData);
        }
        if(IsValid(EyeData) && IsValid(LocalSpawnHiveActor))
        {
            FProjectileLaunchParams LaunchParams;
            LaunchParams.RegistryId = EyeData.EggRegistryId;
            LaunchParams.LaunchVelocity = EyeData.EggBornLaunchVelocity;
            LaunchParams.CustomExplodeDelay = 3;
            LaunchParams.UserData = this;

            TargetPoints.Add(LocalEndPos);
            
            LaunchParams.SpawnTransform = GetWorldTransform();

            FRotator LocalRotation = (LocalEndPos - LocalStartPos).Rotation();
            LaunchParams.SpawnTransform.SetLocation(LocalStartPos);
            LaunchParams.SpawnTransform.SetRotation(LocalRotation);
            LaunchParams.SpawnTransform.SetScale3D(LocalScale3D);

            if(LocalSpawnHiveActor.HasAuthority())
            {
                Log("UScriptNeonAISpawnEggComponent.NetMulticastGiveBornEgg Server SpawnTransform=" + LaunchParams.SpawnTransform.ToString() + " Name=" + GetName() + " HiveActor=" + LocalSpawnHiveActor.GetName());
                LocalSpawnHiveActor.ProjectileComponent.PredictLaunchGrenade(LaunchParams);
            }
            else
            {
                Log("UScriptNeonAISpawnEggComponent.NetMulticastGiveBornEgg Client SpawnTransform=" + LaunchParams.SpawnTransform.ToString() + " Name=" + GetName() + " HiveActor=" + LocalSpawnHiveActor.GetName());
            }
        }
    }

    void OnReceiveDamage(FNeonDamageResult&in Result, const FNeonDamageContext& DamageContext)
    {
        if(Heath > 0)
        {
            float32 LocalDamage = DamageContext.Damage;
            if(IsValid(EyeData))
            {
                for(const FScriptNeonAISpawnHiveDamageType& LocalDamageTypeCoefficient : EyeData.DamageTypeCoefficients)
                {
                    if(DamageContext.DamageTypeTag.MatchesAny(LocalDamageTypeCoefficient.DamageTypeContainer))
                    {
                        LocalDamage = LocalDamage * LocalDamageTypeCoefficient.DamageScale;
                    }
                }
            }
            Heath -= LocalDamage;
            Result.ActualDamage += LocalDamage;
            if (Heath <= 0)
            {
                SetExplode(true);
            }
        }
        Log("UScriptNeonAISpawnEggComponent.OnReceiveDamage EyeComponent=" + this + " Heath=" + Heath + " Damage=" + DamageContext.Damage);
    }

    UFUNCTION()
    void SetExplode(bool bLocalIsExplode)
    {
        UWorld World = GetWorld();
        bIsExplode = bLocalIsExplode;
        if(bLocalIsExplode)
        {
            if(!WillBeBornEggDatas.IsEmpty())
            {
                WillBeBornEggDatas.Reset();
            }
            SetCollisionEnabled(ECollisionEnabled::NoCollision);
            
            if(!IsNetMode(ENetMode::NM_DedicatedServer))
            {
                OnRep_RepNotifyExplode();
            }
            else
            {
                AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
                if(IsValid(LocalSpawnHiveActor))
                {
                    LocalSpawnHiveActor.RepNotifyExplodeComponent(this);//服务器直接通知爆了
                }
            }
        }
        else
        {
            SetCollisionEnabled(BackupCollisionEnabled);
        }
        Log("UScriptNeonAISpawnEggComponent.SetExplode bIsExplode=" + bIsExplode);
    }
    
    UFUNCTION()
    void OnRep_RepNotifyExplode()
    {
        SetCollisionEnabled(ECollisionEnabled::NoCollision);

        AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
        if(IsValid(LocalSpawnHiveActor))
        {
            LocalSpawnHiveActor.RepNotifyExplodeComponent(this);//客户端通知开始爆炸
            
            if(IsValid(FX_Explosion))
            {
                FVector SpawnLocation = GetWorldLocation();
                FRotator SpawnRotation = GetWorldRotation();
                Neon::SpawnNiagaraFXAtLocation(FX_Explosion, SpawnLocation, SpawnRotation);
            }
            if(LocalSpawnHiveActor.bUseSkelot)
            {

            }
            else
            {
                if(IsValid(LocalSpawnHiveActor.HiveSkeletalMesh))
                {
                    LocalSpawnHiveActor.HiveSkeletalMesh.SetMaterialByName(EyeMaterialSlotName, EyeNotVisibleMaterial);
                }
            }
            ShrinkEyeTime.Reset();
            float32 ShrinkBodyInterval = LocalSpawnHiveActor.ShrinkBodyInterval;
            ShrinkEyeTimerHandle = System::SetTimerByName(this, n"OnTickShrinkEyeTime", ShrinkBodyInterval, true);
            Log("UScriptNeonAISpawnEggComponent.OnTickShrinkEyeTime Start=" + ShrinkEyeTime.TimeMax);
        }
    }

    UFUNCTION()
    void OnTickShrinkEyeTime()
    {
        if(ShrinkEyeTime.IsVaild())
        {
            // Log("UScriptNeonAISpawnEggComponent.OnTickShrinkEyeTime Loop TimeMax=" + ShrinkEyeTime.TimeMax + " ShrinkMaterialParamName:" + ShrinkMaterialParamName);
            AScriptNeonAISpawnHiveActor LocalSpawnHiveActor = Cast<AScriptNeonAISpawnHiveActor>(GetOwner());
            if(IsValid(LocalSpawnHiveActor))
            {
                const float32 LocalPercent = ShrinkEyeTime.GetPercentClamp();
                Log("UScriptNeonAISpawnEggComponent.OnTickShrinkEyeTime Loop TimeMax=" + ShrinkEyeTime.TimeMax + " ShrinkMaterialParamName:" + ShrinkMaterialParamName + " LocalPercent:" + LocalPercent);
                if(LocalSpawnHiveActor.bUseSkelot)
                {
                    
                }
                else
                {
                    LocalSpawnHiveActor.HiveSkeletalMesh.SetScalarParameterValueOnMaterials(ShrinkMaterialParamName, LocalPercent);
                    LocalSpawnHiveActor.HiveSkeletalMesh.SetMorphTarget(ShrinkMorphTargetName, LocalPercent);
                }
            }
            
            ShrinkEyeTime.TickInc(ShrinkEyeTimerHandle);
        }  
        if(!ShrinkEyeTime.IsVaild())
        {
            System::ClearAndInvalidateTimerHandle(ShrinkEyeTimerHandle);
            Log("UScriptNeonAISpawnEggComponent.OnTickShrinkEyeTime Stop TimeMax=" + ShrinkEyeTime.TimeMax);
        }
    }
    
    
    UFUNCTION(BlueprintOverride)
    FBox GetBounds()
    {
        if(!IsValid(EyeData))
        {
            InitDatas();
        }
        FBox LocalBox;
        if(IsValid(EyeData))
        {
            FVector BoundMax = FVector(EyeData.EggBornRangeMax, EyeData.EggBornRangeMax, EyeData.EggBornRangeMax);
            LocalBox = FBox(-BoundMax, BoundMax);
        }
        return LocalBox;
    }

    UFUNCTION(BlueprintOverride)
    bool EncompassesPoint(FVector Point, float SphereRadius)
    { 
        if(!IsValid(EyeData))
        {
            InitDatas();
        }
        FVector BoundMax = FVector(EyeData.EggBornRangeMax, EyeData.EggBornRangeMax, EyeData.EggBornRangeMax);
        FBox LocalBox = FBox(-BoundMax, BoundMax);
        return LocalBox.IsInside(Point);
    }
}
