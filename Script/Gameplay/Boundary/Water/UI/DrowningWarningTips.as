class UDrowningWarningTips : UWndBase
{
    UPROPERTY()
    UWidgetAnimation AnimStart;
    UPROPERTY()
    UWidgetAnimation AnimLoop;
    UPROPERTY()
    UWidgetAnimation AnimOut;
    UCanvasPanel FrameTop;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        SetCanAutoActivateWidgetOnWndShow(false);
        AnimStart  = UMGWidget.GetAnimationByName(n"AnimStart");
        AnimLoop  = UMGWidget.GetAnimationByName(n"AnimLoop");
        AnimOut  = UMGWidget.GetAnimationByName(n"AnimOut");

        FrameTop = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameTop"));
        SetFrameTop(GameMainWndName::DrowningWarningTip);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UMGWidget.PlayAnimationReverse(AnimStart, 5.f);
    }

    void SetFrameTop(FName WndName)
    {
        FNeonHudTipLocation HudTipLocation = DTConfigUtil::GetHudTipLocationConfig(WndName);
        if(HudTipLocation.Pos != FVector2D::ZeroVector)
        {
            FrameTop.SetRenderTranslation(HudTipLocation.Pos);
        }
    }

    void ShowWarningUI()
    {   
        UMGWidget.StopAllAnimations();

        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"OnAnimStartFinished");
        UMGWidget.BindToAnimationFinished(AnimStart, InDelegate);
        PlayUIAnimation(n"AnimStart", 1);
    }

    UFUNCTION()
    private void OnAnimStartFinished()
    {
        UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
        PlayUIAnimation(n"AnimLoop", 0);
    }

    void CloseUI()
    {
        if(UMGWidget.IsAnimationPlaying(AnimOut))
        {
            return;
        }

        HideWithAni(n"AnimOut");
    }

    
}