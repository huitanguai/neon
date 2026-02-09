
/** 通用技能预警标识 */
UCLASS()
class ANeonScriptSkillWarningSign : ANeonSkillWarningSign
{
// #region REGION Config
    // 控件蓝图类
    UPROPERTY(EditDefaultsOnly, Category="Config")
    TSubclassOf<UUserWidget> WarningWidgetClass;
    
    // 导弹发射事件
    UPROPERTY(EditDefaultsOnly, Category="Config")
    FGameplayTag LaunchEventTag;
    
    // 预警标识事件
    UPROPERTY(EditDefaultsOnly, Category="Config")
    FGameplayTag WarningEventTag;

    // 地面光波特效
    UPROPERTY(EditDefaultsOnly, Category="Config")
    TSoftObjectPtr<UNiagaraSystem> LightWavesEffect;

    // 倒计时Widget可视范围半径缩放比例
    UPROPERTY(EditDefaultsOnly, Category="Config")
    float CountDownVisiableRadiusRate = 1.5f;
// #region REGION Config

    // 导弹飞行事件句柄
    FGameplayMessageListenerHandle LaunchEventHandle;

    // 地面光波特效
    UNiagaraComponent WaveNiagComp;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        // 权威端监听
        if (HasAuthority())
        {
            ListenMissileEvent();
        }

        // 客户端抛出事件
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            LoadAysncEffectAsset(LightWavesEffect);
            SendWarningSignMessage(true);
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        // 客户端抛出事件
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            SendWarningSignMessage(false);
        }

        if (IsValid(WaveNiagComp))
        {
            WaveNiagComp.Deactivate();
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if (Neon::IsClientOrStandalone(GetWorld()))
        {
            UpdateVisiableByDist();
        }
    }

    // 异步加载特效资产
    UFUNCTION()
    void LoadAysncEffectAsset(TSoftObjectPtr<UNiagaraSystem> Effect)
    {
        if (!(Effect.IsNull()))
        {
            if (Effect.IsPending())
            {
                Effect.LoadAsync(FOnSoftObjectLoaded());
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnRep_BeaconConfig()
    {
        // 数据同步后再创建特效, 距离太远需要不显示
        CreateWarningSign();
    }

    // 初始化UI
    void CreateWarningSign()
    {
        if (BeaconConfig.bShowWarningCountDown)
        {
            // 创建控件, 并设置到控件组件. 屏幕空间
            auto LocalPC = Neon::GetLocalPlayerController(GetWorld());
            auto WidgetInst = WidgetBlueprint::CreateWidget(WarningWidgetClass, LocalPC);
            if (IsValid(WidgetInst) && IsValid(WidgetComp))
            {
                WidgetComp.SetWidget(WidgetInst);
                auto CoolDownWidget = Cast<UNeonSkillCountDownWidget>(WidgetInst);
                if (IsValid(CoolDownWidget))
                {
                    if (CountDownDuration != 0.0f)
                    {
                        // 优先使用主动设置的数值
                        CoolDownWidget.InitTimer(CountDownDuration);
                    }
                    else
                    {
                        // 读取配置表数值
                        CoolDownWidget.InitTimer(BeaconConfig.CountDownDuration);
                    }
                }
            }
        }
        
        // 创建地面光波特效
        WaveNiagComp = Niagara::SpawnSystemAtLocation(LightWavesEffect.Get(), GetActorLocation());
        if (IsValid(WaveNiagComp))
        {
            // 设置参数
            WaveNiagComp.SetVariableFloat(n"LifeTime", 30.0f);
            WaveNiagComp.SetVariableFloat(n"Radius", BeaconConfig.MaxWarningRadius*2.0f);
            WaveNiagComp.SetVariableFloat(n"Speed", BeaconConfig.WaveDiffusionRate*2.0f);

            if (IsValid(BeaconConfig.WaveDiffusionCurve))
            {
                WaveNiagComp.SetNiagaraVariableObject(f"SpeedCurve", BeaconConfig.WaveDiffusionCurve);
            }
        }
    }

    void ListenMissileEvent()
    {
        // 监听导弹飞行事件
        LaunchEventHandle = UGameplayMessageSubsystem::Get().RegisterListener(
            LaunchEventTag,
            this,
            n"HandleLaunchEvent",
            FMissileLaunchEvent()
		);
    }

    // 处理导弹飞行事件
    UFUNCTION()
    void HandleLaunchEvent(FGameplayTag InTag, FMissileLaunchEvent InLaunchData)
    {
        // 通过落点来过滤当前预警标识的事件
        float Dist = SignPoint.Distance(InLaunchData.HomingLocation);
        if (BeaconConfig.PayloadType!=InLaunchData.MissileType && Dist>10.0f)
        {
            return;
        }

        bool bCompleted = false;
        // 核弹
        if (InLaunchData.MissileType==EEmitPayload::Nuke && InLaunchData.MissileStage==ENeonMissileStage::Complete)
        {
            bCompleted = true;
        }
        // 广域电网
        if (InLaunchData.MissileType==EEmitPayload::ElecTower && InLaunchData.MissileStage==ENeonMissileStage::Complete && InLaunchData.bIsLastOne)
        {
            bCompleted = true;
        }

        // 自动索敌
        if (InLaunchData.MissileType==EEmitPayload::AutoHoming && InLaunchData.MissileStage==ENeonMissileStage::Complete)
        {
            bCompleted = true;
        }

        // 地狱火
        if (InLaunchData.MissileType==EEmitPayload::HellFire && InLaunchData.MissileStage==ENeonMissileStage::ToComplete)
        {
            bCompleted = true;
        }

        if (bCompleted)
        {
            // 导弹落地, 执行销毁逻辑
            OnCompleted();
        }
    }

    void OnCompleted()
    {
        // 销毁预警标识实例
        SetLifeSpan(0.5f);
    }

    void SendWarningSignMessage(bool bEnableSign)
    {
        UGameplayMessageSubsystem GameplayMessageSubsystem = UGameplayMessageSubsystem::Get();
        if (IsValid(GameplayMessageSubsystem))
        {
            FSkillWarningSignEvent SignEvent;
            SignEvent.SignPoint = GetActorLocation();
            SignEvent.MaxWaveRadius = BeaconConfig.MaxWarningRadius;
            SignEvent.bEnableSign = bEnableSign;
            
			// 抛出事件
            GameplayMessageSubsystem.BroadcastMessage(WarningEventTag, SignEvent);
        }
    }

    // 根据距离控制可视性
    void UpdateVisiableByDist()
    {
        auto LocalPlayer = Gameplay::GetPlayerCharacter(0);
        if (IsValid(LocalPlayer))
        {
            float DistXY = GetActorLocation().DistXY(LocalPlayer.GetActorLocation());
            if (DistXY > BeaconConfig.MaxWarningRadius*CountDownVisiableRadiusRate)
            {
                // 超过最大距离, 隐藏 Widget
                WidgetComp.SetVisibility(false);
            }
            else
            {
                // 正常显示 倒计时Widget
                WidgetComp.SetVisibility(true);
            }
        }
    }
}   