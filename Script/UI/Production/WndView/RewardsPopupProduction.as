// 制作获得道具弹窗，对应 WBP_Common_RewardsPopup_Production
class URewardsPopupProduction : UWndBase
{
    private UCommonTextBlock TxtName;
    private UCommonTextBlock TxtNmb;
    private UImage ImgItemIcon;
    private UButton BtnClose;
    private UWidgetAnimation AnimStart;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        TxtNmb = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtNmb"));
        ImgItemIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgItemIcon"));
        BtnClose = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnClose"));
        AnimStart = UMGWidget.GetAnimationByName(n"AnimStart");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        ViewUtil::BindBtnClick(BtnClose, this, n"_OnBtnCloseClick");
        _RefreshDisplay();

        // 播放开始动画，动画结束后调用 Hide
        if(IsValid(AnimStart))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
            FWidgetAnimationDynamicEvent AnimFinishedDelegate;
            AnimFinishedDelegate.BindUFunction(this, FName("_OnAnimStartFinished"));
            UMGWidget.BindToAnimationFinished(AnimStart, AnimFinishedDelegate);
            UMGWidget.PlayAnimation(AnimStart);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        ViewUtil::UnbindBtnClick(BtnClose, this, n"_OnBtnCloseClick");
        if(IsValid(AnimStart))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
            UMGWidget.StopAnimation(AnimStart);
        }
    }

    UFUNCTION()
    void _OnAnimStartFinished()
    {
        if(IsValid(AnimStart))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
        }
        Hide();
    }

    void _RefreshDisplay()
    {
        UProductionRewardsPopupWndData Data = Cast<UProductionRewardsPopupWndData>(WndData);
        if(!Data.IsValid_() || Data.ItemCfgID <= 0)
        {
            return;
        }

        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(Data.ItemCfgID);
        if(ItemCfg.ID > 0)
        {
            if(TxtName.IsValid_())
            {
                TxtName.SetText(ItemCfg.Name);
            }
            if(TxtNmb.IsValid_())
            {
                TxtNmb.SetText(FText::FromString(String::Conv_IntToString(Data.Count)));
            }
            if(ImgItemIcon.IsValid_())
            {
                WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, ItemCfg.SmallIcon, true);
            }
        }
    }

    UFUNCTION()
    void _OnBtnCloseClick()
    {
        // 停止动画并立即关闭（与 WeaponAcquirePopup 一致）
        if(IsValid(AnimStart))
        {
            UMGWidget.StopAnimation(AnimStart);
            UMGWidget.UnbindAllFromAnimationFinished(AnimStart);
        }
        Hide();
    }
}
