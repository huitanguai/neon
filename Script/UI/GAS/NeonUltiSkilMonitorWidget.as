// 战略大招监视器基类
class UNeonUltiSkillMonitorWidget : UUMGExtUserWidget
{
    // 监控名称
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTitle;

    UPROPERTY(BindWidget)
    UBorder BorderContent;


    //Open/Close
    UPROPERTY(BlueprintReadWrite, Category="MissileMonitor|condig")
    FGameplayTag StateChange;
    //TileUpdate
    UPROPERTY(BlueprintReadWrite, Category="MissileMonitor|condig")
    FGameplayTag TitleUpdate;

    UPROPERTY(BlueprintReadWrite, Category="MissileMonitor|Runtime")
    UUserWidget ContentInstance;

    // 使用事件句柄
    FGameplayMessageListenerHandle StateChangeEventHandle;
    FGameplayMessageListenerHandle TitleUpdateEventHandle;


    // 预构造函数
    UFUNCTION(BlueprintOverride)
    void PreConstruct(bool IsDesignTime)
    {
    }

    // 构造函数
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        SetVisibility(ESlateVisibility::Collapsed);
        ListenMonitorChangeMessgae();
    }

    // 析构
    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        StateChangeEventHandle.Unregister();
        TitleUpdateEventHandle.Unregister();
    }

    // 渐入动画, 由蓝图实现
    UFUNCTION(BlueprintEvent)
    void PlayAnimStart()
    {
    }

    // 淡出动画, 由蓝图实现
    UFUNCTION(BlueprintEvent)
    void PlayAnimOut()
    {

    }

    UFUNCTION(BlueprintEvent)
    void PlayAnimStart_Script()
    {
        PlayAnimStart();
    }


     UFUNCTION(BlueprintEvent)
    void PlayAnimOut_Script()
    {
        ContentInstance = nullptr;
        PlayAnimOut();
    }

    void ListenMonitorChangeMessgae()
    {
        StateChangeEventHandle = UGameplayMessageSubsystem::Get().RegisterListener(
			StateChange,
			this,
			n"HandleStateChange",
			FNeonStatusMonitorChangeMessageData()
		);

        TitleUpdateEventHandle = UGameplayMessageSubsystem::Get().RegisterListener(
            TitleUpdate,
            this,
            n"HandleTitleUpdate",
            FNeonStatusMonitorUpdateTitleStringMessageData()
		);
    }

    // 处理大招发射事件
    UFUNCTION()
    void HandleStateChange(FGameplayTag InTag, FNeonStatusMonitorChangeMessageData InEventData)
    {
        if(InEventData.IsOpen)
        {
            if(!IsValid(ContentInstance))
            {
                PlayAnimStart_Script();
            }
            BorderContent.ClearChildren();
      
            SetVisibility(ESlateVisibility::HitTestInvisible);
            ContentInstance =  WidgetBlueprint::CreateWidget(InEventData.ContentWidgetClass, GetOwningPlayer());
            UNeonUltiSkilMonitorContentBase ContenWidget = Cast<UNeonUltiSkilMonitorContentBase>(ContentInstance);
            if(IsValid(ContenWidget))
            {
                ContenWidget.SetOwnerContentWidget(this);
            }
            BorderContent.AddChild(ContentInstance);
            TxtTitle.SetText(InEventData.Title);
        }
        else
        {
            if(IsValid(ContentInstance))
            {
                if(ContentInstance.GetClass() == InEventData.ContentWidgetClass && !InEventData.CloseByContentTrigger)
                {
                    BorderContent.ClearChildren();
                    PlayAnimOut_Script();
                }
            }
        }
    }


    UFUNCTION()
    void HandleTitleUpdate(FGameplayTag InTag, FNeonStatusMonitorUpdateTitleStringMessageData InLaunchData)
    {
        TxtTitle.SetText(InLaunchData.TitleString);
    }

    UFUNCTION()
    void ContentChildCallEndWidget()
    {
        BorderContent.ClearChildren();
        PlayAnimOut_Script();
    }
}