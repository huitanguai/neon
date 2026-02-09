class ABossRoomBridge : ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent)
    USceneComponent SceneRootComponent;
    UPROPERTY(DefaultComponent, Attach = SceneRootComponent)
    UStaticMeshComponent BridgeMesh;
    UPROPERTY(DefaultComponent, Attach = SceneRootComponent)
    USceneComponent CameraShakeCenter;
    UPROPERTY(DefaultComponent)
    UNavModifierComponent BridgeNavModifier;

    UPROPERTY(EditAnywhere, Category="Neon|Config")
    FVector StartLocation = FVector(1000,0,-1000);
    UPROPERTY(EditAnywhere, Category="Neon|Config")
    float TotalTime = 20;
    UPROPERTY(EditAnywhere, Category="Neon|Config")
    UCurveFloat BridgeRiseCurve;
    UPROPERTY(EditAnywhere, Category="Neon|Config")
    UAkAudioEvent BridgeRiseAudio;
    UPROPERTY(EditAnywhere, Category="Neon|Config")
    float AudioDurationTime = 10;
    UPROPERTY(EditAnywhere, Category="Neon|Config|CameraShake")
    TSubclassOf<UCameraShakeBase> CameraShake;
    UPROPERTY(EditAnywhere, Category="Neon|Config|CameraShake")
    float ShakeStartDistance;
    UPROPERTY(EditAnywhere, Category="Neon|Config|CameraShake")
    float ShakeStartReduceDistance;
    UPROPERTY(EditAnywhere, Category="Neon|Config|CameraShake")
    bool bCameraShakeDebug = false;

    // NavArea 配置
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	TSubclassOf<UNavArea> EnabledAreaClass = UNavArea_Default;
	UPROPERTY(EditAnywhere, Category = "Neon|Navigation")
	TSubclassOf<UNavArea> BlockedAreaClass = UNavArea_Null;
    

    bool UpdateNav = false;
    bool StartRise = false;
    float BridgeTimer = 0;
    float AudioTimer = 0;
    int32 AudioEvent;
    

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        BridgeNavModifier.SetAreaClass(BlockedAreaClass);
        BridgeMesh.SetRelativeLocation(StartLocation);
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        if(GetTaskItemState() == ETaskItemState::State2)
        {
            BridgeTimer = 0;
            AudioTimer = 0;
            StartRise = true;
            if(Neon::IsClientOrStandalone(this))
            {
                AudioEvent = AkGameplay::PostEvent(BridgeRiseAudio, this, 0);
                System::SetTimer(this, "OnCameraShakeUpdate", 0.5,false);
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(StartRise)
        {//桥面开始升起
            //动画和音效
            BridgeTimer += DeltaSeconds;
            AudioTimer += DeltaSeconds;
            if(BridgeTimer <= TotalTime)
            {
                float CurrentValue = BridgeRiseCurve.GetFloatValue(BridgeTimer/TotalTime);
                FVector CurrentLocation = Math::Lerp(StartLocation, FVector::ZeroVector, CurrentValue);
                BridgeMesh.SetRelativeLocation(CurrentLocation);

                //音效
                if(Neon::IsClientOrStandalone(this) && AudioTimer >= AudioDurationTime)
                {
                    AudioTimer = 0;
                    AudioEvent = AkGameplay::PostEvent(BridgeRiseAudio, this, 0);
                }
            }
            else
            {
                //开启桥上导航
                BridgeNavModifier.SetAreaClass(EnabledAreaClass);
                StartRise = false;
            }
        }
    }

    UPROPERTY(NotVisible)
    UCameraShakeBase CSB = nullptr;
    UFUNCTION()
    void OnCameraShakeUpdate()
    {
        if(StartRise)
        {
            //相机抖动
            if(IsValid(GetLocalPlayerController()))
            {
                if(IsValid(CSB))
                {
                    TargetPC.PlayerCameraManager.StopCameraShake(CSB);
                }
                APawn Player = TargetPC.GetControlledPawn();
                if(!IsValid(Player)) return;
                float CurrentDistance  = CameraShakeCenter.GetWorldLocation().Dist2D(Player.GetActorLocation());
                float ShakeIntensity = 1;
                if(CurrentDistance < ShakeStartDistance)
                {
                    if(CurrentDistance > ShakeStartReduceDistance)
                    {
                        ShakeIntensity = (CurrentDistance - ShakeStartReduceDistance) / (ShakeStartDistance - ShakeStartReduceDistance);
                        ShakeIntensity = ShakeIntensity * ShakeIntensity;
                    }
                    CSB = TargetPC.PlayerCameraManager.StartCameraShake(
                        CameraShake, ShakeIntensity, ECameraShakePlaySpace::CameraLocal, FRotator::ZeroRotator);
                }
            }

            if(bCameraShakeDebug)
            {
                System::DrawDebugSphere(CameraShakeCenter.GetWorldLocation(),ShakeStartDistance,12, FLinearColor::Green, 2);
                System::DrawDebugSphere(CameraShakeCenter.GetWorldLocation(),ShakeStartReduceDistance,12, FLinearColor::Blue, 2);
            }
            System::SetTimer(this, "OnCameraShakeUpdate", 0.5,false);
        }
    }

    APlayerController TargetPC = nullptr;
    APlayerController GetLocalPlayerController()
    {
        if(IsValid(TargetPC))
        {
            return TargetPC;
        }
        TargetPC = Neon::GetLocalPlayerController(this);
        return TargetPC;
    }
};