class UMarkDotContain : UWndBase
{
    APlayerController PlayerController = nullptr;
    UMarkMgr MarkMgr;

    UPROPERTY(BindWidget)
    UCanvasPanel Container;

    TArray<UUserWidget> MarkItemList;

    float ScreenScale = 1;
    float ScreenWidth = 1;
    float ScreenHight = 1;
    int MarkMode = 0;
    UUMGMarkDotContain MarkDotWidgetRoot;
    private const FName _TickTag = n"_TickTag";

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        Container = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"Container"));
        MarkDotWidgetRoot = Cast<UUMGMarkDotContain>(UMGWidget);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        PlayerController = Gameplay::GetPlayerController(0);
        MarkMgr = UMarkMgr::Get();
        MarkMode = MarkUtil::GetMarkValueConfig().MarkMode;
        _ResizeFuc(GameplayTags::Event_UI_OnViewPortResize, FOnViewportResizedParam());

        ULyraUIManagerSubsystem::Get().OnViewportResizedDelegate.AddUFunction(this, n"_OnViewportResized");

        UGameplayMessageSubsystem::Get().RegisterListener(
            GameplayTags::Event_UI_OnViewPortResize,
            this,
            n"_ResizeFuc",
            FOnViewportResizedParam());

        SetData();
        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag);
        TickMgr.RegisterTick(_TickTag, 0, FOnCommonTickFired(this, n"_UpdateItemPosition"));
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        MarkItemList.Empty();
        Container.ClearChildren();
        GetOrCreateTickContainer().UnRegisterTick(_TickTag);
    }

    UFUNCTION()
    private void _ResizeFuc(FGameplayTag ActualTag, FOnViewportResizedParam InParam)
    {
        ScreenScale = WidgetLayout::GetViewportScale();
        FVector2D ViewportSize = WidgetLayout::GetViewportSize();
        FVector2D RealViewportSize = ViewportSize / ScreenScale;
        ScreenWidth = Math::FloorToFloat(RealViewportSize.X);
        ScreenHight = Math::FloorToFloat(RealViewportSize.Y);
    }

    UFUNCTION()
    private void _OnViewportResized()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            GPMSubSystem.BroadcastMessage(GameplayTags::Event_UI_OnViewPortResize, FOnViewportResizedParam());
        }
    }

    private void SetData()
    {
        // if(MarkMode == 0)
        //     return;
        UUserWidget Widget = WidgetBlueprint::CreateWidget(MarkDotWidgetRoot.BpPath, PlayerController);
        if(Widget != nullptr)
        {
            MarkItemList.Add(Widget);
            Container.AddChild(Widget);
            ViewUtil::SetActive(Widget, true);
        }
    }

    UFUNCTION()
    private void _UpdateItemPosition(float32 DeltaSec)
    {
        // if(MarkMode == 0)
        //     return;
        if(PlayerController != nullptr && PlayerController.GetControlledPawn() != nullptr)
        {
            ViewUtil::SetPosition(MarkItemList[0], MarkUtil::GetMousePosition() / ScreenScale);
            ViewUtil::SetActive(MarkItemList[0], true);
        }
    }
}