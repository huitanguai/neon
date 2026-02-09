class URadarBeacon_Band : UUserWidget
{
    UPROPERTY(BindWidget)
    UProgressBar BarBand;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtBand;

    UPROPERTY(BindWidget)
    UImage ImgSampleWave;

    UPROPERTY(BindWidget)
    UImage ImgControlWave;

    UPROPERTY(BindWidget)
    UBorder BorderBand;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimRight;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    private UMaterialInstance SampleMaterial;
    private UMaterialInstance ControlMaterial;

    private UMaterialInstanceDynamic SampleDynamicMaterial = nullptr;
    private UMaterialInstanceDynamic ControlDynamicMaterial = nullptr;

    double ErrorRange = 0.01;//校准的误差范围

    EBeaconInteractState CurrentState = EBeaconInteractState::Init;
    FGameplayTag CurrentInputTag = GameplayTags::InputTag_Interact_Device_F; //前置已过滤掉F输入，所以在当前Tag为F时代表无输入
    double MoveSpeed = 0.05;
    ABeaconInteraction BeaconDevice = nullptr;
    UMissionCom_Tips TipsWidget;
    FWidgetAnimationDynamicEvent StartDelegate;

    float SampleAmplitude_S1 = 0.0;
    float SampleFrequency_S1 = 0.0;
    float ControlAmplitude_S1 = 0.0;
    float ControlFrequency_S1 = 0.0;
    float SampleAmplitude_S2 = 0.0;
    float SampleFrequency_S2 = 0.0;
    float ControlAmplitude_S2 = 0.0;
    float ControlFrequency_S2 = 0.0;


    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        FWidgetAnimationDynamicEvent AnimOutDelegate;
        AnimOutDelegate.BindUFunction(this,n"OnAnimOutFinish");
        BindToAnimationFinished(AnimOut,AnimOutDelegate);

    }
    
    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        if(CurrentInputTag == GameplayTags::InputTag_Interact_Device_F)
        {
            //前置已过滤掉F输入，所以在当前Tag为F时代表无输入
            return;
        }
        if(CurrentState == EBeaconInteractState::Step1_1 || CurrentState == EBeaconInteractState::Step1_2 || CurrentState == EBeaconInteractState::Step1_3)
        {
            if(CurrentInputTag == GameplayTags::InputTag_Interact_Device_W)
            {
                ControlAmplitude_S1 += InDeltaTime * MoveSpeed;
                ControlDynamicMaterial.SetScalarParameterValue(n"Amplitude",ControlAmplitude_S1);
                ImgControlWave.SetBrushFromMaterial(ControlDynamicMaterial);
            }
            else if(CurrentInputTag == GameplayTags::InputTag_Interact_Device_S)
            {
                ControlAmplitude_S1 -= InDeltaTime * MoveSpeed;
                ControlDynamicMaterial.SetScalarParameterValue(n"Amplitude",ControlAmplitude_S1);
                ImgControlWave.SetBrushFromMaterial(ControlDynamicMaterial);
            }
            if(Math::Abs(ControlAmplitude_S1 - SampleAmplitude_S1) <= ErrorRange)
            {

                CurrentInputTag = GameplayTags::InputTag_Interact_Device_F;
                if(TipsWidget != nullptr)
                {
                    TipsWidget.SetVisibility(ESlateVisibility::Visible);
                    StartDelegate.BindUFunction(this,n"OnTipsWidgetStartAnimFinished");
                    TipsWidget.BindToAnimFinishedBy(EMO_ProgressAnimType::Start,StartDelegate);
                    TipsWidget.PlayAnimBy(EMO_ProgressAnimType::Start,true,"Device_Beacon_Tips_S1");
                    if(BeaconDevice != nullptr && BeaconDevice.BeaconDACfg != nullptr)
                    {
                        AkGameplay::PostEvent(BeaconDevice.BeaconDACfg.PassSound,BeaconDevice,0);
                    }
                }
                PlayOutAnim();
            }
        }
        if(CurrentState == EBeaconInteractState::Step2)
        {
            if(CurrentInputTag == GameplayTags::InputTag_Interact_Device_A)
            {
                ControlFrequency_S2 += InDeltaTime * MoveSpeed;
                ControlDynamicMaterial.SetScalarParameterValue(n"Frequency",ControlFrequency_S2);
                ImgControlWave.SetBrushFromMaterial(ControlDynamicMaterial);
            }
            else if(CurrentInputTag == GameplayTags::InputTag_Interact_Device_D)
            {
                ControlFrequency_S2 -= InDeltaTime * MoveSpeed;
                ControlDynamicMaterial.SetScalarParameterValue(n"Frequency",ControlFrequency_S2);
                ImgControlWave.SetBrushFromMaterial(ControlDynamicMaterial);
            }
            if(Math::Abs(ControlFrequency_S2 - SampleFrequency_S2) <= ErrorRange)
            {
                CurrentInputTag = GameplayTags::InputTag_Interact_Device_F;
                if(TipsWidget != nullptr)
                {
                    TipsWidget.SetVisibility(ESlateVisibility::Visible);
                    StartDelegate.BindUFunction(this,n"OnTipsWidgetStartAnimFinished");
                    TipsWidget.BindToAnimFinishedBy(EMO_ProgressAnimType::Start,StartDelegate);
                    TipsWidget.PlayAnimBy(EMO_ProgressAnimType::Start,true,"Device_Beacon_Tips_S2");
                    if(BeaconDevice != nullptr && BeaconDevice.BeaconDACfg != nullptr)
                    {
                        AkGameplay::PostEvent(BeaconDevice.BeaconDACfg.PassSound,BeaconDevice,0);
                    }
                }
                PlayOutAnim();
            }
        }
    }

    void SetDevice(ABeaconInteraction InDevice)
    {
        //绑定设备
        BeaconDevice = InDevice;
    }


    void UpdateWaveValue(EBeaconInteractState State, float NewSampleAmplitude_S1,float NewSampleFrequency_S1,float NewControlAmplitude_S1,float NewSampleFrequency_S2)
    {
        //第二步需要与第一步的很多值一样
        if(State != EBeaconInteractState::Step2)
        {
            SampleAmplitude_S1 = NewSampleAmplitude_S1;
            SampleFrequency_S1 = NewSampleFrequency_S1;
            ControlAmplitude_S1 = NewControlAmplitude_S1;
            ControlFrequency_S1 = NewSampleFrequency_S1; //Y2 = Y1
            SampleAmplitude_S2 = SampleAmplitude_S1; //X3 = X2
            ControlAmplitude_S2 = SampleAmplitude_S1; //X4 = X3 = X2
            ControlFrequency_S2 = SampleFrequency_S1; //Y4 = Y2 = Y1
        }
        else
        {
            SampleFrequency_S2 = NewSampleFrequency_S2;
        }

        UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"URadarBeacon_Band::UpdateWaveValue: SampleAmplitude_S1=" + SampleAmplitude_S1 + ", SampleFrequency_S1=" + SampleFrequency_S1 + ", ControlAmplitude_S1=" + ControlAmplitude_S1 + ", SampleFrequency_S2=" + SampleFrequency_S2);
        
        InitWaveValue(State);

    }

    void InitWaveValue(EBeaconInteractState State = EBeaconInteractState::Init)
    {
        if(State == EBeaconInteractState::Step1_1 || State == EBeaconInteractState::Step1_2 || State == EBeaconInteractState::Step1_3)
        {
            FSlateBrush SampleBrush = ImgSampleWave.Brush;
            SampleDynamicMaterial = Widget::GetDynamicMaterial(SampleBrush);
            ImgSampleWave.SetBrushFromMaterial(SampleDynamicMaterial);
            SampleDynamicMaterial.SetScalarParameterValue(n"Amplitude",SampleAmplitude_S1);
            SampleDynamicMaterial.SetScalarParameterValue(n"Frequency",SampleFrequency_S1);

            //根据振幅和频率计算Border位置
            // double BorderBandPos = (1 - ((Math::Sin(SampleFrequency_S1 * TWO_PI) * (SampleAmplitude_S1 - 0.02 -0.05)) * 0.5 + 0.5)) * 530;
            // BorderBand.SetRenderTranslation(FVector2D(0,BorderBandPos));

            FSlateBrush ControlBrush = ImgControlWave.Brush;
            ControlDynamicMaterial = Widget::GetDynamicMaterial(ControlBrush);
            ImgControlWave.SetBrushFromMaterial(ControlDynamicMaterial);
            ControlDynamicMaterial.SetScalarParameterValue(n"Amplitude",ControlAmplitude_S1);
            ControlDynamicMaterial.SetScalarParameterValue(n"Frequency",ControlFrequency_S1);
        }
        else if(State == EBeaconInteractState::Step2)
        {
            FSlateBrush SampleBrush = ImgSampleWave.Brush;
            SampleDynamicMaterial = Widget::GetDynamicMaterial(SampleBrush);
            SampleDynamicMaterial.SetScalarParameterValue(n"Amplitude",SampleAmplitude_S2);
            SampleDynamicMaterial.SetScalarParameterValue(n"Frequency",SampleFrequency_S2);

            FSlateBrush ControlBrush = ImgControlWave.Brush;
            ControlDynamicMaterial = Widget::GetDynamicMaterial(ControlBrush);
            ControlDynamicMaterial.SetScalarParameterValue(n"Amplitude",ControlAmplitude_S2);
            ControlDynamicMaterial.SetScalarParameterValue(n"Frequency",ControlFrequency_S2);
        }

        PlayStartAnim();
    }

    void PlayStartAnim()
    {
        PlayAnimation(AnimStart);
    }

    void PlayRightAnim()
    {
        PlayAnimation(AnimRight);
    }

    void PlayOutAnim()
    {
        PlayAnimation(AnimOut);
    }

    UFUNCTION()
    void OnAnimOutFinish()
    {
        //如果当前交互的玩家不是本地玩家，那么不会在UI里改变状态
        if(!InteractDeviceUtil::IsLocalPlayer(BeaconDevice.TriggerData.InteractPlayerUID,GetWorld())) return;

        //校准成功，进入第二阶段
        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp))
            return;
        int NewStateIndex = int(CurrentState) + 1;
        EBeaconInteractState NewState = EBeaconInteractState(NewStateIndex);
        InteractComp.Server_ChangeInteractState(BeaconDevice,NewState);
    }


    UFUNCTION()
    void OnTipsWidgetStartAnimFinished()
    {
        TipsWidget.PlayAnimEnd(true);
    }
}