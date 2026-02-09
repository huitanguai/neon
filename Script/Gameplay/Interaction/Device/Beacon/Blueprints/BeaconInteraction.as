UENUM()
enum EBeaconInteractState
{
    Init,
    Step1_1,
    Step1_2,
    Step1_3,
    Step2,
    Step3,
    Completed
}

UCLASS()
class ABeaconInteraction : AInteractDeviceBase_AS
{
    
    URadarBeacon_Band BandWidget;

    UMissionCom_ConfirmBtn ConfirmBtnWidget;

    UMissionCom_Position PositionWidget;

    UMissionCom_Completed ComCompletedWidget;

    UMissionCom_Tips ComTipsWidget;

    URadarBeacon_Building BuildingWidget1;

    URadarBeacon_Position BeaconPositionWidget1;

    URadarBeacon_Line BeaconLineWidget1;

    UWidgetComponent LineComp1;

    UStaticMeshComponent Anim_StepMesh1;

    URadarBeacon_Building BuildingWidget2;

    URadarBeacon_Position BeaconPositionWidget2;

    URadarBeacon_Line BeaconLineWidget2;

    UWidgetComponent LineComp2;

    UStaticMeshComponent Anim_StepMesh2;

    URadarBeacon_Building BuildingWidget3;

    URadarBeacon_Position BeaconPositionWidget3;

    URadarBeacon_Line BeaconLineWidget3;

    UWidgetComponent LineComp3;

    UStaticMeshComponent Anim_StepMesh3;

    UStaticMeshComponent Widget_back;
    
    UPROPERTY(Replicated,NotVisible)
    ABeacon Beacon = nullptr;

    UPROPERTY(Replicated,NotVisible,ReplicatedUsing = OnRep_BeaconState)
    EBeaconInteractState BeaconState = EBeaconInteractState::Init;

    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly)
    TMap<EBeaconInteractState,int32> ProgressConfig;

    UPROPERTY(Replicated,NotVisible,ReplicatedUsing = OnRep_SampleAmplitude_S1)
    float SampleAmplitude_S1 = 0.0;

    UPROPERTY(Replicated,NotVisible,ReplicatedUsing = OnRep_SampleFrequency_S1)
    float SampleFrequency_S1 = 0.0;

    UPROPERTY(Replicated,NotVisible,ReplicatedUsing = OnRep_ControlAmplitude_S1)
    float ControlAmplitude_S1 = 0.0;

    UPROPERTY(Replicated,NotVisible,ReplicatedUsing = OnRep_SampleFrequency_S2)
    float SampleFrequency_S2 = 0.0;

    UPROPERTY(Replicated,NotVisible)
    bool bFirstInteract = true; //是否为第一次交互

    UWidgetComponent MainWidgetParent;

    UPROPERTY()
    UWidgetComponent MainWidgetComponent;

    UBeaconDeviceCfg BeaconDACfg = nullptr;
    
    TArray<UNiagaraComponent> StartNSComponents;
    TArray<UNiagaraComponent> FinishNSComponents;

    UNiagaraComponent LightHouse1;
    UNiagaraComponent LightHouse2;

    private int32 StartNsStep = 0;

    private UMaterialInstanceDynamic Step1DynamicMaterial = nullptr;
    private UMaterialInstanceDynamic Step2DynamicMaterial = nullptr;
    private UMaterialInstanceDynamic Step3DynamicMaterial = nullptr;
    float Step1SinTime = 0.0f;
    float Step2SinTime = 0.0f;

    bool bTick = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        LoadDataAssetConfig();
        if(!Neon::ActorIsNetModeClient(this))
        {
            FindNearestBeacon();
        }
        else
        {
            FindWigetAndNiagara();
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        Super::EndPlay(EndPlayReason);
        RemoveMainWidgetComponent();
    }

    UFUNCTION()
    void OnAnimSequenceEnd()
    {
        //仅限于交互者执行
        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID,GetWorld()))
        {
            if(IsValid(Beacon) && Beacon.BeaconRadius > 0.f)
            {
                AGameStateBase GameState = Gameplay::GetGameState();
                if(IsValid(GameState))
                {
                    TArray<UScriptNeonMapComponent> MapComponents = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent,true);
                    if(MapComponents.Num() > 0)
                    {
                        UScriptNeonMapComponent MapComponent = MapComponents[0];
                        MapComponent.HighlightPOIWithinTheRange(Beacon.GetActorLocation(),Beacon.BeaconRadius);
                    }
                }
            }
            DeactiveDevice(true);
        }
    }


    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        Super::Tick(DeltaSeconds);

        if(Neon::ActorIsNetModeClient(this))
        {
            if(bTick)
            {
                if(BeaconState == EBeaconInteractState::Step1_1 || BeaconState == EBeaconInteractState::Step1_2 || BeaconState == EBeaconInteractState::Step1_3)
                {
                    if(Step1DynamicMaterial != nullptr)
                    {
                        Step1SinTime += DeltaSeconds * 0.5f; // 控制速度
                        float Value = (Math::Sin(Step1SinTime) + 1.0f) * 0.5f;
                        Step1DynamicMaterial.SetScalarParameterValue(n"ProgressValue",Value);
                    }
                }
                if(BeaconState == EBeaconInteractState::Step2)
                {
                    if(Step2DynamicMaterial != nullptr)
                    {
                        
                        Step2SinTime += DeltaSeconds * 0.5f; // 控制速度
                        float Value = (Math::Sin(Step2SinTime) + 1.0f) * 0.5f;
                        Step2DynamicMaterial.SetScalarParameterValue(n"ProgressValue",Value);
                    }
                }
                if(BeaconState == EBeaconInteractState::Step3)
                {
                    if(Step3DynamicMaterial != nullptr)
                    {
                        float CurValue = Step3DynamicMaterial.GetScalarParameterValue(n"ProgressValue");
                        float NextValue = CurValue + DeltaSeconds * 0.5;
                        if(NextValue > 1.0)
                        {
                            bTick = false;
                        }
                        Step3DynamicMaterial.SetScalarParameterValue(n"ProgressValue",NextValue);
                    }
                }
            }
        }

        
    }

    void FindNearestBeacon()
    {
        auto Beacons = Neon::GetActorsOfClassInSameLevel(this, ABeacon);
        if (Beacons.Num() > 0)
        {
            double BestDistance = 999999999.0;
            FVector SelfLocation = GetActorLocation();

            for (auto BeaconActorBase : Beacons)
            {
                ABeacon BeaconActor = Cast<ABeacon>(BeaconActorBase);
                if (BeaconActor == nullptr)
                    continue;

                FVector BeaconLocation = BeaconActor.GetActorLocation();

                double Distance = SelfLocation.Distance(BeaconLocation);

                if (Distance < BestDistance)
                {
                    BestDistance = Distance;
                    Beacon = BeaconActor;
                }
            }

            if (Beacon != nullptr)
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, 
                    "Beacon Radius :" + Beacon.BeaconRadius);
            }
            else
            {
                UE_LOG(n"LogNeonInteract", ELogVerbosity::Warning, "No valid Beacon found");
            }
        }
    }

    void FindWigetAndNiagara()
    {
        TArray<UWidgetComponent> WidgetComponents = LyraSystem::FindComponentsByClass(this,UWidgetComponent,true);
        for (UWidgetComponent WidgetComp : WidgetComponents)
        {
            FName WidgetName = WidgetComp.GetName();
            if(WidgetName == "Common")
            {
                MainWidgetParent = WidgetComp;
            }
            if(WidgetComp.GetWidget() == nullptr)
                continue;

            UUserWidget UserWidget = WidgetComp.GetWidget();
            if(UserWidget != nullptr)
            {
                if(WidgetName == "Widget3")
                {
                    BuildingWidget1 = Cast<URadarBeacon_Building>(UserWidget);
                    BuildingWidget1.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Widget5")
                {
                    ComTipsWidget = Cast<UMissionCom_Tips>(UserWidget);
                    ComTipsWidget.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Widget6")
                {
                    ComCompletedWidget = Cast<UMissionCom_Completed>(UserWidget);
                    ComCompletedWidget.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Instruct_1")
                {
                    BeaconPositionWidget1 = Cast<URadarBeacon_Position>(UserWidget);
                    BeaconPositionWidget1.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Line1")
                {
                    BeaconLineWidget1 = Cast<URadarBeacon_Line>(UserWidget);
                    LineComp1 = WidgetComp;
                    BeaconLineWidget1.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Instruct_2")
                {
                    BeaconPositionWidget2 = Cast<URadarBeacon_Position>(UserWidget);
                    BeaconPositionWidget2.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Line2")
                {
                    BeaconLineWidget2 = Cast<URadarBeacon_Line>(UserWidget);
                    LineComp2 = WidgetComp;
                    BeaconLineWidget2.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Widget7")
                {
                    BuildingWidget2 = Cast<URadarBeacon_Building>(UserWidget);
                    BuildingWidget2.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Instruct_3")
                {
                    BeaconPositionWidget3 = Cast<URadarBeacon_Position>(UserWidget);
                    BeaconPositionWidget3.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Line3")
                {
                    BeaconLineWidget3 = Cast<URadarBeacon_Line>(UserWidget);
                    LineComp3 = WidgetComp;
                    BeaconLineWidget3.SetVisibility(ESlateVisibility::Collapsed);
                }
                else if(WidgetName == "Widget8")
                {
                    BuildingWidget3 = Cast<URadarBeacon_Building>(UserWidget);
                    BuildingWidget3.SetVisibility(ESlateVisibility::Collapsed);
                }
                // else if(WidgetName == "Widget_back")
                // {
                //     Widget_back = WidgetComp;
                //     Widget_back.SetVisibility(false);
                // }
                // else if(WidgetName == "ConfirmBtnWidget")
                // {
                //     ConfirmBtnWidget = Cast<UMissionCom_ConfirmBtn>(UserWidget);
                //     ConfirmBtnWidget.SetColorAndOpacity(FLinearColor(1,1,1,0));
                // }

                // else if(WidgetName == "PositionWidget")
                // {
                //     PositionWidget = Cast<UMissionCom_Position>(UserWidget);
                //     PositionWidget.SetColorAndOpacity(FLinearColor(1,1,1,0));
                // }
            }
        }

        StartNSComponents.Add(GetComponent(UNiagaraComponent,n"StartNiagara1"));
        StartNSComponents.Add(GetComponent(UNiagaraComponent,n"StartNiagara2"));
        StartNSComponents.Add(GetComponent(UNiagaraComponent,n"StartNiagara3"));
        StartNSComponents.Add(GetComponent(UNiagaraComponent,n"StartNiagara4"));

        FinishNSComponents.Add(GetComponent(UNiagaraComponent,n"Niagara"));

        LightHouse1 = GetComponent(UNiagaraComponent,n"Niagara_lighthouse");
        LightHouse2 = GetComponent(UNiagaraComponent,n"Niagara_lighthouse1");


        Anim_StepMesh1 = Cast<UStaticMeshComponent>(GetComponent(UStaticMeshComponent,n"Ani_Step01"));
        Anim_StepMesh2 = Cast<UStaticMeshComponent>(GetComponent(UStaticMeshComponent,n"Ani_Step02"));
        Anim_StepMesh3 = Cast<UStaticMeshComponent>(GetComponent(UStaticMeshComponent,n"Ani_Step03"));

        Anim_StepMesh1.SetVisibility(false);
        Anim_StepMesh2.SetVisibility(false);
        Anim_StepMesh3.SetVisibility(false);

        Widget_back = GetComponent(UStaticMeshComponent,n"Widget_back");
        if(Widget_back != nullptr)
        {
            Widget_back.SetVisibility(false);
        }


    }

    void CreateMainWidgetComponent()
    {
        if(MainWidgetComponent == nullptr)
        {   
            MainWidgetComponent = UWidgetComponent::Create(this);
            MainWidgetComponent.AttachToComponent(MainWidgetParent);
            MainWidgetComponent.SetVisibility(false);
            UUserWidget Widget = WidgetBlueprint::CreateWidget(BeaconDACfg.MainUMGClass, TaskUtil::GetPlayerController());
            BandWidget = Cast<URadarBeacon_Band>(Widget);
           
            MainWidgetComponent.SetWidget(BandWidget);
            MainWidgetComponent.SetRelativeTransform(BeaconDACfg.UMGTransform);
            MainWidgetComponent.SetDrawSize(BeaconDACfg.UMGDrawSize);

            if(BandWidget != nullptr)
            {
                BandWidget.SetDevice(this);
                BandWidget.SetColorAndOpacity(FLinearColor(1,1,1,0));
                UWidget TempWidget = BandWidget.FindChildWidget(n"WBP_MissionCom_ConfirmBtn");
                if(TempWidget != nullptr)
                {
                    ConfirmBtnWidget = Cast<UMissionCom_ConfirmBtn>(TempWidget);
                    ConfirmBtnWidget.SetColorAndOpacity(FLinearColor(1,1,1,0));
                }

                UWidget TempWidget2 = BandWidget.FindChildWidget(n"WBP_MissionCom_Position");
                if(TempWidget2 != nullptr)
                {
                    PositionWidget = Cast<UMissionCom_Position>(TempWidget2);
                    PositionWidget.SetColorAndOpacity(FLinearColor(1,1,1,0));
                }
            }
        }
    }

    void RemoveMainWidgetComponent()
    {
        if(MainWidgetComponent != nullptr)
        {
            MainWidgetComponent.DestroyComponent(MainWidgetComponent);
            MainWidgetComponent = nullptr;
        }
    }

    void LoadDataAssetConfig()
    {
        FInteractDeviceConfig Cfg = InteractDeviceUtil::GetDeviceConfig(InteractDeviceConfigID);
        if(!Cfg.DeviceConfig.IsNull() && Cfg.DeviceConfig.IsPending())
        {
            Cfg.DeviceConfig.LoadAsync(FOnSoftObjectLoaded(this, n"OnDataAssetCfgLoaded"));
        }
        else if(!Cfg.DeviceConfig.IsNull() && !Cfg.DeviceConfig.IsPending())
        {
            OnDataAssetCfgLoaded(Cfg.DeviceConfig.Get());
        }
    }

    UFUNCTION()
    private void OnDataAssetCfgLoaded(UObject LoadedObject)
    {
        if(!IsValid(LoadedObject))
        {
            UE_LOG(n"LogNeonInteract",ELogVerbosity::Warning,"ABeaconInteraction::OnDataAssetCfgLoaded: LoadedObject is not Valid");
            return;
        }
        BeaconDACfg = Cast<UBeaconDeviceCfg>(LoadedObject);
        if(IsValid(BeaconDACfg))
        {
            ProgressConfig = BeaconDACfg.ProgressConfig;
            if(!Neon::ActorIsNetModeClient(this))
            {
                RandomizeSampleData();
                if(Beacon != nullptr)
                {
                    Beacon.SetBeaconConfig(BeaconDACfg);
                    Beacon.SetBeaconInteractDevice(this);
                }
            }
            else
            {
                
                if(BandWidget != nullptr)
                {
                    BandWidget.MoveSpeed = BeaconDACfg.MoveSpeed;
                    BandWidget.ErrorRange = BeaconDACfg.ErrorRange;
                }
            }
        }
        else
        {
            UE_LOG(n"LogNeonInteract",ELogVerbosity::Warning,"ABeaconInteraction::OnDataAssetCfgLoaded: UBeaconDeviceCfg is not Valid");
        }
    }

    void RandomizeSampleData()
    {

        if(!IsValid(BeaconDACfg)) return;

        //获取第一步中的振幅差值
        float AmplitudeOffset = BeaconDACfg.ControlAmplitudeOffset_S1;

        //阶段一的SampleWave数据随机生成
        SampleAmplitude_S1 = Math::RandRange(BeaconDACfg.SampleMinAmplitude_S1, BeaconDACfg.SampleMaxAmplitude_S1);
        SampleFrequency_S1 = Math::RandRange(BeaconDACfg.SampleMinFrequency_S1, BeaconDACfg.SampleMaxFrequency_S1);

        UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction SampleAmplitude_S1: " + SampleAmplitude_S1);
        UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction SampleFrequency_S1: " + SampleFrequency_S1);

        float MinAmplitude = BeaconDACfg.SampleMinAmplitude_S1;
        float MaxAmplitude = BeaconDACfg.SampleMaxAmplitude_S1;
        
        // 计算两个可能的有效区间
        // 区间A：比 SampleAmplitude_S1 小至少 AmplitudeOffset
        float RangeA_Min = MinAmplitude;
        float RangeA_Max = SampleAmplitude_S1 - AmplitudeOffset;
        
        // 区间B：比 SampleAmplitude_S1 大至少 AmplitudeOffset
        float RangeB_Min = SampleAmplitude_S1 + AmplitudeOffset;
        float RangeB_Max = MaxAmplitude;

        // 随机选择一个有效的区间来生成值
        TArray<float> ValidRanges;
        if (RangeA_Min <= RangeA_Max)
        {
            ValidRanges.Add(RangeA_Min);
            ValidRanges.Add(RangeA_Max);
            UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction RangeA_Min: " + RangeA_Min + ", RangeA_Max: " + RangeA_Max);
        }
        if (RangeB_Min <= RangeB_Max)
        {
            ValidRanges.Add(RangeB_Min);
            ValidRanges.Add(RangeB_Max);
            UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction RangeB_Min: " + RangeB_Min + ", RangeB_Max: " + RangeB_Max);
        }

        if (ValidRanges.Num() > 0)
        {
            // 随机选择一个区间
            int32 RandomIndex = Math::RandRange(0, (Math::IntegerDivisionTrunc(ValidRanges.Num(), 2)) - 1);
            float RandomMin = ValidRanges[RandomIndex * 2];
            float RandomMax = ValidRanges[RandomIndex * 2 + 1];
            UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction RandomMin: " + RandomMin + ", RandomMax: " + RandomMax);
            
            // 在选定的区间内生成随机值
            ControlAmplitude_S1 = Math::RandRange(RandomMin, RandomMax);
            UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction ControlAmplitude_S1: " + ControlAmplitude_S1);
        }
        else
        {
            // 如果没有找到有效区间（例如，SampleAmplitude_S1 太靠近边界）
            // 提供一个 fallback，直接取一个边界值
            ControlAmplitude_S1 = (SampleAmplitude_S1 < (MinAmplitude + MaxAmplitude) / 2) ? MinAmplitude : MaxAmplitude;
            UE_LOG(n"LogNeonInteract",ELogVerbosity::Warning,"ABeaconInteraction 无法为 ControlAmplitude_S1 找到有效区间，使用 fallback 值: " + ControlAmplitude_S1);
        }

        SampleFrequency_S2 = Math::RandRange(BeaconDACfg.SampleMinFrequency_S2, BeaconDACfg.SampleMaxFrequency_S2);
    }


    UFUNCTION()
	void OnRep_SampleAmplitude_S1(double& OldSampleAmplitude)
	{
        UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction::OnRep_SampleAmplitude_S1: New SampleAmplitude_S1 is " + SampleAmplitude_S1);
        // if(BandWidget != nullptr)
        // {
        //     BandWidget.UpdateWaveValue(BeaconState,SampleAmplitude_S1,SampleFrequency_S1,ControlAmplitude_S1,SampleFrequency_S2);
        // }
	}

    
    UFUNCTION()
	void OnRep_SampleFrequency_S1(double& OldSampleFrequency)
	{
        UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction::OnRep_SampleFrequency_S1:  New SampleFrequency_S1 is " + SampleFrequency_S1);
        // if(BandWidget != nullptr)
        // {
        //     BandWidget.UpdateWaveValue(BeaconState,SampleAmplitude_S1,SampleFrequency_S1,ControlAmplitude_S1,SampleFrequency_S2);
        // }
	}

    UFUNCTION()
	void OnRep_ControlAmplitude_S1(double& OldControlAmplitude)
	{
        UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction::OnRep_ControlAmplitude_S1:  New ControlAmplitude_S1 is " + ControlAmplitude_S1);
        // if(BandWidget != nullptr)
        // {
        //     BandWidget.UpdateWaveValue(BeaconState,SampleAmplitude_S1,SampleFrequency_S1,ControlAmplitude_S1,SampleFrequency_S2);
        // }
	}


    UFUNCTION()
	void OnRep_SampleFrequency_S2(double& OldSampleFrequency_S2)
	{
        UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction::OnRep_SampleFrequency_S2:  New SampleFrequency_S2 is " + SampleFrequency_S2);
        CreateMainWidgetComponent();
        if(BandWidget != nullptr)
        {
            BandWidget.UpdateWaveValue(BeaconState,SampleAmplitude_S1,SampleFrequency_S1,ControlAmplitude_S1,SampleFrequency_S2);
        }
	}

    void SetIsFirstInteract(bool bFirst)
    {
        bFirstInteract = bFirst;
    }

    void UpdateComProgressWidget(int32 Step,int NewCurProgressNum = 1,EMO_ProgressAnimType AnimType = EMO_ProgressAnimType::None)
    {

        if(Step != 3 && AnimType != EMO_ProgressAnimType::None && AnimType != EMO_ProgressAnimType::Out)
        {
            PlayAKSound(BeaconDACfg.PopSound);
        }

        if(PositionWidget != nullptr && ConfirmBtnWidget != nullptr && BeaconDACfg != nullptr)
        {
            // ComProgressWidget.SetVisibility(ESlateVisibility::Collapsed);
            if(Step == 1)
            {
                auto DataS1 = BeaconDACfg.CommonProgressData_S1;
                DataS1.CurProgressNum = NewCurProgressNum;
                DataS1.TotalProgressNum = 3;
                DataS1.AnimType = AnimType;
                PositionWidget.SetProgressData(DataS1);
                ConfirmBtnWidget.SetProgressData(DataS1);
            }
            else if(Step == 2)
            {
                auto DataS2 = BeaconDACfg.CommonProgressData_S2;
                DataS2.AnimType = AnimType;
                PositionWidget.SetProgressData(DataS2);
                ConfirmBtnWidget.SetProgressData(DataS2);
            }
            else if(Step == 3)
            {
                auto DataS3 = BeaconDACfg.CommonProgressData_S3;
                DataS3.AnimType = AnimType;
                PositionWidget.SetProgressData(DataS3);
                ConfirmBtnWidget.SetProgressData(DataS3);
            }
        }
    }

    protected void StartInteract() override
    {
        Super::StartInteract();

        if(!Neon::ActorIsNetModeClient(this))
        {
            if(BeaconState == EBeaconInteractState::Init)
            {
                //在第一次交互时改变状态
                SetCurrentState(EBeaconInteractState::Step1_1);
            }

        }
        else
        {
            if(bFirstInteract)
            {
                if(BeaconDACfg != nullptr)
                {
                    AkGameplay::PostEvent(BeaconDACfg.StartSound,nullptr,0);
                }
                PlayStartNS();
            }
        }

        UpdateWidgetBlock();
    }

    void EndInteract() override
    {
        Super::EndInteract();
        
        UpdateWidgetBlock();
    }

    UFUNCTION()
    void UpdateWidgetBlock()
    {
        if(IsValid(Widget_back))
        {
            Widget_back.SetVisibility(IsInInteract() && InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID, GetWorld()));
        }
    }

    //只转发输入，将所有输入同步到所有客户端
    void Input_InteractDevicePressed(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        Super::Input_InteractDevicePressed(InputActionInstance, InputTag);
        
        if(InputTag == GameplayTags::InputTag_Interact_Device_F)
            return;

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp))
            return;

        InteractComp.Server_BeaconInteractInputPressed(this, BeaconState, InputTag);

    }

    void Input_InteractDeviceReleased(FInputActionInstance InputActionInstance, FGameplayTag InputTag) override
    {
        Super::Input_InteractDeviceReleased(InputActionInstance, InputTag);
        
        if(InputTag == GameplayTags::InputTag_Interact_Device_F)
            return;

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp))
            return;
        InteractComp.Server_BeaconInteractInputReleased(this, BeaconState, InputTag);
    }

    void OnLocalPlayerTakeDamageHandle(FGameplayTag GameTag, FLyraVerbMessage EventData) override
    {
        Super::OnLocalPlayerTakeDamageHandle(GameTag, EventData);

        UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
        if(!IsValid(InteractComp))
            return;
        InteractComp.Server_BeaconInteractInputReleased(this, BeaconState, GameplayTags::InputTag_Interact_Device_F);

    }


    UFUNCTION()
    private void PlayStartNS()
    {
        int32 StartNSArrLen = StartNSComponents.Num();
        int32 StartNSTimeLen = BeaconDACfg.StartNSTime.Num();
        if(StartNsStep < StartNSArrLen && StartNsStep < StartNSTimeLen)
        {
            //隐藏上一个特效
            if(StartNsStep > 0 && StartNsStep - 1 < StartNSArrLen && StartNsStep - 1 < StartNSTimeLen)  
                StartNSComponents[StartNsStep].SetVisibility(false);

            //激活当前特效
            StartNSComponents[StartNsStep].SetVisibility(true);
            StartNSComponents[StartNsStep].Activate(true);

            //下一个计时
            System::SetTimer(this, "PlayStartNS", BeaconDACfg.StartNSTime[StartNsStep], false);

            //标记累加
            StartNsStep++;
        }
        else
        {
            //标志超出，结束
            FinishStartNS();
        }
    }

    private void FinishStartNS()
    {
        //隐藏所有特效
        for(UNiagaraComponent NS : StartNSComponents)
        {
            NS.SetVisibility(false);
        }

        CreateMainWidgetComponent();
        MainWidgetComponent.SetVisibility(true);

        if(BandWidget != nullptr)
        {
            BandWidget.SetColorAndOpacity(FLinearColor(1,1,1,1));
            BandWidget.PlayStartAnim();
        }

        if(PositionWidget != nullptr && ConfirmBtnWidget != nullptr)
        {
            PositionWidget.SetColorAndOpacity(FLinearColor(1,1,1,1));
            ConfirmBtnWidget.SetColorAndOpacity(FLinearColor(1,1,1,1));
            UpdateComProgressWidget(1,1,EMO_ProgressAnimType::Start);
        }


        if(LightHouse1 != nullptr)
        {
            LightHouse1.SetVisibility(true);
            LightHouse1.SetActive(true);
        }
        

        if(LineComp1 != nullptr)
        {
            LineComp1.SetVisibility(true);
        }

        if(BeaconLineWidget1 != nullptr)
        {
            BeaconLineWidget1.SetVisibility(ESlateVisibility::Visible);
            BeaconLineWidget1.PlayStartAnim();
        }

        if(BuildingWidget1 != nullptr)
        {
            BuildingWidget1.SetVisibility(ESlateVisibility::Visible);
            BuildingWidget1.PlayStartAnim();
        }

        if(BeaconPositionWidget1 != nullptr)
        {
            BeaconPositionWidget1.SetVisibility(ESlateVisibility::Visible);
            BeaconPositionWidget1.PlayStartAnim();
        }

        if(Anim_StepMesh1 != nullptr)
        {
            Anim_StepMesh1.SetVisibility(true);
            auto Mat = Anim_StepMesh1.GetMaterial(0);
            Step1DynamicMaterial = Anim_StepMesh1.CreateDynamicMaterialInstance(0);
            Anim_StepMesh1.SetMaterial(0,Step1DynamicMaterial);
            bTick = true;
        }

        if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID,GetWorld()))
        {
            UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
            if(!IsValid(InteractComp))
                return;
            InteractComp.Server_ChangeFirstInteract(this,false);
        }
    }

    void OnBeaconInputPressed(EBeaconInteractState State, FGameplayTag InputTag)
    {
        if(State == EBeaconInteractState::Step3)
        {
            if(InputTag == GameplayTags::InputTag_Interact_Device_Space)
            {
                if(PositionWidget != nullptr && ConfirmBtnWidget != nullptr)
                {
                    UpdateComProgressWidget(3,1,EMO_ProgressAnimType::Out);
                }

                //仅限于交互者执行
                if(InteractDeviceUtil::IsLocalPlayer(TriggerData.InteractPlayerUID,GetWorld()))
                {
                    // if(IsValid(Beacon) && Beacon.BeaconRadius > 0.f)
                    // {
                    //     AGameStateBase GameState = Gameplay::GetGameState();
                    //     if(IsValid(GameState))
                    //     {
                    //         TArray<UScriptNeonMapComponent> MapComponents = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent,true);
                    //         if(MapComponents.Num() > 0)
                    //         {
                    //             UScriptNeonMapComponent MapComponent = MapComponents[0];
                    //             MapComponent.HighlightPOIWithinTheRange(Beacon.GetActorLocation(),Beacon.BeaconRadius);
                    //         }
                    //     }
                    // }
                    DeactiveDevice(false);

                    UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetLocalDeviceComponent(GetWorld());
                    if(!IsValid(InteractComp))
                        return;
                    int NewStateIndex = int(BeaconState) + 1;
                    EBeaconInteractState NewState = EBeaconInteractState(NewStateIndex);
                    InteractComp.Server_ChangeInteractState(this,NewState);
                }

            }
        }

        if(BandWidget != nullptr)
        {
            BandWidget.CurrentInputTag = InputTag;
            BandWidget.CurrentState = State;
        }


        if(BeaconDACfg != nullptr)
        {
            if(State == EBeaconInteractState::Step1_1 || State == EBeaconInteractState::Step1_2 || State == EBeaconInteractState::Step1_3)
            {
                if(InputTag == GameplayTags::InputTag_Interact_Device_W)
                {
                    PlayAKSound(BeaconDACfg.SineWSound);
                }
                else if(InputTag == GameplayTags::InputTag_Interact_Device_S)
                {
                    PlayAKSound(BeaconDACfg.SineSSound);
                }
            }

            if(State == EBeaconInteractState::Step2)
            {
                if(InputTag == GameplayTags::InputTag_Interact_Device_A)
                {
                    PlayAKSound(BeaconDACfg.SineASound);
                }
                else if(InputTag == GameplayTags::InputTag_Interact_Device_D)
                {
                    PlayAKSound(BeaconDACfg.SineDSound);
                }
            }

            if(State == EBeaconInteractState::Step3)
            {
                if(InputTag == GameplayTags::InputTag_Interact_Device_Space)
                {
                    PlayAKSound(BeaconDACfg.ConfirmSound);
                }
            }
        }

        if(PositionWidget != nullptr && ConfirmBtnWidget != nullptr)
        {

            if(State == EBeaconInteractState::Step1_1 || State == EBeaconInteractState::Step1_2 || State == EBeaconInteractState::Step1_3)
            {
                if(InputTag != GameplayTags::InputTag_Interact_Device_W && InputTag != GameplayTags::InputTag_Interact_Device_S)
                {
                    return;
                }
            }

            if(State == EBeaconInteractState::Step2)
            {
                if(InputTag != GameplayTags::InputTag_Interact_Device_A && InputTag != GameplayTags::InputTag_Interact_Device_D)
                {
                    return;
                }
            }

            if(State == EBeaconInteractState::Step3)
            {
                if(InputTag != GameplayTags::InputTag_Interact_Device_Space)
                {
                    return;
                }
            }

            PositionWidget.PlayAnimBy(EMO_ProgressAnimType::Press); 
            ConfirmBtnWidget.PlayAnimBy(EMO_ProgressAnimType::Press);
        }

    }

    void OnBeaconInputReleased(EBeaconInteractState State, FGameplayTag InputTag)
    {
        if(BandWidget != nullptr)
        {
            BandWidget.CurrentInputTag = GameplayTags::InputTag_Interact_Device_F;
            BandWidget.CurrentState = State;
        }

        if(State != EBeaconInteractState::Step3 || State != EBeaconInteractState::Completed)
        {
            PlayAKSound(BeaconDACfg.SineStopSound);
        }
    }

    //通过UI事件来修改状态
    void SetCurrentState(EBeaconInteractState NewState)
    {
        BeaconState = NewState;
        //只有前两个阶段才需要交互
        if(BeaconState != EBeaconInteractState::Step3 && BeaconState != EBeaconInteractState::Completed)
        {
            RandomizeSampleData();
        }
        if(Beacon != nullptr)
        {
            Beacon.SetPlayAnimation(NewState);
        }
    }

    UFUNCTION()
    void OnRep_BeaconState(EBeaconInteractState& OldState)
    {
        UE_LOG(n"LogNeonInteract",ELogVerbosity::Log,"ABeaconInteraction::OnRep_BeaconState: New BeaconState is " + BeaconState);
        if(BandWidget != nullptr)
        {
            BandWidget.CurrentState = BeaconState;
            BandWidget.TipsWidget = ComTipsWidget;
        }

        if(BeaconState == EBeaconInteractState::Step3)
        {
            PlayAKSound(BeaconDACfg.PopFinalSound);
        }

        if(ProgressConfig.Contains(BeaconState))
        {
            int32 CurrentStepNum = ProgressConfig[BeaconState];

            int32 TotalStepNum = ProgressConfig.Num();

            PositionWidget.SetTaskNum(CurrentStepNum,TotalStepNum);

        }
        
        ChangeNiagaraState(BeaconState);

        ChangeComProgressWidget(BeaconState);


    }

    void ChangeComProgressWidget(EBeaconInteractState State)
    {
        switch(State)
        {
            case EBeaconInteractState::Step1_1:
                break;
            case EBeaconInteractState::Step1_2:
                UpdateComProgressWidget(1,2,EMO_ProgressAnimType::Refresh);
                break;
            case EBeaconInteractState::Step1_3:
                UpdateComProgressWidget(1,3,EMO_ProgressAnimType::Refresh);
                break;
            case EBeaconInteractState::Step2:
                UpdateComProgressWidget(2,1,EMO_ProgressAnimType::Refresh);
                break;
            case EBeaconInteractState::Step3:
                UpdateComProgressWidget(3,1,EMO_ProgressAnimType::Refresh);
                break;
            case EBeaconInteractState::Completed:
                break;
            default:
                break;
        }
    }


    void ChangeNiagaraState(EBeaconInteractState State)
    {
        switch(State)
        {
            case EBeaconInteractState::Step2:

                //先隐藏上一步的
                if(BeaconLineWidget1 != nullptr)
                {
                    BeaconLineWidget1.PlayOutAnim();
                }

                if(BuildingWidget1 != nullptr)
                {
                    BuildingWidget1.PlayOutAnim();
                }

                if(BeaconPositionWidget1 != nullptr)
                {
                    BeaconPositionWidget1.PlayOutAnim();
                }

                if(Anim_StepMesh1 != nullptr)
                {
                    bTick = false;
                    Anim_StepMesh1.SetVisibility(false);
                }

                if(LineComp1 != nullptr)
                {
                    LineComp1.SetVisibility(false);
                }

                //显示下一步的
                if(LineComp2 != nullptr)
                {
                    LineComp2.SetVisibility(true);
                }

                if(BeaconLineWidget2 != nullptr)
                {
                    BeaconLineWidget2.SetVisibility(ESlateVisibility::Visible);
                    BeaconLineWidget2.PlayStartAnim();
                }

                if(BuildingWidget2 != nullptr)
                {
                    BuildingWidget2.SetVisibility(ESlateVisibility::Visible);
                    BuildingWidget2.PlayStartAnim();
                }

                if(BeaconPositionWidget2 != nullptr)
                {
                    BeaconPositionWidget2.SetVisibility(ESlateVisibility::Visible);
                    BeaconPositionWidget2.PlayStartAnim();
                }

                if(Anim_StepMesh2 != nullptr)
                {
                    Anim_StepMesh2.SetVisibility(true);
                    auto Mat = Anim_StepMesh2.GetMaterial(0);
                    Step2DynamicMaterial = Anim_StepMesh2.CreateDynamicMaterialInstance(0);
                    Anim_StepMesh2.SetMaterial(0,Step2DynamicMaterial);
                    bTick = true;
                }

                break;
            case EBeaconInteractState::Step3:

                //先隐藏上一步的
                if(BeaconLineWidget2 != nullptr)
                {
                    BeaconLineWidget2.PlayOutAnim();
                }

                if(BuildingWidget2 != nullptr)
                {
                    BuildingWidget2.PlayOutAnim();
                }

                if(BeaconPositionWidget2 != nullptr)
                {
                    BeaconPositionWidget2.PlayOutAnim();
                }

                if(Anim_StepMesh2 != nullptr)
                {
                    Anim_StepMesh2.SetVisibility(false);
                    bTick = false;
                }

                if(LineComp2 != nullptr)
                {
                    LineComp2.SetVisibility(false);
                }

                if(LightHouse1 != nullptr)
                {
                    LightHouse1.SetActive(false);
                    LightHouse1.SetVisibility(false);
                }

                //显示下一步的

                if(LightHouse2 != nullptr)
                {
                    LightHouse2.SetVisibility(true);
                    LightHouse2.SetActive(true);
                }

                if(LineComp3 != nullptr)
                {
                    LineComp3.SetVisibility(true);
                }

                if(BeaconLineWidget3 != nullptr)
                {
                    BeaconLineWidget3.SetVisibility(ESlateVisibility::Visible);
                    BeaconLineWidget3.PlayStartAnim();
                }

                if(BuildingWidget3 != nullptr)
                {
                    BuildingWidget3.SetVisibility(ESlateVisibility::Visible);
                    BuildingWidget3.PlayStartAnim();
                }

                if(BeaconPositionWidget3 != nullptr)
                {
                    BeaconPositionWidget3.SetVisibility(ESlateVisibility::Visible);
                    BeaconPositionWidget3.PlayStartAnim();
                }

                if(Anim_StepMesh3 != nullptr)
                {
                    Anim_StepMesh3.SetVisibility(true);
                    auto Mat = Anim_StepMesh3.GetMaterial(0);
                    Step3DynamicMaterial = Anim_StepMesh3.CreateDynamicMaterialInstance(0);
                    Anim_StepMesh3.SetMaterial(0,Step3DynamicMaterial);
                    bTick = true;
                }
                break;
            case EBeaconInteractState::Completed:

                if(FinishNSComponents.Num() > 0)
                {
                    FinishNSComponents[0].SetVisibility(true);
                    FinishNSComponents[0].SetActive(true);
                }

                if(ComCompletedWidget != nullptr)
                {
                    ComCompletedWidget.SetVisibility(ESlateVisibility::Visible);
                    ComCompletedWidget.SetTipsText("Device_Beacon_Title_Complete");
                    ComCompletedWidget.PlayAnimBy(EMO_ProgressAnimType::Start);
                }

                if(BeaconLineWidget3 != nullptr)
                {
                    BeaconLineWidget3.PlayOutAnim();
                }

                if(BuildingWidget3 != nullptr)
                {
                    BuildingWidget3.PlayOutAnim();
                }

                if(BeaconPositionWidget3 != nullptr)
                {
                    BeaconPositionWidget3.PlayOutAnim();
                }

                if(Anim_StepMesh3 != nullptr)
                {
                    Anim_StepMesh3.SetVisibility(false);
                }

                if(LineComp3 != nullptr)
                {
                    LineComp3.SetVisibility(false);
                }


                break;

            default:
                break;
        }
    }


    void PlayAKSound(UAkAudioEvent Audio)
    {
        AkGameplay::PostEvent(Audio,this,0);
    }
}