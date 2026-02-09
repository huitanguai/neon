

//UCLASS(Abstract)
class UScriptNeonAIMusicRegionComponent : UActorComponent
{
    //进入触发的音乐,如果没有只停止离开的音乐
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn")
    TSoftObjectPtr<UAkAudioEvent> AkAudioEventInner;
    
    //离开触发的音乐,如果没有只停止进入的音乐
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn")
    TSoftObjectPtr<UAkAudioEvent> AkAudioEventOuter;

    TArray<ACharacter> PlaySoundPlayers;
    TMap<ACharacter, int32> PlayMusic;
    
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
    }

    
    void SwitchPlayerInOutBox(bool bIsInner, ACharacter LocalPlayer)
    {
        Verbose("[lvzx] UScriptNeonAIMusicRegionComponent.SwitchPlayerInOut Owner=" + GetOwner() + " bIsInner=" + bIsInner + " LocalPlayer=" + LocalPlayer);
        if(bIsInner)
        {
            if(!PlaySoundPlayers.Contains(LocalPlayer))
            {
                PlaySoundPlayers.Add(LocalPlayer);

                OnPlayerInBox(LocalPlayer);
            }
        }
        else
        {
            if(PlaySoundPlayers.Contains(LocalPlayer))
            {
                PlaySoundPlayers.Remove(LocalPlayer);

                OnPlayerOutBox(LocalPlayer);
            }
        }
    }

    //进入就触发
    void OnPlayerInBox(ACharacter LocalPlayer)
    {
        Log("[lvzx] UScriptNeonAIMusicRegionComponent.OnPlayerInner Owner=" + GetOwner() + " Inner=" + LocalPlayer);

        int32 LocalMusidId;
        if(PlayMusic.RemoveAndCopyValue(LocalPlayer, LocalMusidId))
        {
            Neon::StopSoundEvent(LocalMusidId);
        }
        
        if(!AkAudioEventInner.IsValid())
        {
            return;
        }
        
        LocalMusidId = AkGameplay::PostEvent(AkAudioEventInner.Get(), LocalPlayer, 0, FOnAkPostEventCallback(), true);

        PlayMusic.Add(LocalPlayer, LocalMusidId);
    }

    //离开就触发
    void OnPlayerOutBox(ACharacter LocalPlayer)
    {   
        Log("[lvzx] UScriptNeonAIMusicRegionComponent.OnPlayerOuter Owner=" + GetOwner() + " Outer=" + LocalPlayer);

        int32 LocalMusidId;
        if(PlayMusic.RemoveAndCopyValue(LocalPlayer, LocalMusidId))
        {
            Neon::StopSoundEvent(LocalMusidId);
        }
        
        if(!AkAudioEventOuter.IsValid())
        {
            return;
        }

        LocalMusidId = AkGameplay::PostEvent(AkAudioEventOuter.Get(), LocalPlayer, 0, FOnAkPostEventCallback(), true);

        PlayMusic.Add(LocalPlayer, LocalMusidId);
    }
}


UCLASS(Abstract)
class AScriptNeonAIMusicBoxActor : ANeonAIMusicBoxActor
{
    UPROPERTY(EditAnywhere, DefaultComponent, BlueprintReadOnly, Meta=(ShowOnlyInnerProperties))
    UScriptNeonAIMusicRegionComponent RegionComponent;

    UPROPERTY(NotVisible, Transient)
    UBoxComponent BoxComponent;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Verbose("[lvzx] AScriptNeonAIMusicBoxActor.NM_DedicatedServer not Creat");
        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            BoxComponent = Cast<UBoxComponent>(CollisionComponent);
        }
        else
        {
            DestroyActor();
        }
    }
    
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        CheckPlayerInBox();
    }

    void CheckPlayerInBox()
    {
        //获取所有本地控制器
        int32 NumControllers = Gameplay::GetNumLocalPlayerControllers();
        //NumControllers = 1;
        for(int32 Index = 0; Index < NumControllers; Index++)
        {
            ACharacter LocalPlayer = Gameplay::GetPlayerCharacter(Index);
            if(IsValid(LocalPlayer))
            {
                AController LocalController = LocalPlayer.GetController();
                //如果是本地玩家才触发,比如一台电脑两个人
                if(IsValidMulti(LocalPlayer, LocalController) && LocalController.IsLocalController())
                {
                    RegionComponent.SwitchPlayerInOutBox(IsInsideBox(LocalPlayer.GetActorLocation()), LocalPlayer);
                }
            }
        }
    }

    bool IsInsideBox(const FVector& WorldPoint)
    {
        if (!IsValid(BoxComponent))
        {
            return false;
        } 

        // 1. 获取盒子的世界变换
        FTransform BoxTransform = BoxComponent.GetWorldTransform();

        // 2. 获取盒子的半尺寸
        const FVector BoxExtent = BoxComponent.GetUnscaledBoxExtent();

        // 3. 转换点到盒子的本地空间
        FVector LocalPoint = BoxTransform.InverseTransformPosition(WorldPoint);

        // 4. 判断是否在范围内
        bool bResult = Math::Abs(LocalPoint.X) <= BoxExtent.X &&
                Math::Abs(LocalPoint.Y) <= BoxExtent.Y &&
                Math::Abs(LocalPoint.Z) <= BoxExtent.Z;

        VeryVerbose("IsInsideBox LocalPoint=" + LocalPoint.ToString() + " BoxExtent=" + BoxExtent.ToString() + " bResult=" + bResult + " this=" + this);
        return bResult;
    }
}

UCLASS(Abstract)
class AScriptNeonAIMusicSphereActor : ANeonAIMusicSphereActor
{
    UPROPERTY(EditAnywhere, DefaultComponent, BlueprintReadOnly, Meta=(ShowOnlyInnerProperties))
    UScriptNeonAIMusicRegionComponent RegionComponent;

    
    UPROPERTY(NotVisible, Transient)
    USphereComponent SphereComponent;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Verbose("[lvzx] AScriptNeonAIMusicSphereActor.NM_DedicatedServer not Creat");
        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            SphereComponent = Cast<USphereComponent>(CollisionComponent);
        }
        else
        {
            DestroyActor();
        }
    }
    
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        CheckPlayerInSphere();
    }

    void CheckPlayerInSphere()
    {
        //获取所有本地控制器
        int32 NumControllers = Gameplay::GetNumLocalPlayerControllers();
        //NumControllers = 1;
        for(int32 Index = 0; Index < NumControllers; Index++)
        {
            ACharacter LocalPlayer = Gameplay::GetPlayerCharacter(Index);
            if(IsValid(LocalPlayer))
            {
                AController LocalController = LocalPlayer.GetController();
                //如果是本地玩家才触发,比如一台电脑两个人
                if(IsValidMulti(LocalPlayer, LocalController) && LocalController.IsLocalController())
                {
                    RegionComponent.SwitchPlayerInOutBox(IsInsideSphere(LocalPlayer.GetActorLocation()), LocalPlayer);
                }
            }
        }
    }

    bool IsInsideSphere(const FVector& WorldPoint)
    {
        if (!IsValid(SphereComponent))
        {
            return false;
        } 

        // 1. 获取盒子的世界变换
        FTransform SphereTransform = SphereComponent.GetWorldTransform();

        // 2. 获取盒子的半尺寸
        float Radius = SphereComponent.GetUnscaledSphereRadius();

        // 3. 转换点到盒子的本地空间
        FVector LocalPoint = SphereTransform.InverseTransformPosition(WorldPoint);

        // 4. 判断是否在范围内
        bool bResult = LocalPoint.Size() <= Radius;

        VeryVerbose("AScriptNeonAIMusicSphereActor.IsInsideSphere LocalPoint=" + LocalPoint.ToString() + " Radius=" + Radius + " bResult=" + bResult + " this=" + this);
        return bResult;
    }
}

UCLASS(Abstract)
class AScriptNeonAIMusicCapsuleActor : ANeonAIMusicCapsuleActor
{
    UPROPERTY(EditAnywhere, DefaultComponent, BlueprintReadOnly, Meta=(ShowOnlyInnerProperties))
    UScriptNeonAIMusicRegionComponent RegionComponent;

    
    UPROPERTY(NotVisible, Transient)
    UCapsuleComponent CapsuleComponent;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Verbose("[lvzx] AScriptNeonAIMusicCapsuleActor.NM_DedicatedServer not Creat");
        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            CapsuleComponent = Cast<UCapsuleComponent>(CollisionComponent);
        }
        else
        {
            DestroyActor();
        }
    }
    
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        CheckPlayerInCapsule();
    }

    void CheckPlayerInCapsule()
    {
        //获取所有本地控制器
        int32 NumControllers = Gameplay::GetNumLocalPlayerControllers();
        //NumControllers = 1;
        for(int32 Index = 0; Index < NumControllers; Index++)
        {
            ACharacter LocalPlayer = Gameplay::GetPlayerCharacter(Index);
            if(IsValid(LocalPlayer))
            {
                AController LocalController = LocalPlayer.GetController();
                //如果是本地玩家才触发,比如一台电脑两个人
                if(IsValid(LocalController) && LocalController.IsLocalController())
                {
                    RegionComponent.SwitchPlayerInOutBox(IsInsideCapsule(LocalPlayer.GetActorLocation()), LocalPlayer);
                }
            }
        }
    }

    bool IsInsideCapsule(const FVector& WorldPoint)
    {
        if (!IsValid(CapsuleComponent))
        {
            return false;
        } 

        // 1. 获取盒子的世界变换
        FTransform CapsuleTransform = CapsuleComponent.GetWorldTransform();

        // 2. 获取盒子的半尺寸
        float HalfHeight = CapsuleComponent.GetUnscaledCapsuleHalfHeight();
        float Radius = CapsuleComponent.GetUnscaledCapsuleRadius();

        // 3. 转换点到盒子的本地空间
        FVector LocalPoint = CapsuleTransform.InverseTransformPosition(WorldPoint);

        // 只考虑Z轴为主轴（UE默认）
        float Z = Math::Clamp(LocalPoint.Z, -HalfHeight, HalfHeight);
        FVector ClosestPointOnAxis(0, 0, Z);
        float Dist = (LocalPoint - ClosestPointOnAxis).Size();

        // 4. 判断是否在范围内
        bool bResult = Dist <= Radius;

        VeryVerbose("AScriptNeonAIMusicCapsuleActor.IsInsideSphere LocalPoint=" + LocalPoint.ToString() + " Radius=" + Radius + " bResult=" + bResult + " this=" + this);
        return bResult;
    }
}
