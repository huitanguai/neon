class ACenterMiasmaFog : ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent Root;
    UPROPERTY(DefaultComponent,BlueprintReadWrite,EditAnywhere)
    UMiasmaPoisonFogComponent MiasmaFogComponent;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetTaskItemState(ETaskItemState::State2);
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        MiasmaFogComponent.MiasmaPoisonFogTick(DeltaSeconds);
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        if(GetTaskItemState() == ETaskItemState::State2)
        {
            UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: MiasmaFogComponent.OpenFog() Net:{GetWorld().GetNetMode()}");
            MiasmaFogComponent.OpenFog();
        }
        else if(GetTaskItemState() == ETaskItemState::State3)
        {
            UE_LOG(n"LogNeonAISpawn", ELogVerbosity::Log, f"{this.GetName()} :: MiasmaFogComponent.CloseFog() Net:{GetWorld().GetNetMode()}");
            MiasmaFogComponent.CloseFog();
        }
    }
};