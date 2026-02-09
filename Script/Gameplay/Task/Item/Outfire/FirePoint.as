//
enum EFirePointState
{
    Inactive,       // 没着火
    Burn,           // 着火
    Cooling,        // 冷却中
    Out             // 熄灭
}

//
UCLASS()
class AFirePoint_AS : AFirePointBase
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent SceneRoot;

//#region Fire param

    // 起火点的生命值，被冷却枪攻击会降低，降到零火焰熄灭
    UPROPERTY(Replicated, Category = "Config", DisplayName = "最大起火值")
    float32 MaxLife = 100;

    UPROPERTY(Replicated, Category = "Config", DisplayName = "初始起火值")
    float32 StartLife = 50;

    float32 Life;

    UPROPERTY(DefaultComponent, BlueprintReadWrite)
    UStaticMeshComponent Point;

    EFirePointState State = EFirePointState::Inactive;

    // 上次被攻击的时间，用于计算冷却时间
    float32 LastDamageTime = 0.f;

    // 冷却时间，被攻击后需要等待多久才能再次着火
    UPROPERTY(Replicated, Category = "Config", DisplayName = "复燃冷却时间")
    float32 CoolingTime = 5.f;

    // 起火值恢复速度
    UPROPERTY(Replicated, Category = "Config", DisplayName = "起火值恢复速度")
    float32 CureVelocity = 5;
//#endregion

//#region Niagara
    UPROPERTY()
    UNiagaraComponent FireEffect = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Config", DisplayName = "火焰特效资源")
	TSoftObjectPtr<UNiagaraSystem> FireEffectAsset;

    UPROPERTY(EditAnywhere,Replicated,Category="Config | NiagaraEffect")
    float32 LifeTime = 10.0f;

    UPROPERTY(EditAnywhere,Replicated,Category="Config | NiagaraEffect")
    float32 Scale = 1.0f;
    
    UPROPERTY(EditAnywhere,Replicated,Category="Config | NiagaraEffect")
    float32 Translucency = 1.0f;
//#endregion

//#regionw
    AFirePointManager_AS FirePointManager;

    UPROPERTY(DefaultComponent)
    UNeonTaskItemActorComponent Buoy;

    // UPROPERTY(DefaultComponent)
    // USphereComponent CollisionSphere;

#if EDITORONLY_DATA
	/** 编辑器编辑图标 */
    UPROPERTY(DefaultComponent, AttachSocket = SceneComponent)
    UBillboardComponent BillboardComponent;
#endif
//#endregion

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetActorTickInterval(1.f);
        bool bIsInClient = Neon::IsClientOrStandalone(this);
        if(bIsInClient)
        {
            UpdateBuoyShow();
        }
        //SetupCollisionSphere();
        //FireEffect.SetActive(false);
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float32 DeltaSeconds)
    {
        if(!HasAuthority()) return;

        // 随时间恢复生命值
        if(State == EFirePointState::Burn && GetWorld().GetTimeSeconds() - LastDamageTime > CoolingTime &&  Life < MaxLife)
        {
            Life += DeltaSeconds * CureVelocity;
            Print(f"{ this } {Life}");
            if(Life > MaxLife)
            {
                Life = MaxLife;
            }
        }
    }

    void FireBurn()
    {
        State = EFirePointState::Burn;
        Life = StartLife;
        LastDamageTime = GetWorld().GetTimeSeconds() - CoolingTime;
        //美术表现、UI、交互模块
        // FireEffect.SetVisibility(true);
        // FireEffect.Activate(true);

// #region Niagara
        if(HasAuthority()) return;
        if(IsValid(FireEffect))
        {
            FireEffect.Activate(true);
        }
        else
        {
            UNiagaraSystem NS = Cast<UNiagaraSystem>(FireEffectAsset.ToSoftObjectPath().TryLoad());
            if (IsValid(NS))
            {
                FireEffect = Niagara::SpawnSystemAttached(NS, GetRootComponent(), FName("SceneRoot"), FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
                if (!IsValid(FireEffect))
                {
                    Print(f"{ this }FireBurn: Niagara invalid!");
                }
                else
                {
                    Print(f"{ this }FireBurn: Niagara active!");
                }
            }
        }
// #endregion Niagara
    }

    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(const FNeonDamageContext& DamageContext)
    {
        FNeonDamageResult DamageResult;
        if(!HasAuthority()) return DamageResult;
        if(State != EFirePointState::Burn) return DamageResult;

        Life -= DamageContext.Damage;
        LastDamageTime = GetWorld().GetTimeSeconds();
        if(Life < 0.f)
        {
            Life = 0.f;
            FireOut();
        }
        Print(f"{ this }Under attack! Left life {Life}");

        return DamageResult;
    }

    UFUNCTION(NetMulticast)
    void FireOut()
    {
        if(State != EFirePointState::Burn) return;
        State = EFirePointState::Out;
        FirePointManager.OnFirePointOut(this);

// #region Niagara
        if(HasAuthority()) return;
        if(IsValid(FireEffect))
        {
            Print(f"{ this }FireOut: Niagara deactive!");
            FireEffect.Deactivate();
        }
        else
        {
            Print(f"{ this }FireOut: Niagara invalid!");
        }
// #endregion Niagara
    }

    void UpdateBuoyShow()
    {
        {  
            SetBuoyShow(true);
        }
    }

    void SetBuoyShow(bool bValue)
    {
        FString ActorName = Neon::GetActorName(this);
        if(bValue)
        {
            TaskUtil::AddBuoyActor(ActorName,Cast<AActor>(this));
        }
        else
        {
            TaskUtil::RemoveBuoyActor(ActorName);
        }
    }
}