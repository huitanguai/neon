struct FWeatherWeaponBulletContext
{
    TWeakObjectPtr<AWeatherInteractDevice_AS> WeatherDevice = nullptr;
    FVector Direction;
    
    FWeatherWeaponBulletContext(TWeakObjectPtr<AWeatherInteractDevice_AS> InDevice, FVector InDirection)
    {
        WeatherDevice = InDevice;
        Direction = InDirection;
    }
}

struct FWeatherWeaponBulletMessage
{
    TArray<int32> IntParams;
    TWeakObjectPtr<AWeatherWeaponBullet_AS> Bullet = nullptr;
}

UCLASS()
class AWeatherWeaponBullet_AS : AActor
{
    private UProjectileMovementComponent ProjectileMovementComp = nullptr;
    private UStaticMeshComponent BulletMesh = nullptr;
    private UNiagaraParamComponent_AS NiagaraParamComp = nullptr;
    private UInteractReceiveDataComponent_AS InteractReceiveDataComp = nullptr;

    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="爆炸特效"))
    private TSoftObjectPtr<UNiagaraSystem> ExplodeNS;
    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="爆炸特效参数"))
    InteractNiagaraParam::FNSParamFrame ExplodeNSParam;
    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="爆炸延时"))
    private float ExplodeDelay = 0.2;
    UPROPERTY(EditAnywhere, Category = "Config", meta=(DisplayName="销毁延时"))
    private float DestroyDelay = 10.f;

    private FWeatherWeaponBulletContext BulletContext; 

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        ProjectileMovementComp = GetComponent(UProjectileMovementComponent, n"ProjectileMovement");
        BulletMesh = GetComponent(UStaticMeshComponent, n"BulletMesh");
        NiagaraParamComp = GetComponent(UNiagaraParamComponent_AS, n"NiagaraParamComponent_AS");
        InteractReceiveDataComp = GetComponent(UInteractReceiveDataComponent_AS, n"InteractReceiveDataComponent_AS");
        if(IsValid(InteractReceiveDataComp))
            InteractReceiveDataComp.OnInteractReceiveDataEvent.AddUFunction(this, n"ReceiveData");
    }

    UFUNCTION()
    void ReceiveData(FInteractDeviceData InData)
    {
        if(InData.IntArr[0] == 1)
        {
            System::SetTimer(this, "Explode", ExplodeDelay, false);
        }
    }

    private bool NormalCheck(FString FuncName)
    {
        if(!IsValid(ProjectileMovementComp))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherWeaponBullet_AS::NormalCheck: ProjectileMovementComp is null");
            return false;
        }

        if(!IsValid(BulletMesh))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherWeaponBullet_AS::NormalCheck: BulletMesh is null");
            return false;
        }

        if(!IsValid(NiagaraParamComp))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherWeaponBullet_AS::NormalCheck: NiagaraParamComp is null");
            return false;
        }

        if(!IsValid(InteractReceiveDataComp))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherWeaponBullet_AS::NormalCheck: InteractReceiveDataComp is null");
            return false;
        }

        return true;
    }

    void Fire(const FWeatherWeaponBulletContext& InContext)
    {
        if(!NormalCheck("Fire"))
            return;

        BulletContext = InContext;

        const FVector N = InContext.Direction.GetSafeNormal();
        ProjectileMovementComp.Velocity = N * ProjectileMovementComp.InitialSpeed;
        ProjectileMovementComp.Activate(true);

        AWeatherInteractDevice_AS WeatherDevice = BulletContext.WeatherDevice.Get();
        if(!IsValid(WeatherDevice))
            return;

        FInteractDeviceData SendData;
        SendData.IntArr.Add(1);
        InteractDeviceUtil::GetDeviceComponentByPlayerUID(WeatherDevice.TriggerData.InteractPlayerUID).SendInteractDeviceData(this, SendData, ESendDataRPCType::Multicast);
    }

    UFUNCTION()
    private void Explode()
    {
        if(!NormalCheck("Explode"))
            return;

        //客户端爆炸表现
        if(Neon::IsClientOrStandalone(this))
        {
            FLoadData LoadData;
            LoadData.Object = this;
            LoadData.CallBackName = n"OnExplodeNSLoadedHandle";
            InteractDeviceUtil::LoadAssetBySoftPtr(ExplodeNS, LoadData);
        }

        //服务器改变天气
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            ApplyImpulse_Server();

            AWeatherInteractDevice_AS WeatherDevice = BulletContext.WeatherDevice.Get();
            if(!IsValid(WeatherDevice))
                return;

            UWeatherInteractDeviceConfig WeatherDACfg = WeatherDevice.GetWeatherConfig();
            if(!IsValid(WeatherDACfg))
                return;
            
            ChangeWeatherByCode_Server(WeatherDevice.GetCurrentWeatherCode(), WeatherDACfg.WeatherOperatorDataArr, WeatherDevice.GetActiveWeatherCodes());
        }
    }

    UFUNCTION()
    private void OnExplodeNSLoadedHandle(UObject LoadedObject)
    {
        if(!IsValid(LoadedObject) || !NormalCheck("OnExplodeNSLoadedHandle"))
            return;
        
        UNiagaraSystem NS = Cast<UNiagaraSystem>(LoadedObject);
        if (!IsValid(NS))
            return;

        UNiagaraComponent ExplodeNSComp = Niagara::SpawnSystemAtLocation(NS, GetActorLocation(), GetActorRotation(), GetActorScale3D());
        NiagaraParamComp.ApplyConfigToComp(ExplodeNSComp, ExplodeNSParam);
        
        ProjectileMovementComp.SetActive(false);
        BulletMesh.SetHiddenInGame(true);

        System::SetTimer(this, "BulletDestroy", DestroyDelay, false);
    }

    /** 根据天气码改变天气 */
    private void ChangeWeatherByCode_Server(uint64 InWeatherCode, const TArray<FWeatherOperatorData>& InWeatherOperatorDatas, const TArray<uint64>& InActiveWeatherCodes)
    {
        if(!Neon::IsDedicatedServerOrStandalone(this) || !NormalCheck("ChangeWeather_Server") || !BulletContext.WeatherDevice.IsValid())
            return;

        int32 Index = InActiveWeatherCodes.FindIndex(InWeatherCode);
        if(!InWeatherOperatorDatas.IsValidIndex(Index))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"AWeatherInteractDevice_AS::ChangeWeather_Server InValid Index:{Index} WeatherOperatorDataArr.Num():{InWeatherOperatorDatas.Num()}");
            return;
        }
        
        SetWeatherActorState_Server(InWeatherOperatorDatas[Index].State);
    }

    /** 设置天气对象状态 */
    private void SetWeatherActorState_Server(ETaskItemState InState)
    {
        if(!Neon::IsDedicatedServerOrStandalone(this) && !BulletContext.WeatherDevice.IsValid())
            return;

        const TArray<TWeakObjectPtr<AWeatherActorBase_AS>>& WeatherActors = BulletContext.WeatherDevice.Get().GetWeatherActors();

        for(auto& WeatherActorPtr : WeatherActors)
        {
            AWeatherActorBase_AS WeatherActor = WeatherActorPtr.IsValid() ? WeatherActorPtr.Get() : nullptr;
            if(IsValid(WeatherActor))
                WeatherActor.SetTaskItemState(InState);
        }
    }

    /** 应用发射冲量到玩家 */
    private void ApplyImpulse_Server()
    {
        if(!NormalCheck("ApplyImpulse_Server"))
            return;

        AWeatherInteractDevice_AS WeatherDevice = BulletContext.WeatherDevice.Get();
        if(!IsValid(WeatherDevice))
            return;

        UWeatherInteractDeviceConfig WeatherDACfg = WeatherDevice.GetWeatherConfig();
        if(!IsValid(WeatherDACfg))
            return;

        int32 NumControllers = Gameplay::GetNumPlayerStates();
        for(int32 Index = 0; Index < NumControllers; Index++)
        {
            ALyraPlayerState PS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(Index));
            if(!IsValid(PS))
                continue;

            ACharacter Character = Cast<ACharacter>(PS.GetPawn());
            if(!IsValid(Character))
                continue;

            float Dis = Character.GetActorLocation().Distance(GetActorLocation());
            if(Dis > WeatherDACfg.ApplyImpulseRidus_Aim * 100)
                continue;

            //ZYY TODO: 冲击波
            // FNeonDamageContext DamageContext;
            // FNeonCommonDamageConfig CommonDamageConfig;
            // FDamageCauserExtendInfo DamageCauserExtendInfo; 
            // DamageContext.Damage = 0.f;
            // DamageContext.DamageTypeTag = GameplayTags::Damage_Hero_Grenade_Default_Inner;
            // DamageContext.CommonDamageInfo.AttackLevel = 1.f;
            // DamageContext.Instigator = this;
            // DamageContext.DamageCauser = this;
            // CommonDamageConfig.AttackImpulse = WeatherDACfg.ImpulseValue_Aim;
            // DamageContext.CommonDamageInfo = CommonDamageConfig;
            // DamageCauserExtendInfo.CauserOrigin = GetActorLocation();
            // DamageContext.DamageCauserExtendInfo = DamageCauserExtendInfo;
            // UNeonHitCommon::ApplyDamage(Character, DamageContext);
        }
    }

    UFUNCTION()
    private void BulletDestroy()
    {
        DestroyActor();
    }
}