class UNeonCommonSkillTips : UWndBase
{
    private UImage ImgSkillsIcon;
    private UCommonTextBlock TxtTitle;
    private UCommonTextBlock TxtTitleShadow;

    private float32 DelayTime = 2.0f;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        Log("UNeonCommonSkillTips OnCreated");
        ImgSkillsIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgSkillsIcon"));
        TxtTitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        TxtTitleShadow = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitleShadow"));
        SetCanAutoActivateWidgetOnWndShow(false);
        SetDefaultShowVisibility(ESlateVisibility::Collapsed);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Log("UNeonCommonSkillTips OnShow");
        auto ThisWndData = Cast<USkillTipsWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData);
        }

        SetDefaultShowVisibility(ESlateVisibility::SelfHitTestInvisible);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Log("UNeonCommonSkillTips OnHide");
    }

    void SetData(USkillTipsWndData InWndData)
    {
        //设置文字
        if(!InWndData.TxtStr.IsEmpty())
        {
            TxtTitle.SetText(InWndData.TxtStr);
            TxtTitleShadow.SetText(InWndData.TxtStr);
        }
        else
        {
            FText TipStr = NeonL10N::GetCodeText("ActivationFailed_NoCommandCenter");
            TxtTitle.SetText(TipStr); 
            TxtTitleShadow.SetText(TipStr);
        }

        //设置图标
        if(InWndData.TexIcon !=nullptr)
        {
            ImgSkillsIcon.SetBrushFromSoftTexture(InWndData.TexIcon);
        }
        if(!InWndData.UIResID.IsNone())
        {
            WidgetFunc::SetImageBrushByUIResID(ImgSkillsIcon, InWndData.UIResID);
        }

        //设置延迟隐藏时间
        if(InWndData.DelayTime > 0)
        {
            DelayTime = InWndData.DelayTime;
        }

        System::SetTimerByName(this, n"CloseUI", DelayTime, false);
    }

    UFUNCTION()
    void CloseUI()
    {
        ViewUtil::HideHudTipWnd(GameMainWndName::SkillTips);
    }
}