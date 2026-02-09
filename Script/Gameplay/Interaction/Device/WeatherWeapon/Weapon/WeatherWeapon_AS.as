enum EWeatherWeaponState
{
    None,
    Loading,
    Aimimg,
    Start
}

struct FWeatherWeaponContext
{
    TWeakObjectPtr<AWeatherInteractDevice_AS> WeatherDevice = nullptr;

    FWeatherWeaponContext(AWeatherInteractDevice_AS InDevice)
    {
        WeatherDevice = InDevice;
    }
}

UCLASS()
class AWeatherWeapon_AS : ANeonTaskItemActorBase
{
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated)
    EWeatherWeaponState WeaponState = EWeatherWeaponState::None;
    UPROPERTY(BlueprintReadOnly, NotVisible, Replicated)
    FVector2D AimingPosition = FVector2D(0.f, 0.5f);    //0 <= X,Y <= 1

    private UStaticMeshComponent SM_POI_L_WeatherWeapon_A_009 = nullptr;
    private USkeletalMeshComponent SKM_WeatherWeapon_A = nullptr;
    private USceneComponent FireLocation = nullptr;
    private ALevelSequenceActor SequenceActor = nullptr;
    private UNiagaraComponent AddCoreEngrgyNSComp = nullptr;
    private UNiagaraComponent LightRingNSComp = nullptr;
    private UNiagaraParamComponent_AS NiagaraParamComp = nullptr;

    private FWeatherWeaponContext Context;

    UPROPERTY(EditAnywhere, Category = "Config")
    private UWeatherWeaponConfig DACfg = nullptr;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SKM_WeatherWeapon_A = GetComponent(USkeletalMeshComponent, n"SKM_WeatherWeapon_A");
        SM_POI_L_WeatherWeapon_A_009 = GetComponent(UStaticMeshComponent, n"SM_POI_L_WeatherWeapon_A_009");
        FireLocation = GetComponent(USceneComponent, n"FireLocation");
        NiagaraParamComp = GetComponent(UNiagaraParamComponent_AS, n"NiagaraParamComponent_AS");
    }

    /** 常规检测 */
    private bool NormalCheck(FString FuncName)
    {
        if(!IsValid(DACfg))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherWeapon_AS::NormalCheck: DACfg is null");
            return false;
        }

        if(!IsValid(SKM_WeatherWeapon_A))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherWeapon_AS::NormalCheck: SKM_WeatherWeapon_A is null");
            return false;
        }

        if(!IsValid(SM_POI_L_WeatherWeapon_A_009))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherWeapon_AS::NormalCheck: SM_POI_L_WeatherWeapon_A_009 is null");
            return false;
        }

        if(!IsValid(NiagaraParamComp))
        {
            UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, FuncName + f" AWeatherWeapon_AS::NormalCheck: NiagaraParamComp is null");
            return false;
        }

        return true;
    }

    /** 开始开火 */
    void StartFire(FWeatherWeaponContext InContext)
    {
        if(!NormalCheck("StartFire"))
            return;

        Context = InContext;

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AWeatherWeapon_AS::StartFire NetMode:{GetWorld().GetNetMode()}");

        //客户端发射表演
        if(Neon::IsClientOrStandalone(this))
        {
            FLoadData CoreEngrgyLoadData;
            CoreEngrgyLoadData.Object = this;
            CoreEngrgyLoadData.CallBackName = n"OnAddCoreEngrgyLoadedAndPlay";
            InteractDeviceUtil::LoadAssetBySoftPtr(DACfg.AddCoreEngrgy, CoreEngrgyLoadData);

            FLoadData LightRingLoadData;
            LightRingLoadData.Object = this;
            LightRingLoadData.CallBackName = n"OnLightRingLoadedAndPlay";
            InteractDeviceUtil::LoadAssetBySoftPtr(DACfg.LightRing, LightRingLoadData);

            FLoadData LSLoadData;
            LSLoadData.Object = this;
            LSLoadData.CallBackName = n"OnLevelSequenceLoadedAndPlay";
            InteractDeviceUtil::LoadAssetBySoftPtr(DACfg.WeatherWeaponLevelSequence, LSLoadData);
        }
        
        System::SetTimer(this, "OnBulletFire", DACfg.FireDelay, false);
    }

    /** 关卡序列加载 */
    UFUNCTION()
    private void OnLevelSequenceLoadedAndPlay(UObject LoadedObject)
    {
        if(!IsValid(LoadedObject))
            return;

        ULevelSequence Event = Cast<ULevelSequence>(LoadedObject);
        if (!IsValid(Event))
            return;
        
        if(IsValid(SequenceActor))
            SequenceActor.DestroyActor();

        FMovieSceneSequencePlaybackSettings Settings;
        Settings.bAutoPlay = false;
        ULevelSequencePlayer SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(Event, Settings, SequenceActor);
        if (!IsValid(SequencePlayer) || !IsValid(SequenceActor))
            return;

        SequenceActor.SetActorTransform(DACfg.LevelSequenceTransform);
        SequencePlayer.OnFinished.AddUFunction(this, n"OnLevelSequenceFinish");
        SequencePlayer.Play();
    }

    /** 关卡序列播放结束 */
    UFUNCTION()
    private void OnLevelSequenceFinish()
    {
        if(IsValid(SequenceActor))
            SequenceActor.DestroyActor();
    }

    /** 核心充能特效加载 */
    UFUNCTION()
    private void OnAddCoreEngrgyLoadedAndPlay(UObject LoadedObject)
    {
        if(!NormalCheck("OnAddCoreEngrgyLoadedAndPlay"))
            return;

        UNiagaraSystem NS = Cast<UNiagaraSystem>(LoadedObject);
        if (!IsValid(NS))
            return;

        AddCoreEngrgyNSComp = Niagara::SpawnSystemAttached(
            NS, SKM_WeatherWeapon_A, DACfg.AddCoreEngrgyAttachParam.AttachSocketName, DACfg.AddCoreEngrgyAttachParam.Transform.GetLocation(), 
            DACfg.AddCoreEngrgyAttachParam.Transform.Rotator(), EAttachLocation::KeepRelativeOffset, true);
        NiagaraParamComp.ApplyConfigToComp(AddCoreEngrgyNSComp, DACfg.AddCoreEngrgyNSParam);
    }

    /** 大环充能特效加载 */
    UFUNCTION()
    private void OnLightRingLoadedAndPlay(UObject LoadedObject)
    {
        if(!NormalCheck("OnLightRingLoadedAndPlay"))
            return;

        UNiagaraSystem NS = Cast<UNiagaraSystem>(LoadedObject);
        if (!IsValid(NS))
            return;
        
        LightRingNSComp = Niagara::SpawnSystemAttached(
            NS, SKM_WeatherWeapon_A, DACfg.LightRingAttachParam.AttachSocketName, DACfg.LightRingAttachParam.Transform.GetLocation(), 
            DACfg.LightRingAttachParam.Transform.Rotator(), EAttachLocation::KeepRelativeOffset, true);
        NiagaraParamComp.ApplyConfigToComp(LightRingNSComp, DACfg.LightRingNSParam);
    }

    /** 子弹发射 */
    UFUNCTION()
    private void OnBulletFire()
    {
        if(!NormalCheck("OnBulletFire"))
            return;

        UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"AWeatherWeapon_AS::OnBulletFire NetMode:{GetWorld().GetNetMode()}");

        //客户端销毁表演
        if(Neon::IsClientOrStandalone(this))
        {
            if(DACfg.AddCoreEngrgyDeactiveDelay <= 0)
                DeactiveAddCoreEngrgyNS();
            else
                System::SetTimer(this, "DeactiveAddCoreEngrgyNS", DACfg.AddCoreEngrgyDeactiveDelay, false);

            if(DACfg.LightRingDeactiveDelay <= 0)
                DeactiveLightRingNS();
            else
                System::SetTimer(this, "DeactiveLightRingNS", DACfg.LightRingDeactiveDelay, false);
        }

        //服务器创建子弹发射
        if(Neon::IsDedicatedServerOrStandalone(this) && IsValid(SM_POI_L_WeatherWeapon_A_009) && Context.WeatherDevice.IsValid())
        {
            AWeatherInteractDevice_AS WeatherDevice = Context.WeatherDevice.Get();
            FVector Location = SM_POI_L_WeatherWeapon_A_009.GetWorldLocation();
            FRotator Rotation = SM_POI_L_WeatherWeapon_A_009.GetWorldRotation();
            AWeatherWeaponBullet_AS Bullet = SpawnActor(DACfg.BulletClass, Location, Rotation);
            if(IsValid(Bullet) && IsValid(WeatherDevice))
            {
                FWeatherWeaponBulletContext BulletContext(WeatherDevice, FireLocation.GetForwardVector());
                Bullet.Fire(BulletContext);
            }
        }
    }

    UFUNCTION()
    private void DeactiveAddCoreEngrgyNS()
    {
        if(IsValid(AddCoreEngrgyNSComp))
        {
            AddCoreEngrgyNSComp.Deactivate();
            AddCoreEngrgyNSComp = nullptr;
        }
    }

    UFUNCTION()
    private void DeactiveLightRingNS()
    {
        if(IsValid(LightRingNSComp))
        {
            LightRingNSComp.Deactivate();
            LightRingNSComp = nullptr;
        }
    }
}