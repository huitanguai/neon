class ABeacon : AActor
{
    UPROPERTY(DefaultComponent)
    USkeletalMeshComponent SkeletalMesh;

    UPROPERTY(DisplayName = "灯塔点亮范围",Meta = (ToolTip = "单位：米"))
    double BeaconRadius = 100.f;

    UPROPERTY(Replicated,NotVisible)
    UBeaconDeviceCfg BeaconConfig;

    UPROPERTY(Replicated,NotVisible,ReplicatedUsing = OnRep_CurrentState)
    EBeaconInteractState CurrentState;

    UPROPERTY(Replicated,NotVisible)
    ABeaconInteraction BeaconInteractDevice; 

    void SetBeaconConfig(UBeaconDeviceCfg Cfg)
    {
        BeaconConfig = Cfg;
    }

    void SetBeaconInteractDevice(ABeaconInteraction InDevice)
    {
        BeaconInteractDevice = InDevice;
    }

    void SetPlayAnimation(EBeaconInteractState NewState)
    {
        CurrentState = NewState;
    }

    UFUNCTION()
    void OnRep_CurrentState()
    {
        PlayRadarAnimation(CurrentState);
        PlayRadarAudio(CurrentState);
    }

    UFUNCTION(BlueprintEvent)
    void PlayRadarAnimation(EBeaconInteractState State)
    {
        
    }

    void PlayRadarAudio(EBeaconInteractState State)
    {
        if(BeaconConfig != nullptr)
        {
            switch(State)
            {
                case EBeaconInteractState::Init:
                    break;
                case EBeaconInteractState::Step1_1:
                    PlayAKSound(BeaconConfig.ActivationSound);
                    break;
                case EBeaconInteractState::Step1_2:
                    PlayAKSound(BeaconConfig.AmpRiseSound);
                    break;
                case EBeaconInteractState::Step1_3:
                    PlayAKSound(BeaconConfig.AmpRiseSound);
                    break;
                case EBeaconInteractState::Step2:
                    PlayAKSound(BeaconConfig.AmpRiseSound);
                    break;
                case EBeaconInteractState::Step3:
                    PlayAKSound(BeaconConfig.AmpOpenSound);
                    break;
                case EBeaconInteractState::Completed:
                    PlayAKSound(BeaconConfig.CloverSound);
                    break;
                default:
                    break;
            }
        }

    }
    
    UFUNCTION()
    void PlayNSAndAudio()
    {
        PlayAKSound(BeaconConfig.AntennaRadarSound);
        UNiagaraComponent NSComp = GetComponent(UNiagaraComponent,n"Niagara");
        if(NSComp != nullptr)
        {
            NSComp.SetActive(true);
        }

        UNiagaraComponent NSCompLoop = GetComponent(UNiagaraComponent,n"NiagaraLoop");
        if( NSCompLoop != nullptr)
        {
            NSCompLoop.SetActive(true);
        }
    }

    UFUNCTION()
    void FinishBeaconInteract()
    {
        if(BeaconInteractDevice.IsValid_())
        {
            BeaconInteractDevice.OnAnimSequenceEnd();
        }
    }

    void PlayAKSound(UAkAudioEvent AudioEvent)
    {
        AkGameplay::PostEvent(AudioEvent,this,0);
    }

}