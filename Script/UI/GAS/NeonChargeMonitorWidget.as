// 大招充能器监视器
class UNeonChargerMonitorWidget : UUMGExtUserWidget
{
    // 图标
    UPROPERTY(BindWidget)
    UImage ImgIcon;

    UPROPERTY(BindWidget)
    UBorder BorderCorner;

    // 倒计时
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTime;

    // 品质图标配置
    UPROPERTY(EditDefaultsOnly, Category="Config")
    TMap<EItemQuality, TSoftObjectPtr<UTexture2D>> QualityIcon;

    // 品质颜色配置
    UPROPERTY(EditDefaultsOnly, Category="Config")
    TMap<EItemQuality, FLinearColor> QualityColor;

    UPROPERTY(EditDefaultsOnly, Category="Config")
    FGameplayTag UsingEventTag;


    FGameplayMessageListenerHandle UsingEventHandle;


    // 局部变量
    float DurationTime  = 0.0f;
    bool bStartTick = false;

    // 预构造函数
    UFUNCTION(BlueprintOverride)
    void PreConstruct(bool IsDesignTime)
    {
    }

    // 构造函数
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        UsingEventHandle = UGameplayMessageSubsystem::Get().RegisterListener(
			UsingEventTag,
			this,
			n"OnUsingEvent",
			FUltiChargerUsingEvent()
		);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        UsingEventHandle.Unregister();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        if (bStartTick)
        {
            if (DurationTime>0.0f)
            {
                DurationTime-=InDeltaTime;
                RefreshDuration();
            }
            else
            {
                PlayAnimOut();
                bStartTick = false;
            }

        }
    }

    UFUNCTION()
    void OnUsingEvent(FGameplayTag Channel,FUltiChargerUsingEvent EventData)
    {
        switch(EventData.UsingState)
        {
            case EUltiChargerUsingState::Start:
                    OnUsingStart(Channel,EventData);
                    break;
             case EUltiChargerUsingState::Pause:
                    OnUsingPause(Channel,EventData);
                    break;
            case EUltiChargerUsingState::End:
                    OnUsingPause(Channel,EventData);
                    break;
            default:
                    break;
        }
    }

    UFUNCTION()
    void OnUsingStart(FGameplayTag Channel,FUltiChargerUsingEvent EventData)
    {
        InitChargerMonitor(EventData.Quality,EventData.DurationTime);
    }

    UFUNCTION()
    void OnUsingPause(FGameplayTag Channel,FUltiChargerUsingEvent EventData)
    {
        
    }

    UFUNCTION()
    void OnUsingEnd(FGameplayTag Channel,FUltiChargerUsingEvent EventData)
    {
        
    }



    // 蓝图覆写
    UFUNCTION(BlueprintEvent)
    void PlayAnimStart()
    {
    }

    // 蓝图覆写
    UFUNCTION(BlueprintEvent)
    void PlayAnimOut()
    {
    }

    UFUNCTION(BlueprintEvent)
    void PlayAnimProgress(float InDuration)
    {
    }

    void InitChargerMonitor(EItemQuality InQuality, float InDuration)
    {
        DurationTime = InDuration;
        // 开始计时
        bStartTick = InDuration>0.0f;
        if (bStartTick)
        {
            // 刷新持续时间
            RefreshDuration();
            SetChargerIcon(InQuality);
            PlayAnimStart();
            PlayAnimProgress(InDuration);
        }
    }

    void RefreshDuration()
    {
        FString DurationStr = FloatTruncate(DurationTime)+"s";
        TxtTime.SetText(FText::FromString(DurationStr));
    }

    FString FloatTruncate(float InDuration)
    {
        // 1. 乘以10，将需要保留的小数位移到整数部分
        float Temp = InDuration*10.0f;

        // 2. 转换为整数，直接截断小数部分
        int TruncatedInt = int(Temp);

        // 3. 再除以10.0，变回浮点数
        float TruncatedFloat = TruncatedInt / 10.0f;

        // 4. 转换为字符串
        FString ResultString = f"{TruncatedFloat}";

        return ResultString;
    }

    // 设置充能器图标
    void SetChargerIcon(EItemQuality InQuality)
    {
        if (IsValid(ImgIcon))
        {
            TSoftObjectPtr<UTexture2D> IconTexture;
            QualityIcon.Find(InQuality, IconTexture);
            if (IsValid(IconTexture.Get()))
            {
                ImgIcon.SetBrushFromSoftTexture(IconTexture);
            }
        }

        if (IsValid(BorderCorner))
        {
            FLinearColor Color;
            bool bFind = QualityColor.Find(InQuality, Color);
            if (bFind)
            {
                BorderCorner.SetContentColorAndOpacity(Color);
            }
        }
    }
}