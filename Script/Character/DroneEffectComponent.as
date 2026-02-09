struct FDroneEffectSet
{    
    USkeletalMeshComponent ReferecedDroneMesh;

    bool bExplodeOnEnd = true;
    
    UPROPERTY()
    UWidgetComponent LockWidget;
    
    UPROPERTY()
    UNiagaraComponent TrailEffect;
    
    UPROPERTY()
    UNiagaraComponent CircleEffect;
    
    UPROPERTY()
    UNiagaraComponent BeamEffect;

    UPROPERTY()
    FVector CircleSpawnLocation;

    UPROPERTY()
    FRotator CircleSpawnRotation;

    FName AttachSocketName;


    TArray<USceneComponent> GetVisibleComponents() const
    {
        TArray<USceneComponent> Comps;
        if(LockWidget != nullptr) Comps.Add(LockWidget);
        if(TrailEffect != nullptr) Comps.Add(TrailEffect);
        if(CircleEffect != nullptr) Comps.Add(CircleEffect);
        if(BeamEffect != nullptr) Comps.Add(BeamEffect);
        return Comps;
    }
};

// Hero 1003 drone niagara and widget component, the owner should be character
// The drone mesh is set in blueprint BeginPlay
class UDroneEffectComponent : UReplicatedActorComponent
{
    // default SetIsReplicated(true);

    // Explicit root component
    UPROPERTY(DefaultComponent, RootComponent)
    protected USceneComponent SceneRoot;

    // Niagara System
    UPROPERTY(EditDefaultsOnly)
    UNiagaraSystem CircleSystem1;
    UPROPERTY(EditDefaultsOnly)
    UNiagaraSystem CircleSystem2;
    UPROPERTY(EditDefaultsOnly)
    UNiagaraSystem BeamSystem;
    UPROPERTY(EditDefaultsOnly)
    UNiagaraSystem TrailSystem1;
    UPROPERTY(EditDefaultsOnly)
    UNiagaraSystem TrailSystem2;
    UPROPERTY(EditDefaultsOnly)
    UNiagaraSystem ExplosionSystem;

    // Widget
    UPROPERTY(EditDefaultsOnly)
    protected TSubclassOf<UWidgetComponent> LockWidgetComponentClass;
    UPROPERTY(EditDefaultsOnly)
    protected TSubclassOf<UUserWidget> WidgetClass1;
    UPROPERTY(EditDefaultsOnly)
    protected TSubclassOf<UUserWidget> WidgetClass2;

    protected FTimerHandle UpdateLifetimeHandle;
    protected FTimerHandle BeamFadeoutHandle;

    protected FName LifeTimeVariableName = FName("USER.LifeTime");

    // Drone 尾焰轨迹 最大Lifetime
    UPROPERTY(EditDefaultsOnly)
    protected float MaxLifetime = 0.4;

    // 尾焰轨迹Lifetime 更新时间
    UPROPERTY(EditDefaultsOnly)
    protected float UpdateInterval = 0.14;

    // 最大速度时降低lifetime的数目，超过MaxLifetime则没用
    UPROPERTY(EditDefaultsOnly)
    protected float VelocityLifetimeScale = 0.18;

    UPROPERTY(BlueprintReadOnly)
    protected float DroneCircleSpawningZOffset = 75;

    UPROPERTY(BlueprintReadOnly)
    protected FString CircleCallbackName = "BPCallBack";

    protected TArray<FDroneEffectSet> DroneSet;

    protected TArray<FDroneEffectSet> BaitDroneSet;

    // Drone mesh pointer
    UPROPERTY()
    protected USkeletalMesh DroneMesh;
    UPROPERTY()
    protected TSubclassOf<UAnimInstance> AnimBlueprintClass;

    UPROPERTY()
    USkeletalMeshComponent DroneMeshComp;
    UPROPERTY()
    USkeletalMeshComponent BaitDroneMeshComp;

    UPROPERTY()
    protected UAnimMontage DroneMontage;

    UPROPERTY()
    float BeamOpacity = 1.5f;
    UPROPERTY()
    float BeamOpacityDecrease = 0.05f;
    UPROPERTY()
    float BeamFadeoutInterval = 0.05f;



    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        CreateAndSetupDroneMeshComp(DroneMeshComp);
        CreateAndSetupDroneMeshComp(BaitDroneMeshComp);
        DroneMeshComp.SetVisibility(false);
        BaitDroneMeshComp.SetVisibility(false);
    }

    private void CreateAndSetupDroneMeshComp(USkeletalMeshComponent& InMeshComponent)
    {
        ACharacter Character;
        if (IsOwnerValidCharacter(Character)) 
        {
            InMeshComponent = USkeletalMeshComponent::Create(Character);
            InMeshComponent.SetSkeletalMeshAsset(DroneMesh);
            InMeshComponent.AttachTo(Character.GetRootComponent());
            InMeshComponent.SetRelativeLocation(FVector(0, 0, -90));
            InMeshComponent.SetRelativeRotation(FRotator(0, 90, 0));

            InMeshComponent.SetAnimInstanceClass(AnimBlueprintClass);
        }
    }

    // Primarily for drone mesh visibility and animation, shoule be called both on the client and server
    UFUNCTION()
    void SetDroneVisibility(bool bVisible)
    {
        // Server multicast Call
        if (GetOwner().HasAuthority()) 
        {
            Multicast_ShowDrone(bVisible);
        } 

        // Client Call
        else
        {
            DroneMeshComp.SetVisibility(bVisible);
            if (bVisible)
            {
                PlayMontage();
            }

            ACharacter Character;
            if (IsOwnerValidCharacter(Character) && Character.IsLocallyControlled())
            {
                // Owner Effect
                SetDroneSetVisibility(bVisible);
            }
        }
    }

    // Client Effect
    UFUNCTION(NetMulticast)
    void Multicast_ShowDrone(bool bVisible)
    {
        ACharacter Character;
        if (IsOwnerValidCharacter(Character) && !Character.IsLocallyControlled()) 
        {
            // TODO Net mode?
            // Skip the owner
            DroneMeshComp.SetVisibility(bVisible);
            if (bVisible) 
            {
                PlayMontage();
            }
            
        }
    }

    // Use engine PlayMontage Node
    UFUNCTION(BlueprintEvent)
    void PlayMontage() {}


    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        System::ClearAndInvalidateTimerHandle(UpdateLifetimeHandle);
    }

    UFUNCTION(BlueprintCallable)
    void Initialize()
    {
        ACharacter Character;
        // Client effect
        if (IsOwnerValidCharacter(Character) && Character.IsLocallyControlled()) 
        {
            UpdateLifetimeHandle = System::SetTimerByName(this, n"UpdateDroneLifetime", UpdateInterval, true);
            // Only activate when the component is activated
            System::PauseTimerHandle(UpdateLifetimeHandle);
        }
    }

    /**
     * 1, z = 75
     * 2, z = 73, yaw = 180
     */
    UFUNCTION(BlueprintCallable)
    void InitializeDroneSet(USkeletalMeshComponent InDroneMesh, FName AttachSocketName, int32 SetIndex = 0,  bool bExplodeOnEnd = true, FVector CircleRelativeLocation = FVector::ZeroVector, FRotator CircleRelativeRotation = FRotator::ZeroRotator)
    {
        if(SetIndex < 0 || SetIndex > 1) return;

        ACharacter Character;
        if (IsOwnerValidCharacter(Character)) 
        {
            // Only setup component in the owning character
            if (!Character.IsLocallyControlled()) 
            { 
                return;
            }

            FDroneEffectSet NewSet;

            TSubclassOf<UUserWidget> WidgetClass = (SetIndex == 0) ? WidgetClass1 : WidgetClass2;
            UNiagaraSystem TrailSystem = (SetIndex == 0) ? TrailSystem1 : TrailSystem2;
            UNiagaraSystem CircleSystem = (SetIndex == 0) ? CircleSystem1 : CircleSystem2;

            NewSet.LockWidget = Character.CreateComponent(LockWidgetComponentClass);
            NewSet.TrailEffect = UNiagaraComponent::Create(Character);
            NewSet.CircleEffect = UNiagaraComponent::Create(Character);
            NewSet.BeamEffect = UNiagaraComponent::Create(Character);
            
            NewSet.LockWidget.SetWorldScale3D(FVector::OneVector * 0.02f);

            auto PC = Cast<APlayerController>(Character.GetController());

            if (PC != nullptr) 
            {
                auto UserWidget = WidgetBlueprint::CreateWidget(WidgetClass, PC);
                NewSet.LockWidget.SetWidget(UserWidget);
            }            

            NewSet.LockWidget.AttachTo(InDroneMesh, AttachSocketName);
            NewSet.TrailEffect.AttachTo(InDroneMesh, AttachSocketName);
            NewSet.CircleEffect.AttachTo(InDroneMesh, AttachSocketName);
            NewSet.BeamEffect.AttachTo(InDroneMesh, AttachSocketName);

            NewSet.CircleEffect.AttachTo(Character.GetRootComponent());

            NewSet.TrailEffect.SetAsset(TrailSystem);
            // TODO Cycle system 1, 2
            NewSet.CircleEffect.SetAsset(CircleSystem);
            NewSet.BeamEffect.SetAsset(BeamSystem);

            NewSet.CircleEffect.SetNiagaraVariableObject(CircleCallbackName, this);
            NewSet.CircleEffect.SetRelativeLocation(CircleRelativeLocation);
            NewSet.CircleEffect.SetRelativeRotation(CircleRelativeRotation);

            NewSet.ReferecedDroneMesh = InDroneMesh;
            NewSet.AttachSocketName = AttachSocketName;
            NewSet.bExplodeOnEnd = bExplodeOnEnd;

            DroneSet.Add(NewSet);
        }

        SetDroneSetComponentsVisibility(false);
    }

    // UFUNCTION(BlueprintCallable)
    // void InitializeBaitDroneSet(USkeletalMeshComponent InDroneMesh, FName AttachSocketName)
    // {
    //     ACharacter Character;
    //     if (IsOwnerValidCharacter(Character)) 
    //     {
    //         // Only setup component in the owning character
    //         if (!Character.IsLocallyControlled()) 
    //         { 
    //             return;
    //         }

    //         FDroneEffectSet NewSet;

    //         TSubclassOf<UUserWidget> WidgetClass = WidgetClass1 ;
    //         UNiagaraSystem TrailSystem = TrailSystem1;

    //         NewSet.LockWidget = Character.CreateComponent(LockWidgetComponentClass);
    //         NewSet.TrailEffect = UNiagaraComponent::Create(Character);
            
    //         NewSet.LockWidget.SetWorldScale3D(FVector::OneVector * 0.02f);

    //         auto PC = Cast<APlayerController>(Character.GetController());

    //         if (PC != nullptr) 
    //         {
    //             auto UserWidget = WidgetBlueprint::CreateWidget(WidgetClass, PC);
    //             NewSet.LockWidget.SetWidget(UserWidget);
    //         }            

    //         NewSet.LockWidget.AttachTo(InDroneMesh, AttachSocketName);
    //         NewSet.TrailEffect.AttachTo(InDroneMesh, AttachSocketName);


    //         NewSet.CircleEffect.AttachTo(Character.GetRootComponent());

    //         NewSet.TrailEffect.SetAsset(TrailSystem);
    //         NewSet.BeamEffect.SetAsset(BeamSystem);

    //         NewSet.ReferecedDroneMesh = InDroneMesh;
    //         NewSet.AttachSocketName = AttachSocketName;
    //         NewSet.bExplodeOnEnd = false;

    //         BaitDroneSet.Add(NewSet);
    //     }

    //     SetDroneSetComponentsVisibility(false);
    // }

    UFUNCTION()
    protected void UpdateDroneLifetime() 
    {
        ACharacter Character;
        if (IsOwnerValidCharacter(Character) && !Math::IsNearlyZero(Character.GetMovementComponent().GetMaxSpeed())) 
        {
            const float VelocityRatio = Character.GetVelocity().Size() / Character.GetMovementComponent().GetMaxSpeed();
            float LifeTime = MaxLifetime - VelocityRatio * VelocityLifetimeScale;
            for (auto& Set : DroneSet) 
            {
                Set.TrailEffect.SetVariableFloat(LifeTimeVariableName, LifeTime);
            }
        }
    }

    // Only controlled client will show effects
    void SetDroneSetVisibility(bool bVisible)
    {
        SetDroneSetComponentsVisibility(bVisible);
        if (bVisible)
        {
            System::UnPauseTimerHandle(UpdateLifetimeHandle);
        }
        else
        {
            System::PauseTimerHandle(UpdateLifetimeHandle);
        }

        // Fade Beam Niagara effect
        if (bVisible) 
        {   
            // Force niagara invisible
            System::SetTimerByName(this, n"SetDroneSetInvisible", 1.5f, false);
            // TODO
            BeamOpacity = 1.f;
            BeamFadeoutHandle = System::SetTimerByName(this, n"BeamNiagaraFadingOut", BeamFadeoutInterval, true);
        }
    }

    UFUNCTION()
    void BeamNiagaraFadingOut()
    {
        BeamOpacity -= BeamOpacityDecrease;
        if (BeamOpacity < -0.1f) 
        {
            System::ClearAndInvalidateTimerHandle(BeamFadeoutHandle);
            return;
        }

        for (auto& Set : DroneSet) 
        {
            Set.BeamEffect.SetNiagaraVariableFloat("USER.Opacity", BeamOpacity);
        }
    }

    void SetDroneSetComponentsVisibility(bool bVisible)
    {
        for(auto& Set : DroneSet)
        {
            for (auto Component : Set.GetVisibleComponents()) 
            {
                if (ensure(Component != nullptr, "Component is null in " + GetName())) 
                {
                    Component.SetVisibility(bVisible);
                    Component.SetActive(bVisible);
                }
            }
            Set.CircleEffect.SetNiagaraVariableBool("USER.Active", bVisible);

            if (!bVisible && Set.bExplodeOnEnd)
            {
                OnDroneExplode(Set.ReferecedDroneMesh, Set.AttachSocketName);
            }
        }
    }

    // callback function
    void SetDroneSetInvisible()
    {
        for(auto& Set : DroneSet)
        {
            Set.CircleEffect.SetVisibility(false);
            Set.CircleEffect.SetActive(false);

            Set.BeamEffect.SetVisibility(false);
            Set.BeamEffect.SetActive(false);
        }
    }

    void OnDroneExplode(USkeletalMeshComponent InDroneMesh, FName ExplodeSocketName)
    {
        if (ensure(InDroneMesh != nullptr)) 
        {   
            FVector ExplodeLocation = InDroneMesh.GetSocketLocation(ExplodeSocketName);
            Niagara::SpawnSystemAtLocation(ExplosionSystem, ExplodeLocation, PoolingMethod = ENCPoolMethod::AutoRelease);
        }
    }

    /**
    * 检查此Actor的所有者是否为一个有效的Character。
    * @param outCharacter 如果所有者是有效的Character，此引用参数将被设置为该Character。
    * @return 如果所有者是有效的Character，则返回true；否则返回false。
    */
    bool IsOwnerValidCharacter(ACharacter& OutCharacter)
    {
        if (ensure(GetOwner() != nullptr, GetName() + " has no owner, should be attach to a character")) 
        {
            auto Character = Cast<ACharacter>(GetOwner());
            if (ensure(Character != nullptr, GetName() + " should be attach to a character, instead it is attached to " + GetOwner().GetName()))
            {
                OutCharacter = Character;
                return true;
            }
        }
        return false;
    }

    UFUNCTION()
    UNiagaraComponent GetCircleComponentByIndex(int index)
    {
        auto& Set = DroneSet[index];
        return Set.CircleEffect;
    }

    UFUNCTION()
    UNiagaraComponent GetBeamComponentByIndex(int index)
    {
        auto& Set = DroneSet[index];
        return Set.BeamEffect;
    }
};