class ALakeWaterProcessor : ANeonAISceneDestroyable
{
    UPROPERTY(DefaultComponent, Attach = DefaultsRootSceneComponent)
    USceneComponent WeakPointScene;
    UPROPERTY(DefaultComponent, Attach = WeakPointScene)
    UBoxComponent WeakArea01;
    UPROPERTY(DefaultComponent, Attach = WeakArea01)
    UStaticMeshComponent WeakMesh01;
    UPROPERTY(DefaultComponent, Attach = WeakPointScene)
    UBoxComponent WeakArea02;
    UPROPERTY(DefaultComponent, Attach = WeakArea02)
    UStaticMeshComponent WeakMesh02;
    UPROPERTY(DefaultComponent, Attach = WeakPointScene)
    UBoxComponent WeakArea03;
    UPROPERTY(DefaultComponent, Attach = WeakArea03)
    UStaticMeshComponent WeakMesh03;

    UPROPERTY(EditAnywhere, Category="Neon|Config")
    FGameplayTagContainer  SkillTag;
    //减伤系数
    UPROPERTY(EditAnywhere, Category="Neon|Config")
    float32  DamageMitigation = 0;
    UPROPERTY(EditAnywhere, Category="Neon|Config")
    FGameplayTagContainer  GrenageTag;
    UPROPERTY(EditAnywhere, Category="Neon|Config")
    float GrenageMinDamage = 100;
    //生命值：三个破坏几个会爆炸
    UPROPERTY(EditAnywhere, Category="Neon|Config")
    int32 ExplosionTimes = 3;
    int32 ExplosionTime = 0;

    //标记弱点区域是否完好，负责表现和伤害判断
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_bIsArea01Safe)
    bool bIsArea01Safe = true;
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_bIsArea02Safe)
    bool bIsArea02Safe = true;
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated, ReplicatedUsing = OnRep_bIsArea03Safe)
    bool bIsArea03Safe = true;
    bool bIsDeviceSafe = true;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        ExplosionCall.AddUFunction(this,n"OnExplosionCall");
    }

    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(FNeonDamageContext DamageContext)
    {
        FNeonDamageResult Result;
        if (Neon::IsDedicatedServerOrStandalone(this) && HealthNow > 0 && bIsDeviceSafe)
        {
            if(GrenageTag.HasTag(DamageContext.DamageTypeTag) && DamageContext.Damage >= GrenageMinDamage)
            {//爆炸物攻击弱点
                JudgeIfExplosionInWeakArea(DamageContext.DamageCauserExtendInfo.CauserOrigin);
            }
            else if(SkillTag.HasTag(DamageContext.DamageTypeTag))
            {//大招直击湖水处理器
                FGameplayTagContainer sss =  SkillTag.GetGameplayTagParents();
                float32 LocalDamage = DamageContext.Damage;
                if(DamageContext.CommonDamageInfo.AttackLevel <= ArmorLevel)
                {
                    LocalDamage = LocalDamage * DamageMitigation;
                }
                HealthNow -= (LocalDamage);
                Result.ActualDamage = LocalDamage;
                if (HealthNow < 0)
                {
                    bIsDeviceSafe = false;
                    Result.bWasFatal = true;
                    DeviceExplosion();
                }
            }
            else
            {
                Result.ActualDamage = 0;
                Result.bDamageBlocked = true;
            }
        }
        return Result;
    }

    UFUNCTION(BlueprintOverride)
    bool IsBodyPartCanBePenetrate(int HitLevel, FName BoneName)
    {
        return HitLevel >= ArmorLevel;
    }
    

    //判断在弱点区域爆炸
    void JudgeIfExplosionInWeakArea(FVector ExplosionPosition)
    {
        if(JudgePointInBox(ExplosionPosition, WeakArea01) && bIsArea01Safe)
        {
            UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: Hit Area01 Net:{GetWorld().GetNetMode()}");
            bIsArea01Safe = false;
            OnRep_bIsArea01Safe();
            AddExplosionTime();
        }
        else if(JudgePointInBox(ExplosionPosition, WeakArea02) && bIsArea02Safe)
        {
            UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: Hit Area02 Net:{GetWorld().GetNetMode()}");
            bIsArea02Safe = false;
            OnRep_bIsArea02Safe();
            AddExplosionTime();
        }
        else if(JudgePointInBox(ExplosionPosition, WeakArea03) && bIsArea03Safe)
        {
            UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: Hit Area03 Net:{GetWorld().GetNetMode()}");
            bIsArea03Safe = false;
            OnRep_bIsArea03Safe();
            AddExplosionTime();
        }
    }

    //装置被摧毁
    void DeviceExplosion()
    {
        UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: DeviceExplosion Net:{GetWorld().GetNetMode()}");
        bIsArea01Safe = false;
        bIsArea02Safe = false;
        bIsArea03Safe = false;
        UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
        MessageSubsystem.BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_KillSceneDestroyable, FTaskMessageStruct());
        OnSetExplosion(false);
    }

    //装置的弱点值改变
    void AddExplosionTime()
    {
        ExplosionTime++;
        if(ExplosionTime == ExplosionTimes)
        {
            DeviceExplosion();
        }
    }

    //彻底摧毁的表现
    UFUNCTION()
    void OnExplosionCall(bool bIsExplosion)
    {
        UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: OnExplosionCall Net:{GetWorld().GetNetMode()}");
    }

    //一号管道被摧毁的表现
    UFUNCTION()
    void OnRep_bIsArea01Safe()
    {
        if(Neon::IsClientOrStandalone(this) && (!bIsArea01Safe))
        {
            UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: Hit Area01 Effect Net:{GetWorld().GetNetMode()}");
        }
    }

    //二号管道被摧毁的表现
    UFUNCTION()
    void OnRep_bIsArea02Safe()
    {
        if(Neon::IsClientOrStandalone(this) && (!bIsArea02Safe))
        {
            UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: Hit Area02 Effect Net:{GetWorld().GetNetMode()}");
        }
    }

    //三号管道被摧毁的表现  
    UFUNCTION()
    void OnRep_bIsArea03Safe()
    {
        if(Neon::IsClientOrStandalone(this) && (!bIsArea03Safe))
        {
            UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: Hit Area03 Effect Net:{GetWorld().GetNetMode()}");
        }
    }


    //判断一点是否在一个盒体区域内
    bool JudgePointInBox(FVector ExplosionPosition, UBoxComponent BoxCom)
    {
        FVector BoxArea = BoxCom.GetScaledBoxExtent();
        FVector LocalPosition = BoxCom.GetWorldTransform().InverseTransformPosition(ExplosionPosition);
        if (Math::Abs(LocalPosition.X) <= BoxArea.X && Math::Abs(LocalPosition.Y) <= BoxArea.Y && Math::Abs(LocalPosition.Z) <= BoxArea.Z)
        {
            return true;
        }
        return false;
    }
};