namespace Boss001BunkerActor
{
    const FName ActorTag = n"Boss001BunkerActor";
}

// Boss001障碍物Actor
UCLASS()
class ABoss001BunkerActor_AS : ASceneDestroyable
{
    // 障碍物下落重力缩放
    UPROPERTY(Category = "Config")
    float GravityScale = 2.f;
    // 生成障碍物特效
    UPROPERTY(Category = "Config")
    TObjectPtr<UNiagaraSystem>      SpawnNS;
    // 生成障碍物声音
    UPROPERTY(Category = "Config")
    TObjectPtr<UAkAudioEvent>       SpawnAk;
    // 生成障碍物后多久切换到Fall
    UPROPERTY(Category = "Config")
    float ToFallTime = 1.f;
    // 障碍物下落特效
    UPROPERTY(Category = "Config")
    TObjectPtr<UNiagaraSystem>      FallNS;
    // 障碍物下落声音
    UPROPERTY(Category = "Config")
    TObjectPtr<UAkAudioEvent>       FallAk;
    // 障碍物落地特效
    UPROPERTY(Category = "Config")
    TObjectPtr<UNiagaraSystem>      LandingNS;
    // 障碍物落地声音
    UPROPERTY(Category = "Config")
    TObjectPtr<UAkAudioEvent>       LandingAk;
    // 障碍物模型
    UPROPERTY(Category = "Config")
    TArray<TSoftObjectPtr<UStaticMesh>> MeshArray;
 
    UPROPERTY(DefaultComponent, RootComponent)
    UBoxComponent BoxComponent;

    UPROPERTY(DefaultComponent)
    UProjectileMovementComponent ProjectileMovementComponent;

    default Tags.Add(Boss001BunkerActor::ActorTag);
    default ProjectileMovementComponent.MaxSpeed = 5000.f;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        ProjectileMovementComponent.ProjectileGravityScale = GravityScale;
        if (MeshArray.Num() == 0)
        {
            Warning(f"ABoss001BunkerActor_AS::BeginPlay MeshArray.Num() == 0 No Mesh Configured!");
            return;
        }

        int32 MeshIndex = Math::RandRange(0, MeshArray.Num() - 1);
        
        UStaticMesh MeshAsset = System::LoadAsset_Blocking(MeshArray[MeshIndex]);

        if (IsValid(MeshAsset))
        {
            StaticMesh.SetStaticMesh(MeshAsset);
        }
        else
        {
            Warning(f"ABoss001BunkerActor_AS::BeginPlay MeshAsset == nullptr Set the StaticMesh failure!");
        }

        ProjectileMovementComponent.OnProjectileStop.AddUFunction(this, n"OnProjectileStopEvent");

        if (!(HasAuthority() && System::IsDedicatedServer()))
        {
            Niagara::SpawnSystemAtLocation(SpawnNS, GetActorLocation(), FRotator::ZeroRotator);
            AkGameplay::PostEventAtLocation(SpawnAk, GetActorLocation(), FRotator::ZeroRotator);
        }

        System::SetTimerByName(this, n"OnFallEvent", ToFallTime, false);
    }

    UFUNCTION()
    private void OnFallEvent()
    {
        if (!(HasAuthority() && System::IsDedicatedServer()))
        {
            Niagara::SpawnSystemAttached(FallNS, GetRootComponent(), NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
            AkGameplay::PostEvent(FallAk, this, 0);
        }
    }

    UFUNCTION()
    private void OnProjectileStopEvent(const FHitResult&in ImpactResult)
    {
        if (!(HasAuthority() && System::IsDedicatedServer()))
        {
            Niagara::SpawnSystemAtLocation(LandingNS, ImpactResult.ImpactPoint, FRotator::ZeroRotator);
            AkGameplay::PostEventAtLocation(LandingAk, ImpactResult.ImpactPoint, FRotator::ZeroRotator);
        }
    }
}