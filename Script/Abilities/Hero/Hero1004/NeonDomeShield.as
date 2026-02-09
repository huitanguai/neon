// Add ignore actor to previewcomponent.
class ANeonDomeShield : ANeonBarrier
{
    /* ==== 组件 ==== */
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent RootComp;
    
    UPROPERTY(DefaultComponent, Attach = RootComp)
    UStaticMeshComponent OneSideSphere;
    default OneSideSphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
    default OneSideSphere.SetCollisionResponseToChannel(ECollisionChannel::NeonAIPawn, ECollisionResponse::ECR_Block);
    default OneSideSphere.SetRelativeLocation(FVector(0, 0, -165));
    default OneSideSphere.CanCharacterStepUpOn = ECanBeCharacterBase::ECB_No;
    FWalkableSlopeOverride WalkableSlope_Unwalkable;
    default WalkableSlope_Unwalkable.WalkableSlopeBehavior = EWalkableSlopeBehavior::WalkableSlope_Unwalkable;
    default OneSideSphere.SetWalkableSlopeOverride(WalkableSlope_Unwalkable);

    UPROPERTY(EditDefaultsOnly, Category=DomeShield)
    FVector InitScale = FVector::ZeroVector;
    UPROPERTY(EditDefaultsOnly, Category=DomeShield)
    FVector TargetScale = FVector(15.f, 15.f, 15.f);
    UPROPERTY(EditDefaultsOnly, Category=DomeShield)
    float ExpansionTime = 2.f;
    UPROPERTY(EditDefaultsOnly, Category=DomeShield|Detect)
    float DetectInterval = 0.05f;
    UPROPERTY(EditDefaultsOnly, Category=DomeShield|Detect)
    float ShellThickness = 80.f;
    UPROPERTY(EditDefaultsOnly, Category=DomeShield|Detect)
    float LaunchStrength = 1200.f;
    UPROPERTY(EditDefaultsOnly, Category=DomeShield|Detect)
    float LaunchUpStrength = 200.f;
    UPROPERTY(EditDefaultsOnly, Category=DomeShield|Detect)
    TArray<EObjectTypeQuery> DetectObjectTypes;
    default DetectObjectTypes.AddUnique(EObjectTypeQuery::NeonAIPawn);

    UPROPERTY(EditDefaultsOnly, Category=DomeShield|Effect)
    UNiagaraSystem ExpansionEffect;

    UNiagaraComponent ExpansionNiagaraComp;
    
    FTimerHandle DetectTimerHandle;
    float PrevDetectRadius = 0.f;
    float TimePassed = 0.f;
    bool bIsExpanding = false;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
        Expansion();
        if (IsValid(ExpansionEffect) && GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            ExpansionNiagaraComp = Niagara::SpawnSystemAtLocation(ExpansionEffect, GetActorLocation(), FRotator::ZeroRotator);
            ExpansionNiagaraComp.SetWorldScale3D(FVector(2.f, 2.f, 2.f));
        }
	}
        
    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        if (IsValid(ExpansionNiagaraComp))
        {
            ExpansionNiagaraComp.DestroyComponent();
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if (bIsExpanding)
        {
            TimePassed += DeltaSeconds;
            float Alpha = Math::Clamp(TimePassed / ExpansionTime, 0.f, 1.f);
            FVector NewScale = Math::Lerp(InitScale, TargetScale, Alpha);
            System::DrawDebugSphere(GetActorLocation(), 100.f * NewScale.X, 12, FLinearColor::Green, 0.1, 1);

            OneSideSphere.SetWorldScale3D(NewScale);
            if (Alpha >= 1.f)
            {
                SetActorTickEnabled(false);
                DetectAndKick();
                bIsExpanding = false;
                StopDetectTimer();
            }
        }

        System::DrawDebugSphere(GetActorLocation(), 1500.f, 12, FLinearColor::Green, 0.1, 1);
    }

    // 扩大中！此时挤开附近的人！
    UFUNCTION()
    void Expansion()
    {
        OneSideSphere.SetWorldScale3D(InitScale);
        SetActorTickEnabled(true);
        TimePassed = 0.f;
        bIsExpanding = true;
        PrevDetectRadius = 0.f;
        StartDetectTimer();
    }

    UFUNCTION()
    void StartDetectTimer()
    {
        if (!HasAuthority() || DetectInterval <= 0.f)
        {
            return;
        }
        System::ClearAndInvalidateTimerHandle(DetectTimerHandle);
        DetectTimerHandle = System::SetTimerByName(this, n"DetectAndKick", DetectInterval, true);
    }

    UFUNCTION()
    void StopDetectTimer()
    {
        if (System::TimerExistsHandle(DetectTimerHandle))
        {
            System::ClearAndInvalidateTimerHandle(DetectTimerHandle);
        }
    }

    UFUNCTION()
    float GetCurrentShieldRadius()
    {
        FBoxSphereBounds Bounds = OneSideSphere.GetBounds();
        return Bounds.SphereRadius;
    }

    UFUNCTION()
    void DetectAndKick()
    {
        DetectAndKick_Internal(PrevDetectRadius, GetCurrentShieldRadius());
    }

    UFUNCTION()
    void DetectAndKick_Internal(float StartRadius, float EndRadius)
    {
        float CurrRadius = EndRadius;
        if (CurrRadius <= 0.f)
        {
            PrevDetectRadius = CurrRadius;
            return;
        }

        FVector Center = OneSideSphere.GetWorldLocation();
        TArray<AActor> OverlapActors;
        TArray<AActor> IgnoreActors;
        IgnoreActors.Add(this);
        System::SphereOverlapActors(Center, CurrRadius, DetectObjectTypes, ANeonCharacterBase, IgnoreActors, OverlapActors);

        if (OverlapActors.IsEmpty())
        {
            PrevDetectRadius = CurrRadius;
            return;
        }

        float MinRadius = Math::Max(0.f, StartRadius - ShellThickness);
        for (auto Actor : OverlapActors)
        {
            ANeonCharacterBase Target = Cast<ANeonCharacterBase>(Actor);
            if (!IsValid(Target) || !Target.IsAlive())
            {
                continue;
            }

            float Dist = Target.GetActorLocation().Distance(Center);
            if (Dist < MinRadius)
            {
                continue;
            }

            FVector Dir = Target.GetActorLocation() - Center;
            Dir.Z = 0.f;
            Dir = Dir.GetSafeNormal();
            FVector LaunchVelocity = Dir * LaunchStrength + FVector(0.f, 0.f, LaunchUpStrength);
            Target.LaunchCharacter(LaunchVelocity, false, false);
        }

        Print("Num:" + OverlapActors.Num());

        PrevDetectRadius = CurrRadius;
    }

    // 有角色进来，就要处理武器和预瞄。膨胀期间有怪物进来，就要推开。展开完成如果是里面的怪物，那么还可以走出去。Mesh是一个壳
    // Change to the mesh
    // 怪物走出去之后，走不回来了 需要一个Mesh
    // 角色走出去之后，需要恢复武器射击接口
}
