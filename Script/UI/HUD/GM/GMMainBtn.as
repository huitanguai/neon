
class UGMMainBtn : UWndBase
{
    // private URichTextBox gmBtnText;

    private UCanvasPanel gmClip;

    private UButton gmBtn;

    UFUNCTION(BlueprintOverride)
    protected void OnCreated()
    {
        gmBtn = Cast<UButton>(UMGWidget.FindChildWidget(n"gmBtn"));
        gmBtn.OnClicked.AddUFunction(this, n"OnGmBtnClicked");

        gmClip = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"gmClip"));
        gmClip.SetVisibility(ESlateVisibility::Collapsed);

    }

    UFUNCTION(BlueprintOverride)
    protected void OnShow()
    {
        if(Neon::IsShipping())
            gmClip.SetVisibility(ESlateVisibility::Collapsed);
        else
            gmClip.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    }

    UFUNCTION(BlueprintOverride)
    protected void OnHide()
    {
    }

    UFUNCTION()
    private void OnGmBtnClicked()
    {
        auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(MainWndMgr.IsWndCreateAndShow(GameMainWndName::GMPanel, true))
        {
            MainWndMgr.HideWnd(GameMainWndName::GMPanel);
        }
        else
        {
            MainWndMgr.ShowWndAsync(GameMainWndName::GMPanel);
        }
    }

    
}