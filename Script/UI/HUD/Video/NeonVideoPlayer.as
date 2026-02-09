UCLASS()
class UNeonVideoPlayerWnd : UWndBase
{   
    private const int32 WIDGET_INDEX_PAUSE = 0;
    private const int32 WIDGET_INDEX_PLAY = 1;
    
    private UButton BtnClose;
    private UButton BtnPlay;
    private UButton BtnMute;
    private UImage VideoImage;
    private UCommonActivatableWidgetSwitcher WidgetSwitcher;
    
    UFUNCTION(BlueprintOverride)
    protected void OnCreated()
    {
        VideoImage = Cast<UImage>(UMGWidget.FindChildWidget(n"VideoImage"));
        BtnClose = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnClose"));
        BtnPlay = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnPlay"));
        BtnMute = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnMute"));
        WidgetSwitcher = Cast<UCommonActivatableWidgetSwitcher>(UMGWidget.FindChildWidget(n"WidgetSwitcher"));

        if(BtnClose.IsValid_())
        {
            BtnClose.OnClicked.AddUFunction(this, n"OnClickClose");
        }
        if(BtnPlay.IsValid_())
        {
            BtnPlay.OnClicked.AddUFunction(this, n"OnClickPlay");
        }
        if(BtnMute.IsValid_())
        {
            BtnMute.OnClicked.AddUFunction(this, n"OnClickMute");
        }
    }

    UFUNCTION(BlueprintOverride)
    protected void OnPreDestroy()
    {
        if(BtnClose.IsValid_())
        {
            BtnClose.OnClicked.Unbind(this, n"OnClickClose");
        }
        if(BtnPlay.IsValid_())
        {
            BtnPlay.OnClicked.Unbind(this, n"OnClickPlay");
        }
        if(BtnMute.IsValid_())
        {
            BtnMute.OnClicked.Unbind(this, n"OnClickMute");
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        // 获取窗口数据，如果存在有效的媒体标签则使用，否则使用默认标签
        auto ThisWndData = Cast<UNeonVideoPlayerWndData>(WndData);
        FName PlayTag = MediaTagName::Test1;
        if(ThisWndData.IsValid_() && ThisWndData.MediaTagName != NAME_None)
        {
            PlayTag = ThisWndData.MediaTagName;
        }
        UVideoMgr::Get().PlayMediaByTagWithCallBack(PlayTag, VideoImage, true);
        UpdateVideoState();
        UpdateMuteButtonVisibility(PlayTag);
    }

    UFUNCTION()
    void OnClickClose()
    {
        UVideoMgr::Get().CloseMedia();
        ViewUtil::HideWnd(GameMainWndName::NeonVideoPlayer);
    }

    UFUNCTION()
    void OnClickPlay()
    {
        UVideoMgr::Get().PlayMedia();
        UpdateVideoState();
    }

    UFUNCTION()
    void OnClickMute()
    {   
        UVideoMgr::Get().MuteMedia();
    }

    UFUNCTION()
    void UpdateVideoState()
    {
        if(!WidgetSwitcher.IsValid_())
        {
            return;
        }

        if(UVideoMgr::Get().IsPlaying())
        {
            WidgetSwitcher.SetActiveWidgetIndex(WIDGET_INDEX_PLAY);
        }
        else
        {
            WidgetSwitcher.SetActiveWidgetIndex(WIDGET_INDEX_PAUSE);
        }   
    }

    UFUNCTION()
    void UpdateMuteButtonVisibility(FName InMediaTag)
    {
        if(!BtnMute.IsValid_())
        {
            return;
        }

        bool bHasSound = UVideoMgr::Get().HasMediaSound(InMediaTag);
        if(bHasSound)
        {
            BtnMute.SetVisibility(ESlateVisibility::Visible);
        }
        else
        {
            BtnMute.SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}