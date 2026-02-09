class UTips_LightningStormWarning_AS : UWndBase
{
    UPROPERTY()
    UImage ImgIcon;
    UPROPERTY()
    UCommonTextBlock TxtWorning;
    UPROPERTY()
    UCommonTextBlock TxtTitleShadow;
    UPROPERTY()
    UCommonTextBlock TxtTitle;
    UCanvasPanel FrameTop;
    
    UPROPERTY()
	UWidgetAnimation AnimStart;
    UPROPERTY()
	UWidgetAnimation AnimWarning;
    UPROPERTY()
	UWidgetAnimation AnimOut;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ImgIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgIcon"));
        TxtWorning = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtWorning"));
        TxtTitleShadow = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitleShadow"));
        TxtTitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        AnimStart  = UMGWidget.GetAnimationByName(n"AnimStart");
        AnimWarning  = UMGWidget.GetAnimationByName(n"AnimWarning");
        AnimOut  = UMGWidget.GetAnimationByName(n"AnimOut");
        TxtWorning.SetText(NeonL10N::GetCodeText("WeatherTips_Title01"));

        SetCanAutoActivateWidgetOnWndShow(false);

        FrameTop = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameTop"));
        SetFrameTop(GameMainWndName::LightingStormWarning);
    }

    void SetFrameTop(FName WndName)
    {
        FNeonHudTipLocation HudTipLocation = DTConfigUtil::GetHudTipLocationConfig(WndName);
        if(HudTipLocation.Pos != FVector2D::ZeroVector)
        {
            FrameTop.SetRenderTranslation(HudTipLocation.Pos);
        }
    }

    void ShowWeatherUI(bool bIsSpawn)
    {
        UTips_LightningStormWarning TipsWidget = Cast<UTips_LightningStormWarning>(UMGWidget);
        if(bIsSpawn)
        {
            _PlayLoopAnim();
            _SetWeatherUI("WeatherStormTips_Title02", TipsWidget.IsIcon);
        }
        else
        {
            _PlayStartAnim();
            _SetWeatherUI("WeatherStormTips_Title01", TipsWidget.WillIcon);
        }
    }

    private void _SetWeatherUI(FString Str, UTexture2D InTexture2D)
    {
        TxtTitle.SetText(NeonL10N::GetCodeText(Str));
        TxtTitleShadow.SetText(NeonL10N::GetCodeText(Str));
        if(InTexture2D !=nullptr)
        {
            ImgIcon.SetBrushFromTexture(InTexture2D);
        }
    }

    private void _PlayLoopAnim()
    {
        UMGWidget.StopAllAnimations();
        PlayUIAnimation(n"AnimWarning",0);
    }

    private void _PlayStartAnim()
    {
        UMGWidget.StopAllAnimations();
        PlayUIAnimation(n"AnimStart",1);
    }

    void PlayOutAnim()
    {
        UMGWidget.StopAllAnimations();
        PlayUIAnimation(n"AnimOut",1);
    }
}   